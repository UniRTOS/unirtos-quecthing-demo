/** @file gnss_service.c @brief Native GNSS callbacks -> bounded worker queue.
 * A firmware-lifetime continuous session avoids closing UART from callbacks.
 * AGPS/APFLASH/NTP are disabled for the first real GNSS acceptance run.
 */
#include "gnss_service.h"
#include "gnss_nmea_usb.h"
#include "qcm_gnss_api.h"
#include "qosa_sys.h"
#include "qosa_log.h"
#include <string.h>
#define QOS_LOG_TAG LOG_TAG_DEMO
/* Cover a burst of multi-constellation GSV/GSA without blocking SDK callbacks. */
#define GNSS_QUEUE_DEPTH 64u
/* Keep the baseline policy unless the build explicitly selects the A/B trial. */
#ifndef QTH_DEMO_GNSS_BACKUP_POWER
#define QTH_DEMO_GNSS_BACKUP_POWER 0
#endif

typedef struct {
    int status, code;
    uint32_t time_ms, epoch;
    char line[GNSS_LINE_CAP];
} gnss_message_t;
typedef enum { GNSS_OFF, GNSS_CONFIGURING, GNSS_STARTING, GNSS_RUNNING, GNSS_FAILED } phase_t;
static qosa_msgq_t s_queue;
static gnss_fix_t s_fix;
static qcm_gnss_cfg_t s_config;
static phase_t s_phase;
static uint32_t s_phase_since;
static uint32_t s_dropped, s_epoch, s_terminal;
static uint32_t s_frames, s_usb_attempts;
static uint32_t s_worker_epoch;
/* The SDK GNSS core serializes NMEA delivery. The worker never accesses framing state. */
static char s_frame[GNSS_LINE_CAP];
static unsigned s_used;

static uint32_t now_ms(void)
{
    return (uint32_t)(((uint64_t)qosa_get_system_tick_cnt()*1000u)/CONFIG_QOSA_SYS_TICK_PER_SECOND);
}

static void enqueue(const gnss_message_t *message)
{
    if (s_queue && qosa_msgq_release(s_queue,sizeof(*message),(qosa_uint8_t *)message,QOSA_NO_WAIT)!=0)
        __atomic_add_fetch(&s_dropped,1u,__ATOMIC_RELAXED);
}

static void status_callback(qcm_gnss_notify_e event, qcm_gnss_err_e error)
{
    gnss_message_t message={0};
    /* Do not rely on spare queue capacity to invalidate a lost/faulted fix. */
    if (event==QCM_GNSS_NOTIFY_FIX_LOST || event==QCM_GNSS_NOTIFY_STOP_EVT ||
        event==QCM_GNSS_NOTIFY_ERROR_FATAL)
        __atomic_add_fetch(&s_epoch,1u,__ATOMIC_RELEASE);
    if (event==QCM_GNSS_NOTIFY_STOP_EVT || event==QCM_GNSS_NOTIFY_ERROR_FATAL ||
        ((event==QCM_GNSS_NOTIFY_CFG_EVT || event==QCM_GNSS_NOTIFY_START_EVT) && error!=QCM_GNSS_ERR_OK))
        __atomic_store_n(&s_terminal,1u,__ATOMIC_RELEASE);
    message.status=(int)event+1; message.code=(int)error; message.time_ms=now_ms();
    message.epoch=__atomic_load_n(&s_epoch,__ATOMIC_ACQUIRE);
    enqueue(&message);
}

/* Preserve raw sentence bytes for QGNSS; only normalize line endings at USB. */
static void complete_frame(void)
{
    if (s_used>6)
    {
        gnss_message_t message={0};
        memcpy(message.line,s_frame,s_used); message.time_ms=now_ms();
        message.epoch=__atomic_load_n(&s_epoch,__ATOMIC_ACQUIRE);
        __atomic_add_fetch(&s_frames,1u,__ATOMIC_RELAXED);
        enqueue(&message);
    }
    s_used=0;
}

static void nmea_callback(const char *bytes, int length)
{
    int i;
    if (!bytes || length<=0) return;
    for (i=0;i<length;++i)
    {
        char c=bytes[i];
        if (c=='$') { s_used=0; s_frame[s_used++]=c; continue; }
        if (!s_used) continue;
        if (c=='\r' || c=='\n' || c=='\0') complete_frame();
        else if (s_used<GNSS_LINE_CAP-1 && c>=' ' && c<='~') s_frame[s_used++]=c;
        else s_used=0;
    }
    /* Some SDK versions deliver a complete sentence without CR/LF. */
    if (s_used>6 && s_frame[s_used-3]=='*') complete_frame();
}

/* Readback confirms SDK configuration only; receiver acknowledgement is logged separately. */
static int config_readback_matches(void)
{
    qcm_gnss_cfg_t actual;
    unsigned c, n;
    qcm_gnss_err_e result=qcm_gnss_get_cfg(&actual);
    if (result!=QCM_GNSS_ERR_OK)
    { QLOGE("[gnss] config readback failed=%d",result); return 0; }
    if (actual.multi_constel!=s_config.multi_constel || actual.fix_count!=s_config.fix_count ||
        actual.agps_cfg.enable!=s_config.agps_cfg.enable || actual.ntp_cfg.enable!=s_config.ntp_cfg.enable ||
        actual.apflash_enable!=s_config.apflash_enable || actual.backup_power_enable!=s_config.backup_power_enable ||
        actual.debug_enable!=s_config.debug_enable)
    { QLOGE("[gnss] config mismatch multi_constel=%d expected=%d",actual.multi_constel,s_config.multi_constel); return 0; }
    for (c=0;c<QCM_CONSTEL_MAX;++c)
        for (n=0;n<QCM_NMEA_MAX;++n)
            if (actual.constel_nmea[c][n]!=s_config.constel_nmea[c][n])
            { QLOGE("[gnss] NMEA config mismatch constellation=%u type=%u",c,n); return 0; }
    QLOGI("[gnss] SDK config readback multi_constel=%d backup_power=%d; GPS+BDS+GALILEO+GLONASS",
             actual.multi_constel,actual.backup_power_enable);
    return 1;
}

int quecaudio_gnss_startup(void)
{
    unsigned constellation, sentence;
    qcm_gnss_err_e result;
    if (s_phase!=GNSS_OFF) return -1;
    if (qosa_msgq_create(&s_queue,sizeof(gnss_message_t),GNSS_QUEUE_DEPTH)!=0) return -1;
    gnss_fix_reset(&s_fix);
    result=qcm_gnss_init(status_callback,nmea_callback);
    if (result!=QCM_GNSS_ERR_OK) { s_phase=GNSS_FAILED; QLOGE("[gnss] init failed=%d",result); return -1; }
    result=qcm_gnss_get_cfg(&s_config);
    if (result!=QCM_GNSS_ERR_OK) { s_phase=GNSS_FAILED; QLOGE("[gnss] get config failed=%d",result); return -1; }
    s_config.fix_count=0; s_config.agps_cfg.enable=QOSA_FALSE; s_config.ntp_cfg.enable=QOSA_FALSE;
    s_config.apflash_enable=QOSA_FALSE;
    s_config.backup_power_enable=QTH_DEMO_GNSS_BACKUP_POWER ? QOSA_TRUE : QOSA_FALSE;
    s_config.debug_enable=QOSA_FALSE; s_config.multi_constel=QCM_MULTI_GP_GB_GA_GL;
    memset(s_config.constel_nmea,0,sizeof(s_config.constel_nmea));
    for (constellation=0;constellation<QCM_CONSTEL_MAX;++constellation)
    {
        for (sentence=0;sentence<QCM_NMEA_MAX;++sentence)
            s_config.constel_nmea[constellation][sentence]=QOSA_TRUE;
    }
    s_phase=GNSS_CONFIGURING; s_phase_since=now_ms();
    result=qcm_gnss_set_cfg(&s_config);
    if (result!=QCM_GNSS_ERR_OK) { s_phase=GNSS_FAILED; QLOGE("[gnss] set config failed=%d",result); return -1; }
    QLOGI("[gnss] native SDK GNSS partition; waiting for config event");
    return 0;
}

void quecaudio_gnss_poll(uint32_t now)
{
    gnss_message_t message;
    static uint32_t logged_dropped, next_stats;
    unsigned drained=0;
    uint32_t epoch, dropped;
    if (!s_queue) return;
    epoch=__atomic_load_n(&s_epoch,__ATOMIC_ACQUIRE);
    gnss_fix_advance(&s_fix,now);
    if (epoch!=s_worker_epoch) { gnss_fix_invalidate(&s_fix); s_worker_epoch=epoch; }
    if (__atomic_load_n(&s_terminal,__ATOMIC_ACQUIRE)) s_phase=GNSS_FAILED;
    while (drained++<GNSS_QUEUE_DEPTH && qosa_msgq_wait(s_queue,(qosa_uint8_t *)&message,sizeof(message),QOSA_NO_WAIT)==0)
    {
        if (!message.status)
        {
            if (s_phase==GNSS_RUNNING && message.epoch==s_worker_epoch)
            {
                gnss_fix_feed(&s_fix,message.line,message.time_ms);
                /* USB output runs in the demo worker, never in the GNSS callback. */
                if (quecaudio_gnss_nmea_usb_write(message.line)) ++s_usb_attempts;
            }
            continue;
        }
        QLOGI("[gnss] event=%d result=%d",message.status-1,message.code);
        switch ((qcm_gnss_notify_e)(message.status-1))
        {
            case QCM_GNSS_NOTIFY_CFG_EVT:
                if (s_phase!=GNSS_CONFIGURING) break;
                if (message.code!=QCM_GNSS_ERR_OK) { s_phase=GNSS_FAILED; break; }
                if (!config_readback_matches()) { s_phase=GNSS_FAILED; break; }
                s_phase=GNSS_STARTING; s_phase_since=now;
                if (qcm_gnss_start()!=QCM_GNSS_ERR_OK) s_phase=GNSS_FAILED;
                break;
            case QCM_GNSS_NOTIFY_START_EVT:
                if (s_phase==GNSS_STARTING) s_phase=message.code==QCM_GNSS_ERR_OK ? GNSS_RUNNING : GNSS_FAILED;
                break;
            case QCM_GNSS_NOTIFY_FIX_LOST:
                /* The epoch already invalidated all samples from before this event. */
                break;
            case QCM_GNSS_NOTIFY_STOP_EVT:
            case QCM_GNSS_NOTIFY_ERROR_FATAL:
                s_phase=GNSS_FAILED; gnss_fix_invalidate(&s_fix); break;
            default: break;
        }
    }
    if ((s_phase==GNSS_CONFIGURING || s_phase==GNSS_STARTING) && (uint32_t)(now-s_phase_since)>120000u)
    {
        s_phase=GNSS_FAILED; gnss_fix_invalidate(&s_fix);
        QLOGE("[gnss] startup timeout; capture logs before restarting the board");
    }
    dropped=__atomic_load_n(&s_dropped,__ATOMIC_RELAXED);
    if (dropped!=logged_dropped)
    { logged_dropped=dropped; QLOGW("[gnss] queue dropped=%lu",logged_dropped); }
    if ((int32_t)(now-next_stats)>=0)
    {
        QLOGI("[gnss] phase=%d NMEA frames=%lu queue_dropped=%lu USB_write_attempts=%lu",
              s_phase,__atomic_load_n(&s_frames,__ATOMIC_RELAXED),dropped,s_usb_attempts);
        next_stats=now+30000u;
    }
}

void quecaudio_gnss_snapshot(uint32_t now, gnss_fix_t *out)
{
    gnss_fix_snapshot(&s_fix,now,out);
    if (s_phase!=GNSS_RUNNING || s_worker_epoch!=__atomic_load_n(&s_epoch,__ATOMIC_ACQUIRE) ||
        __atomic_load_n(&s_terminal,__ATOMIC_ACQUIRE))
    { gnss_fix_invalidate(out); }
}

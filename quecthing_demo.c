/** @file quecthing_demo.c
 * @brief QuecThing demo: simulated sensors and optional real QuecAudio GNSS.
 * The worker owns all sample/settings state. QTH callbacks only copy bounded
 * commands into a queue; callback-owned TTLV pointers never escape the callback.
 */
#include "qhal_sdk_config.h"
#include <stdint.h>
#include <stdbool.h>
#include "Ql_iotApi.h"
#include "sensor_sim.h"
#include "quecthing_demo_settings.h"
#include "qosa_sys.h"
#include "qosa_rtc.h"
#include "qosa_log.h"
#include "unirtos_app_init_registry.h"
#include <string.h>
#ifdef QTH_DEMO_QUECAUDIO
#include "gnss_service.h"
#include "net_led.h"
#endif

#define QOS_LOG_TAG LOG_TAG_DEMO
#ifdef QTH_DEMO_QUECAUDIO
#define QTH_DEMO_ALL_PROPERTIES (g_quecthing_demo_settings.gnss_properties ? 0xffffu : 0x7fu)
#if QTH_DEMO_GNSS_BACKUP_POWER
#define QTH_DEMO_APP_VERSION "quecaudio-gnss-0.4.2-a04-bkup1"
#else
#define QTH_DEMO_APP_VERSION "quecaudio-gnss-0.4.2-a04"
#endif
#else
#define QTH_DEMO_ALL_PROPERTIES 0x7fu
#define QTH_DEMO_APP_VERSION "pico-sim-0.1.0"
#endif
#define QTH_DEMO_INTERVAL_MIN 5u
#define QTH_DEMO_INTERVAL_MAX 3600u

typedef enum { QTH_MSG_EVENT, QTH_MSG_SET, QTH_MSG_QUERY } qth_message_kind_e;
typedef struct
{
    qth_message_kind_e kind;
    quint32_t event;
    qint32_t code;
    quint16_t package_id;
    quint16_t property_mask;
    quint32_t interval_s;
    qbool enabled;
} qth_message_t;

static qosa_task_t g_demo_task;
static qosa_msgq_t g_demo_queue;

static quint32_t qth_now_ms(void)
{
    return (quint32_t)(((quint64_t)qosa_get_system_tick_cnt() * 1000u) /
                       CONFIG_QOSA_SYS_TICK_PER_SECOND);
}

static void qth_event_callback(quint32_t event, qint32_t code,
                               const void *value, quint32_t length)
{
    qth_message_t message = {0};
    quint32_t i;
    if (event == QIOT_ATEVENT_TYPE_RECV && code == QIOT_RECV_SUCC_TRANS && value && length)
    {
        if (!Ql_iotCmdBusPassTransSend(0, (const quint8_t *)value, length))
        {
            QLOGW("[qth-demo] transparent echo was not queued");
        }
        return;
    }
    message.kind = QTH_MSG_EVENT;
    message.event = event;
    message.code = code;
    if (event == QIOT_ATEVENT_TYPE_RECV && code == QIOT_RECV_SUCC_PHYMODEL_RECV && value)
    {
        qint64_t interval;
        qbool enabled;
        message.kind = QTH_MSG_SET;
        if (Ql_iotTtlvIdGetInt(value, 5, &interval))
        {
            if (interval >= QTH_DEMO_INTERVAL_MIN && interval <= QTH_DEMO_INTERVAL_MAX)
            {
                message.property_mask |= 1u << 4;
                message.interval_s = (quint32_t)interval;
            }
            else { QLOGW("[qth-demo] report interval must be 5..3600 seconds"); }
        }
        if (Ql_iotTtlvIdGetBool(value, 6, &enabled))
        {
            message.property_mask |= 1u << 5;
            message.enabled = enabled;
        }
    }
    else if (event == QIOT_ATEVENT_TYPE_RECV && code == QIOT_RECV_SUCC_PHYMODEL_REQ && value)
    {
        const quint8_t *bytes = value;
        /* For this SDK callback length is the ID count, not the byte count. */
        if (length > 32) { QLOGW("[qth-demo] oversized property query"); return; }
        message.kind = QTH_MSG_QUERY;
        memcpy(&message.package_id, bytes, sizeof(message.package_id));
        for (i = 0; i < length; ++i)
        {
            quint16_t id;
            memcpy(&id, bytes + sizeof(id) * (i + 1), sizeof(id));
            if (id >= 1 && id <= 16 && (QTH_DEMO_ALL_PROPERTIES & (1u << (id - 1)))) { message.property_mask |= 1u << (id - 1); }
        }
    }
    if (g_demo_queue != NULL && qosa_msgq_release(g_demo_queue, sizeof(message),
        (qosa_uint8_t *)&message, QOSA_NO_WAIT) != 0)
    {
        QLOGW("[qth-demo] event queue full, event=%lu code=%ld", event, code);
    }
}

static qbool qth_add_properties(void **head, quint16_t mask,
                                const sensor_sample_t *sample,
                                quint32_t interval_s, qbool enabled, quint32_t now)
{
    if ((mask & (1u << 0)) && !Ql_iotTtlvIdAddFloat_ex(head, 1,
        sample->temperature_centi_c / 100.0, 2)) { return false; }
    if ((mask & (1u << 1)) && !Ql_iotTtlvIdAddFloat_ex(head, 2,
        sample->humidity_centi_pct / 100.0, 2)) { return false; }
    if ((mask & (1u << 2)) && !Ql_iotTtlvIdAddInt(head, 3, sample->illuminance_lux)) { return false; }
    if ((mask & (1u << 3)) && !Ql_iotTtlvIdAddInt(head, 4, sample->sample_sequence)) { return false; }
    if ((mask & (1u << 4)) && !Ql_iotTtlvIdAddInt(head, 5, interval_s)) { return false; }
    if ((mask & (1u << 5)) && !Ql_iotTtlvIdAddBool(head, 6, enabled)) { return false; }
    if ((mask & (1u << 6)) && !Ql_iotTtlvIdAddBool(head, 7, true)) { return false; }
#ifdef QTH_DEMO_QUECAUDIO
    if (g_quecthing_demo_settings.gnss_properties && (mask & 0xff80u))
    {
        gnss_fix_t fix;
        quecaudio_gnss_snapshot(now, &fix);
        /* History is explicit: current validity, availability, original UTC and age. */
        if (!Ql_iotTtlvIdAddBool(head, 8, fix.valid) ||
            !Ql_iotTtlvIdAddBool(head, 15, fix.last.available) ||
            !Ql_iotTtlvIdAddInt(head, 16, fix.last.available ? (qint64_t)(fix.last.age_ms/1000u) : -1)) return false;
        if (fix.last.available)
        {
            if ((mask & (1u << 8)) && !Ql_iotTtlvIdAddFloat_ex(head, 9, fix.last.latitude, 6)) return false;
            if ((mask & (1u << 9)) && !Ql_iotTtlvIdAddFloat_ex(head, 10, fix.last.longitude, 6)) return false;
            if ((mask & (1u << 13)) && !Ql_iotTtlvIdAddString(head, 14, fix.last.utc)) return false;
        }
        if (fix.valid)
        {
            if ((mask & (1u << 10)) && fix.altitude_valid && !Ql_iotTtlvIdAddFloat_ex(head, 11, fix.altitude, 2)) return false;
            if ((mask & (1u << 11)) && fix.speed_valid && !Ql_iotTtlvIdAddFloat_ex(head, 12, fix.speed_kph, 2)) return false;
            if ((mask & (1u << 12)) && fix.satellites_valid && !Ql_iotTtlvIdAddInt(head, 13, fix.satellites)) return false;
        }
    }
#else
    (void)now;
#endif
    return true;
}

static void qth_send_properties(const sensor_sample_t *sample, quint32_t interval_s,
                                qbool enabled, const qth_message_t *request, quint32_t now)
{
    void *head = NULL;
    quint16_t mask = request ? request->property_mask : QTH_DEMO_ALL_PROPERTIES;
    qbool sent;
#ifndef QTH_DEMO_QUECAUDIO
    /* The Pico demo echoes its full state after a settings write. */
    if (request && request->kind == QTH_MSG_SET) { mask = QTH_DEMO_ALL_PROPERTIES; }
#endif
    if (mask == 0) { return; }
    if (!qth_add_properties(&head, mask, sample, interval_s, enabled, now))
    {
        QLOGE("[qth-demo] cannot allocate property payload");
        Ql_iotTtlvFree(&head);
        return;
    }
    sent = request && request->kind == QTH_MSG_QUERY
           ? Ql_iotCmdBusPhymodelAck(1, request->package_id, head)
           : Ql_iotCmdBusPhymodelReport(1, head);
    Ql_iotTtlvFree(&head);
    if (request && request->kind == QTH_MSG_SET)
    {
        QLOGI("[qth-demo] settings report mask=%u interval=%lus enabled=%d queued=%d",
                 (unsigned)mask, (unsigned long)interval_s, enabled, sent);
        return;
    }
    QLOGI("[qth-demo] SIMULATED seq=%lu temp=%ld.%02ldC humidity=%lu.%02lu%% light=%lulux queued=%d",
        sample->sample_sequence, sample->temperature_centi_c / 100,
        sample->temperature_centi_c % 100, sample->humidity_centi_pct / 100,
        sample->humidity_centi_pct % 100, sample->illuminance_lux, sent);
}

#ifdef QTH_DEMO_QUECAUDIO
static void qth_send_location(quint32_t now)
{
    gnss_fix_t fix;
    void *head = NULL;
    qint32_t package_id;
    char rmc[GNSS_LINE_CAP], gga[GNSS_LINE_CAP];
    unsigned sentences;
    quecaudio_gnss_snapshot(now, &fix);
    sentences=gnss_fix_report(&fix,rmc,gga);
    if (!sentences)
    {
        QLOGW("[qth-demo] GNSS report skipped: no fresh reportable NMEA; last_available=%d last_age_s=%lu",
              fix.last.available,fix.last.age_ms/1000u);
        return;
    }
    if ((rmc[0] && !Ql_iotTtlvIdAddString(&head, 0, rmc)) ||
        (gga[0] && !Ql_iotTtlvIdAddString(&head, 0, gga)))
    {
        QLOGE("[qth-demo] cannot allocate GNSS NMEA payload");
        Ql_iotTtlvFree(&head);
        return;
    }
    package_id = Ql_iotCmdBusLocReportOutside_ex(head);
    Ql_iotTtlvFree(&head);
    QLOGI("[qth-demo] GNSS report kind=%s sentences=%u package=%ld last_available=%d last_age_s=%lu",
          fix.valid ? "FIX" : "NO_FIX",sentences,package_id,fix.last.available,fix.last.age_ms/1000u);
    if (rmc[0]) QLOGI("[qth-demo] GNSS submit package=%ld RMC=%s",package_id,rmc);
    if (gga[0]) QLOGI("[qth-demo] GNSS submit package=%ld GGA=%s",package_id,gga);
    if (fix.valid)
        QLOGI("[qth-demo] REAL GNSS utc=%s latitude=%.6f longitude=%.6f",
              fix.utc,fix.latitude,fix.longitude);
    if (package_id < 0)
        QLOGW("[qth-demo] GNSS enqueue failed; next attempt at the next report cycle");
}
#endif

static qbool qth_start_cloud(const quecthing_demo_settings_t *settings)
{
    if (settings->product_key[0] == '\0' || settings->product_secret[0] == '\0' ||
        strstr(settings->product_key, "YOUR_") ||
        strstr(settings->product_secret, "YOUR_"))
    {
        QLOGW("[qth-demo] Set the Product Key and Product Secret in qth_product_config.local.h to enable cloud reports");
        return false;
    }
    if (!Ql_iotInit() || !Ql_iotConfigSetConnmode(QIOT_CONNMODE_IDLE))
    {
        QLOGE("[qth-demo] QuecThing initialization failed");
        return false;
    }
    Ql_iotConfigSetEventCB(qth_event_callback);
    qbool configured = Ql_iotConfigSetAppVersion(QTH_DEMO_APP_VERSION);
    configured = Ql_iotConfigSetProductinfo(settings->product_key, settings->product_secret) && configured;
    configured = Ql_iotConfigSetServer(QIOT_PPROTOCOL_MQTT, settings->server) && configured;
    configured = Ql_iotConfigSetPdpContextId(settings->pdp_cid) && configured;
    if (!configured || !Ql_iotConfigSetConnmode(QIOT_CONNMODE_REQ))
    {
        QLOGE("[qth-demo] cloud configuration rejected; check product, server and PDP");
        return false;
    }
    return true;
}

static void qth_demo_worker(void *argument)
{
    const quecthing_demo_settings_t *settings = &g_quecthing_demo_settings;
    sensor_sim_t simulator;
    quint32_t interval_s = settings->report_interval_s;
    quint32_t next_report = 0;
#ifdef QTH_DEMO_QUECAUDIO
    quint32_t next_fix_log = 0;
#endif
    QIot_state_e last_state = QIOT_STATE_UNINITIALIZE;
    qbool enabled = true;
    (void)argument;

#ifdef QTH_DEMO_QUECAUDIO
    if (quecaudio_gnss_startup() != 0) QLOGE("[qth-demo] GNSS startup request failed");
#endif
    /* Runtime entropy avoids replaying the same simulated series on each boot. */
    sensor_sim_init(&simulator, settings->sample_seed ^ (uint32_t)qosa_rand() ^
                    (uint32_t)qosa_get_system_tick_cnt());
    sensor_sim_next(&simulator);
    const qbool cloud_started = qth_start_cloud(settings);
    QLOGI("[qth-demo] %s, report interval=%lus", QTH_DEMO_APP_VERSION, interval_s);
    for (;;)
    {
        qth_message_t message;
        QIot_state_e state;
        quint32_t now;
        if (qosa_msgq_wait(g_demo_queue, (qosa_uint8_t *)&message, sizeof(message), 250) == 0 && cloud_started)
        {
            if (message.kind == QTH_MSG_SET)
            {
                quint32_t previous_interval_s = interval_s;
                qbool previously_enabled = enabled;
                if (message.property_mask & (1u << 4)) { interval_s = message.interval_s; }
                if (message.property_mask & (1u << 5)) { enabled = message.enabled; }
                now = qth_now_ms();
                if (interval_s != previous_interval_s || enabled != previously_enabled)
                {
                    next_report = now + interval_s * 1000u;
                }
                if (Ql_iotGetWorkState() == QIOT_STATE_SUBSCRIBED)
                {
                    qth_send_properties(&simulator.sample, interval_s, enabled, &message, now);
                }
            }
            else if (message.kind == QTH_MSG_QUERY &&
                     Ql_iotGetWorkState() == QIOT_STATE_SUBSCRIBED)
            {
                qth_send_properties(&simulator.sample, interval_s, enabled, &message, qth_now_ms());
            }
            else if (message.kind == QTH_MSG_EVENT)
            {
                QLOGI("[qth-demo] event=%lu code=%ld", message.event, message.code);
                if (message.event == QIOT_ATEVENT_TYPE_SEND && message.code == QIOT_SEND_SUCC_LOC)
                    QLOGI("[qth-demo] GNSS transport send success (10220); map parsing not confirmed");
            }
        }
        state = cloud_started ? Ql_iotGetWorkState() : QIOT_STATE_UNINITIALIZE;
        now = qth_now_ms();
#ifdef QTH_DEMO_QUECAUDIO
        quecaudio_gnss_poll(now);
        if ((qint32_t)(now-next_fix_log) >= 0)
        {
            gnss_fix_t fix;
            quecaudio_gnss_snapshot(now, &fix);
            QLOGI("[gnss] valid=%d sequence=%lu age_ms=%lu satellites=%u",
                  fix.valid, fix.sequence, fix.valid ? now-fix.received_ms : 0, fix.satellites_valid ? fix.satellites : 0);
            next_fix_log = now+30000u;
        }
#endif
        if (state != last_state)
        {
            QLOGI("[qth-demo] cloud state=%d (8=data ready)", state);
            if (state == QIOT_STATE_SUBSCRIBED)
            {
                next_report = now;
            }
            last_state = state;
        }
        if (state == QIOT_STATE_SUBSCRIBED && enabled && (qint32_t)(now - next_report) >= 0)
        {
            quint32_t period_ms = interval_s * 1000u;
            /* Keep the reporting cadence even if the worker wakes late. Skip missed slots. */
            next_report = now + period_ms - (now - next_report) % period_ms;
            sensor_sim_next(&simulator);
            qth_send_properties(&simulator.sample, interval_s, enabled, NULL, now);
#ifdef QTH_DEMO_QUECAUDIO
            qth_send_location(now);
#endif
        }
    }
}

static void quecthing_demo_init(void)
{
    const quecthing_demo_settings_t *settings = &g_quecthing_demo_settings;
    if (g_demo_task != NULL) { return; }
    QLOGI("[boot] %s; report interval=%lus", QTH_DEMO_APP_VERSION,
             (unsigned long)settings->report_interval_s);
#ifdef QTH_DEMO_QUECAUDIO
    quecaudio_net_led_start();
#endif
    if (settings->report_interval_s < QTH_DEMO_INTERVAL_MIN ||
        settings->report_interval_s > QTH_DEMO_INTERVAL_MAX)
    {
        QLOGE("[qth-demo] report interval must be 5..3600 seconds");
        return;
    }
    if (qosa_msgq_create(&g_demo_queue, sizeof(qth_message_t), 16) != 0)
    {
        QLOGE("[qth-demo] cannot create event queue");
        return;
    }
    if (qosa_task_create(&g_demo_task, 8192, QOSA_PRIORITY_NORMAL,
        "quecthing_demo", qth_demo_worker, NULL, 0) != 0)
    {
        qosa_msgq_delete(g_demo_queue);
        g_demo_queue = NULL;
        g_demo_task = NULL;
        QLOGE("[qth-demo] cannot create worker");
    }
}

#ifdef QTH_DEMO_QUECAUDIO
UNIRTOS_APP_EXPORT(511, "quecthing_quecaudio", quecthing_demo_init);
#else
UNIRTOS_APP_EXPORT(511, "quecthing_pico", quecthing_demo_init);
#endif

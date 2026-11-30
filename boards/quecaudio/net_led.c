/** @file net_led.c @brief Cellular network indicator D2 on the EG800Z QuecDuino EVB V1.0. */
#include "net_led.h"
#include "qosa_gpio.h"
#include "qosa_network.h"
#include "qosa_pinctrl.h"
#include "qosa_sys.h"
#include "qosa_log.h"

#define QOS_LOG_TAG LOG_TAG_DEMO
#define STATUS_INTERVAL_MS 2000u

typedef struct
{
    const char *name;
    unsigned on_ms;
    unsigned off_ms;
} led_pattern_t;

/* Board specification, section 2.3, table 3. D2 is active high. */
static const led_pattern_t searching = { "searching", 200, 1800 };
static const led_pattern_t idle = { "registered", 1800, 200 };
static const led_pattern_t connected = { "RRC connected", 125, 125 };
static qosa_task_t led_task;

static const led_pattern_t *network_pattern(void)
{
    qosa_uint8_t ps = QOSA_NW_REG_UNKNOWN;
    qosa_nw_rrc_conn_info_t rrc = {0};

    /* The LG base reads its cached modem state. A null CS pointer requests PS only. */
    if (qosa_nw_get_reg_status(0, NULL, &ps) != QOSA_NW_ERR_OK ||
        !QOSA_NW_ATTACHED(ps))
    {
        return &searching;
    }
    if (qosa_nw_get_rrc_conn_info(0, &rrc) == QOSA_NW_ERR_OK &&
        rrc.mode == QOSA_NW_RRC_CONN_MODE_CONNECTED)
    {
        return &connected;
    }
    return &idle;
}

static void net_led_worker(void *arg)
{
    const led_pattern_t *previous = NULL;
    (void)arg;
    for (;;)
    {
        const led_pattern_t *pattern = network_pattern();
        if (pattern != previous)
        {
            QLOGI("[D2] %s, on=%u ms off=%u ms", pattern->name, pattern->on_ms, pattern->off_ms);
            previous = pattern;
        }
        /* Sample every two seconds even in the fast-blink state. */
        for (unsigned elapsed = 0; elapsed < STATUS_INTERVAL_MS; elapsed += pattern->on_ms + pattern->off_ms)
        {
            int result = qosa_gpio_set_level(QOSA_GPIO_25, QOSA_GPIO_LEVEL_HIGH);
            if (result == QOSA_GPIO_SUCCESS)
            {
                qosa_task_sleep_ms(pattern->on_ms);
                result = qosa_gpio_set_level(QOSA_GPIO_25, QOSA_GPIO_LEVEL_LOW);
            }
            if (result != QOSA_GPIO_SUCCESS)
            {
                QLOGW("[D2] GPIO25 write failed, rc=%d", result);
                qosa_task_sleep_ms(STATUS_INTERVAL_MS);
                break;
            }
            qosa_task_sleep_ms(pattern->off_ms);
        }
    }
}

void quecaudio_net_led_start(void)
{
    /* Module pin 16 (NET_STATUS) is GPIO25 on mux function 0 of the LG. */
    int result;
    if (led_task != NULL) return;
    result = qosa_pin_set_func(QOSA_PIN_16, 0);
    if (result == QOSA_PINCTRL_SUCCESS)
    {
        result = qosa_gpio_init(QOSA_GPIO_25, QOSA_GPIO_DIRECTION_OUTPUT,
                                QOSA_GPIO_PULL_NONE, QOSA_GPIO_LEVEL_LOW);
    }
    if (result == QOSA_GPIO_SUCCESS)
    {
        result = qosa_task_create(&led_task, 4096, QOSA_PRIORITY_LOW,
                                  "quecaudio_d2", net_led_worker, NULL, 0);
    }
    if (result != 0)
    {
        led_task = NULL;
        QLOGE("[D2] pin 16/GPIO25 startup failed, rc=%d", result);
    }
}

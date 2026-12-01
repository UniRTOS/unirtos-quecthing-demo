/** @file quecthing_demo_settings.c @brief Configuration kept outside worker TU. */
#include "quecthing_demo_settings.h"
#include "quecthing_demo_config.h"
const quecthing_demo_settings_t g_quecthing_demo_settings = {
    QIOT_MQTT_PRODUCT_KEY, QIOT_MQTT_PRODUCT_SECRET,
    /* Older local headers define the URL as an empty string literal. */
    sizeof(QIOT_MQTT_REGISTER_URL) > 1 ? QIOT_MQTT_REGISTER_URL : QTH_DEMO_DEFAULT_MQTT_URL,
    QTH_DEMO_SIM_SEED, QTH_DEMO_REPORT_INTERVAL_S, QTH_DEMO_PDP_CID,
    QTH_DEMO_GNSS_PROPERTIES
};

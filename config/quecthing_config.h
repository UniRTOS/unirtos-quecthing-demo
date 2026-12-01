/** @file quecthing_config.h
 * @brief Product credentials and runtime settings for the EG800ZCN_LG example.
 */
#ifndef QUECTHING_CONFIG_H
#define QUECTHING_CONFIG_H

#ifdef QTH_DEMO_HAS_PRODUCT_CONFIG
#include "quecthing_config.local.h"
#endif

/* Enter your QuecThing Product Key and Product Secret here. */
#ifndef QIOT_MQTT_PRODUCT_KEY
#define QIOT_MQTT_PRODUCT_KEY ""
#endif
#ifndef QIOT_MQTT_PRODUCT_SECRET
#define QIOT_MQTT_PRODUCT_SECRET ""
#endif

/* The China endpoint is ready to use. Override it for other regions. */
#define QTH_DEMO_DEFAULT_MQTT_URL "mqtts://iot-south.quectelcn.com:8883"
#ifndef QIOT_MQTT_REGISTER_URL
#define QIOT_MQTT_REGISTER_URL QTH_DEMO_DEFAULT_MQTT_URL
#endif

#ifndef QTH_DEMO_PDP_CID
#define QTH_DEMO_PDP_CID 1
#endif
#ifndef QTH_DEMO_REPORT_INTERVAL_S
#ifdef QTH_DEMO_QUECAUDIO
#define QTH_DEMO_REPORT_INTERVAL_S 120
#else
#define QTH_DEMO_REPORT_INTERVAL_S 10
#endif
#endif
#ifndef QTH_DEMO_SIM_SEED
#define QTH_DEMO_SIM_SEED 0x8002026u
#endif
/* Enable only after importing config/quecaudio_gnss.tsl.template.json. */
#ifndef QTH_DEMO_GNSS_PROPERTIES
#define QTH_DEMO_GNSS_PROPERTIES 0
#endif

#endif

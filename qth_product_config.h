#ifndef QTH_PRODUCT_CONFIG_H
#define QTH_PRODUCT_CONFIG_H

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

#endif

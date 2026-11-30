/** @file quecthing_demo_config.h
 * @brief Pico / QuecAudio demo configuration.
 * Set your product credentials in qth_product_config.h.
 */
#ifndef __QUECTHING_DEMO_CONFIG_H__
#define __QUECTHING_DEMO_CONFIG_H__
#ifdef QTH_DEMO_HAS_PRODUCT_CONFIG
#include "qth_product_config.local.h"
#endif
#include "qth_product_config.h"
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
/* Enable only after importing model/quecaudio_gnss.tsl.template.json. */
#ifndef QTH_DEMO_GNSS_PROPERTIES
#define QTH_DEMO_GNSS_PROPERTIES 0
#endif
#endif

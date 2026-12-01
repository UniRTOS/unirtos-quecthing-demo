/** @file quecthing_demo_settings.h @brief Runtime demo settings contract. */
#ifndef __QUECTHING_DEMO_SETTINGS_H__
#define __QUECTHING_DEMO_SETTINGS_H__
#include <stdint.h>
typedef struct
{
    const char *product_key;
    const char *product_secret;
    const char *server;
    uint32_t sample_seed;
    uint32_t report_interval_s;
    uint8_t pdp_cid;
    uint8_t gnss_properties;
} quecthing_demo_settings_t;
extern const quecthing_demo_settings_t g_quecthing_demo_settings;
#endif

/** @file gnss_service.h @brief GNSS session owned by the demo worker. */
#ifndef QUECAUDIO_GNSS_SERVICE_H
#define QUECAUDIO_GNSS_SERVICE_H
#include "gnss_fix.h"
int quecaudio_gnss_startup(void);
void quecaudio_gnss_poll(uint32_t now_ms);
void quecaudio_gnss_snapshot(uint32_t now_ms, gnss_fix_t *out);
#endif

/** @file gnss_fix.h @brief Bounded, worker-owned real NMEA positioning state. */
#ifndef QUECAUDIO_GNSS_FIX_H
#define QUECAUDIO_GNSS_FIX_H
#include <stdint.h>
#define GNSS_LINE_CAP 256u
#define GNSS_MAX_AGE_MS 15000u
typedef struct
{
    int available;
    double latitude, longitude;
    uint32_t age_ms, age_tick;
    char utc[21];
} gnss_last_fix_t;
typedef struct
{
    int valid, altitude_valid, satellites_valid, speed_valid;
    double latitude, longitude, altitude, speed_kph;
    unsigned satellites;
    uint32_t received_ms, gga_ms, sequence;
    char utc[21], rmc_time[7], gga_time[7];
    char rmc[GNSS_LINE_CAP], gga[GNSS_LINE_CAP];
    /* Fresh, checksum-verified no-fix sentences are reportable without a position. */
    char nofix_rmc[GNSS_LINE_CAP], nofix_gga[GNSS_LINE_CAP];
    uint32_t nofix_rmc_ms, nofix_gga_ms;
    gnss_last_fix_t last;
} gnss_fix_t;
void gnss_fix_reset(gnss_fix_t *fix);
/* Session invalidation preserves history; reset is for boot/new identity only. */
void gnss_fix_invalidate(gnss_fix_t *fix);
void gnss_fix_advance(gnss_fix_t *fix, uint32_t now_ms);
int gnss_fix_feed(gnss_fix_t *fix, const char *line, uint32_t received_ms);
void gnss_fix_snapshot(const gnss_fix_t *fix, uint32_t now_ms, gnss_fix_t *out);
/* Select fresh valid NMEA or fresh explicit V/quality-0 NMEA, never old valid data. */
unsigned gnss_fix_report(const gnss_fix_t *view, char rmc[GNSS_LINE_CAP], char gga[GNSS_LINE_CAP]);
#endif

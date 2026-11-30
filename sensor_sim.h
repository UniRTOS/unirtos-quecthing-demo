/** @file sensor_sim.h @brief Deterministic synthetic sensors; no ADC/I2C access. */
#ifndef __SENSOR_SIM_H__
#define __SENSOR_SIM_H__
#include <stdint.h>
typedef struct
{
    int32_t temperature_centi_c;
    uint32_t humidity_centi_pct;
    uint32_t illuminance_lux;
    uint32_t sample_sequence;
} sensor_sample_t;
typedef struct
{
    uint32_t random_state;
    sensor_sample_t sample;
} sensor_sim_t;
/** @brief Initialize a software-only generator. Zero seed uses a fixed seed.
 * @param sim Caller-owned generator, valid for all subsequent calls.
 * @param seed Reproducible seed; not used for authentication or cryptography.
 * @return No value. A null generator is ignored.
 */
void sensor_sim_init(sensor_sim_t *sim, uint32_t seed);
/** @brief Advance one sample with bounded, gently varying values.
 * @param sim Initialized, caller-owned generator. Calls must be serialized.
 * @return No value. The latest sample remains in sim->sample.
 */
void sensor_sim_next(sensor_sim_t *sim);
#endif

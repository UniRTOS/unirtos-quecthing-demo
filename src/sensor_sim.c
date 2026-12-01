/** @file sensor_sim.c @brief Repeatable virtual temperature, humidity and light. */
#include "sensor_sim.h"
#include <stddef.h>
#include <string.h>

static uint32_t sensor_random(sensor_sim_t *sim)
{
    uint32_t value = sim->random_state;
    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;
    sim->random_state = value;
    return value;
}

static int32_t sensor_limit(int32_t value, int32_t minimum, int32_t maximum)
{
    if (value < minimum) { return minimum; }
    if (value > maximum) { return maximum; }
    return value;
}

void sensor_sim_init(sensor_sim_t *sim, uint32_t seed)
{
    if (sim == NULL) { return; }
    memset(sim, 0, sizeof(*sim));
    sim->random_state = seed == 0 ? 0x8002026u : seed;
    /* Start in a plausible indoor range, then evolve with bounded noise. */
    sim->sample.temperature_centi_c = 2200 + (int32_t)(sensor_random(sim) % 601u);
    sim->sample.humidity_centi_pct = 4500u + sensor_random(sim) % 1501u;
    sim->sample.illuminance_lux = 350u + sensor_random(sim) % 501u;
}

void sensor_sim_next(sensor_sim_t *sim)
{
    int32_t delta;
    if (sim == NULL) { return; }
    delta = (int32_t)(sensor_random(sim) % 61u) - 30;
    sim->sample.temperature_centi_c = sensor_limit(
        sim->sample.temperature_centi_c + delta, 2000, 3000);
    delta = (int32_t)(sensor_random(sim) % 101u) - 50;
    sim->sample.humidity_centi_pct = (uint32_t)sensor_limit(
        (int32_t)sim->sample.humidity_centi_pct + delta, 4000, 6500);
    delta = (int32_t)(sensor_random(sim) % 101u) - 50;
    sim->sample.illuminance_lux = (uint32_t)sensor_limit(
        (int32_t)sim->sample.illuminance_lux + delta, 100, 1500);
    sim->sample.sample_sequence = sim->sample.sample_sequence >= 2147483647u
        ? 1u : sim->sample.sample_sequence + 1u;
}

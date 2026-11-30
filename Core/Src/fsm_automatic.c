/*
 * fsm_automatic.c
 *
 * Owner: A (core)
 * No HAL calls here: lights via lights.h, time via software_timer.h.
 */
#include "fsm_automatic.h"
#include "lights.h"
#include "software_timer.h"

static phase_t s_phase = PH_ALL_RED;

static uint32_t green_ms(void) { return (uint32_t)g_time_green * 1000u; }
static uint32_t amber_ms(void) { return (uint32_t)g_time_amber * 1000u; }

static void go(phase_t next, uint32_t duration_ms)
{
    s_phase = next;
    lights_apply_phase(next);
    swtimer_set(TMR_PHASE, duration_ms);
}

void fsm_automatic_start(void)
{
    go(PH_ALL_RED, ALL_RED_START_MS);
}

void fsm_automatic_run(void)
{
    switch (s_phase) {
    case PH_ALL_RED:
        lights_apply_phase(PH_ALL_RED);
        if (swtimer_expired(TMR_PHASE)) go(PH_R1_G2, green_ms());
        break;
    case PH_R1_G2:
        lights_apply_phase(PH_R1_G2);
        if (swtimer_expired(TMR_PHASE)) go(PH_R1_A2, amber_ms());
        break;
    case PH_R1_A2:
        lights_apply_phase(PH_R1_A2);
        if (swtimer_expired(TMR_PHASE)) go(PH_G1_R2, green_ms());
        break;
    case PH_G1_R2:
        lights_apply_phase(PH_G1_R2);
        if (swtimer_expired(TMR_PHASE)) go(PH_A1_R2, amber_ms());
        break;
    case PH_A1_R2:
        lights_apply_phase(PH_A1_R2);
        if (swtimer_expired(TMR_PHASE)) go(PH_R1_G2, green_ms());
        break;
    default:
        go(PH_ALL_RED, ALL_RED_START_MS);
        break;
    }
}

phase_t fsm_automatic_phase(void) { return s_phase; }

static uint8_t ceil_s(uint32_t ms) { return (uint8_t)((ms + 999u) / 1000u); }

uint8_t fsm_automatic_countdown_s(uint8_t road)
{
    uint32_t rem = swtimer_remaining_ms(TMR_PHASE);
    if (s_phase == PH_R1_G2 && road == TL_ROAD_1) return ceil_s(rem + amber_ms());
    if (s_phase == PH_G1_R2 && road == TL_ROAD_2) return ceil_s(rem + amber_ms());
    return ceil_s(rem);
}

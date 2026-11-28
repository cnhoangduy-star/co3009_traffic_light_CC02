/*
 * fsm_manual.c
 *
 * Owner: A (core)
 */
#include "fsm_manual.h"
#include "lights.h"
#include "software_timer.h"
#include "button.h"

static phase_t s_phase = PH_R1_G2;

static uint8_t is_timed(phase_t p)
{
    return p == PH_ALL_RED || p == PH_R1_A2 || p == PH_A1_R2;
}

void fsm_manual_start(phase_t from, uint32_t remaining_ms)
{
    s_phase = (from < PH_COUNT) ? from : PH_ALL_RED;
    if (is_timed(s_phase)) {
        swtimer_set(TMR_PHASE, remaining_ms);
    } else {
        swtimer_clear(TMR_PHASE);
    }
    lights_apply_phase(s_phase);
}

void fsm_manual_run(void)
{
    uint32_t amber_ms = (uint32_t)g_time_amber * 1000u;
    switch (s_phase) {
    case PH_R1_G2:
        lights_apply_phase(PH_R1_G2);
        if (button_pressed(BTN_SEL)) {
            s_phase = PH_R1_A2;
            lights_apply_phase(s_phase);
            swtimer_set(TMR_PHASE, amber_ms);
        }
        break;
    case PH_G1_R2:
        lights_apply_phase(PH_G1_R2);
        if (button_pressed(BTN_SEL)) {
            s_phase = PH_A1_R2;
            lights_apply_phase(s_phase);
            swtimer_set(TMR_PHASE, amber_ms);
        }
        break;
    case PH_R1_A2:
        lights_apply_phase(PH_R1_A2);
        (void)button_pressed(BTN_SEL);
        if (swtimer_expired(TMR_PHASE)) {
            s_phase = PH_G1_R2;
            swtimer_clear(TMR_PHASE);
            lights_apply_phase(s_phase);
        }
        break;
    case PH_A1_R2:
        lights_apply_phase(PH_A1_R2);
        (void)button_pressed(BTN_SEL);
        if (swtimer_expired(TMR_PHASE)) {
            s_phase = PH_R1_G2;
            swtimer_clear(TMR_PHASE);
            lights_apply_phase(s_phase);
        }
        break;
    case PH_ALL_RED:
        lights_apply_phase(PH_ALL_RED);
        (void)button_pressed(BTN_SEL);
        if (swtimer_expired(TMR_PHASE)) {
            s_phase = PH_R1_G2;
            swtimer_clear(TMR_PHASE);
            lights_apply_phase(s_phase);
        }
        break;
    default:
        s_phase = PH_ALL_RED;
        swtimer_set(TMR_PHASE, ALL_RED_START_MS);
        lights_apply_phase(s_phase);
        break;
    }
}

phase_t fsm_manual_phase(void) { return s_phase; }

uint8_t fsm_manual_countdown_s(void)
{
    if (!is_timed(s_phase)) return 0;
    return (uint8_t)((swtimer_remaining_ms(TMR_PHASE) + 999u) / 1000u);
}

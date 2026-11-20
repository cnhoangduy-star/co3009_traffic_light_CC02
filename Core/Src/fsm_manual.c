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
    /* TODO(A): s_phase = from (fall back to PH_ALL_RED if from >= PH_COUNT). For a timed phase:
     *   swtimer_set(TMR_PHASE, remaining_ms); for a hold phase: swtimer_clear(TMR_PHASE).
     *   Apply the phase lights NOW (no visible change at the mode switch).
     */
    (void)from; (void)remaining_ms;
}

void fsm_manual_run(void)
{
    /* TODO(A): switch (s_phase). HOLD states: if button_pressed(BTN_SEL) -> go to the matching
     *   amber state, swtimer_set(TMR_PHASE, amber). TIMED states: consume and IGNORE
     *   BTN_SEL, and on timeout go to the next hold state (swtimer_clear). Re-apply lights
     *   every run. default: fail-safe to ALL_RED with ALL_RED_START_MS.
     */
}

phase_t fsm_manual_phase(void) { return s_phase; }

uint8_t fsm_manual_countdown_s(void)
{
    if (!is_timed(s_phase)) return 0;
    return (uint8_t)((swtimer_remaining_ms(TMR_PHASE) + 999u) / 1000u);
}

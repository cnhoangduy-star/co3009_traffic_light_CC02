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
    /* TODO(A): switch (s_phase): in every state re-apply its lights (lights_apply_phase is
     *   idempotent) and, when swtimer_expired(TMR_PHASE), go() to the next state with its
     *   duration: ALL_RED->R1_G2 (green), R1_G2->R1_A2 (amber), R1_A2->G1_R2 (green),
     *   G1_R2->A1_R2 (amber), A1_R2->R1_G2 (green). default: go(PH_ALL_RED,
     *   ALL_RED_START_MS) as a fail-safe. NO button handling here: mode changes belong to
     *   fsm_mode.
     */
    (void)green_ms;
}

phase_t fsm_automatic_phase(void) { return s_phase; }

static uint8_t ceil_s(uint32_t ms) { return (uint8_t)((ms + 999u) / 1000u); }

uint8_t fsm_automatic_countdown_s(uint8_t road)
{
    /* TODO(A): rem = swtimer_remaining_ms(TMR_PHASE). The road that is GREEN shows rem; the road
     *   that is RED while the other is GREEN shows rem + amber (it stays red through the
     *   amber too); in AMBER phases and ALL_RED both roads show rem. Round up to seconds.
     */
    (void)ceil_s; (void)amber_ms; (void)road; return 0;
}

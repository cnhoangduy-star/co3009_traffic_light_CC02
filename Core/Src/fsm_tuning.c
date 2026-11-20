/*
 * fsm_tuning.c
 *
 * Owner: A (core)
 */
#include "fsm_tuning.h"
#include "lights.h"
#include "software_timer.h"
#include "button.h"
#include "debug_log.h"

static tune_field_t s_field;
static uint8_t      s_val[FIELD_COUNT];
static uint8_t      s_blink_on;
static uint8_t      s_error;

void fsm_tuning_touch(void)
{
    swtimer_set(TMR_IDLE, TUNING_IDLE_MS);
}

void fsm_tuning_start(void)
{
    s_val[FIELD_RED]   = g_time_red;
    s_val[FIELD_GREEN] = g_time_green;
    s_val[FIELD_AMBER] = g_time_amber;
    s_field    = FIELD_RED;
    s_error    = 0;
    s_blink_on = 1;
    swtimer_clear(TMR_PHASE);
    swtimer_clear(TMR_MSG);
    (void)lights_apply(TL_AMBER, TL_AMBER);
    swtimer_set(TMR_BLINK, BLINK_HALF_PERIOD_MS);
    fsm_tuning_touch();
}

static void blink(void)
{
    if (!swtimer_expired(TMR_BLINK)) return;
    s_blink_on = !s_blink_on;
    if (s_blink_on) (void)lights_apply(TL_AMBER, TL_AMBER);
    else            (void)lights_apply(TL_OFF, TL_OFF);
    swtimer_set(TMR_BLINK, BLINK_HALF_PERIOD_MS);
}

/* +1 / -1 on the current field, from a press or an auto-repeat. */
static void edit_value(tune_field_t f)
{
    /* TODO(A): inc = button_pressed(BTN_INC) | button_repeat(BTN_INC) (call BOTH so neither flag
     *   goes stale); same for dec. inc -> +1 clamped at TIME_MAX_S, dec -> -1 clamped at
     *   TIME_MIN_S. Any edit: fsm_tuning_touch() and clear the error.
     */
    (void)f;
}

void fsm_tuning_run(void)
{
    blink();

    /* TODO(A): switch (s_field) with one case per field (the FSM states). In each:
     *   edit_value(field); if button_pressed(BTN_SEL) -> move to the next field
     *   (RED->GREEN->AMBER->RED) and fsm_tuning_touch(). default: s_field = FIELD_RED.
     */
    (void)edit_value;
}

uint8_t fsm_tuning_commit(void)
{
    /* TODO(A): If global_times_valid(working copy): copy into g_time_red/green/amber, LOG, return
     *   1. Else: s_error = 1, swtimer_set(TMR_MSG, MSG_SHOW_MS), fsm_tuning_touch(), LOG,
     *   return 0 (the user stays in tuning with the values intact).
     */
    return 0;
}

tune_field_t fsm_tuning_field(void) { return s_field; }

uint8_t fsm_tuning_value(tune_field_t f)
{
    return (f < FIELD_COUNT) ? s_val[f] : 0u;
}

uint8_t fsm_tuning_pending_valid(void)
{
    return global_times_valid(s_val[FIELD_RED], s_val[FIELD_GREEN], s_val[FIELD_AMBER]);
}

uint8_t fsm_tuning_error_shown(void)
{
    return s_error && !swtimer_expired(TMR_MSG);
}

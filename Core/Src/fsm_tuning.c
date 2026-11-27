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

/* Edit only the selected field. Validate the equation when MODE saves. */
static void edit_value(tune_field_t f)
{
    uint8_t inc = button_pressed(BTN_INC) | button_repeat(BTN_INC);
    uint8_t dec = button_pressed(BTN_DEC) | button_repeat(BTN_DEC);
    if (inc != dec) {
        if (inc && s_val[f] < TIME_MAX_S) ++s_val[f];
        if (dec && s_val[f] > TIME_MIN_S) --s_val[f];
    }
    if (inc || dec) { fsm_tuning_touch(); s_error = 0; }
}

void fsm_tuning_run(void)
{
blink();
    switch (s_field) {
    case FIELD_RED: case FIELD_GREEN: case FIELD_AMBER:
        edit_value(s_field);
        if (button_pressed(BTN_SEL)) { s_field = (tune_field_t)((s_field + 1) % FIELD_COUNT); fsm_tuning_touch(); }
        break;
    default: s_field = FIELD_RED; break;
    }
}

uint8_t fsm_tuning_commit(void)
{
if (fsm_tuning_pending_valid()) {
        g_time_red = s_val[FIELD_RED]; g_time_green = s_val[FIELD_GREEN]; g_time_amber = s_val[FIELD_AMBER];
        LOG("TIMES R%u G%u A%u\r\n", g_time_red, g_time_green, g_time_amber); return 1;
    }
    s_error = 1; swtimer_set(TMR_MSG, MSG_SHOW_MS); fsm_tuning_touch();
    LOG("INVALID TIMES\r\n"); return 0;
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

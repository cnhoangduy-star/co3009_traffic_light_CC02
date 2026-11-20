/*
 * fsm_mode.c
 *
 * Owner: A (core)
 *
 * Transition contract (report section 2.3):
 *  AUTO -> MANUAL : lights UNCHANGED; manual inherits the phase and the
 *                   remaining TMR_PHASE time (an amber finishes normally).
 *  MANUAL -> TUNING: both roads blink amber (a green road becomes amber,
 *                   never red directly). TMR_PHASE stopped.
 *  TUNING -> AUTO : (commit, or cancel = hold SEL 1 s / USER / 30 s idle) ALL RED for 2 s, then R1_G2 with
 *                   the (possibly new) durations.
 *  Every switch   : button_clear_all() so a press is never carried into
 *                   the next mode; old sub-FSM task deleted, new one added.
 */
#include "fsm_mode.h"
#include "fsm_automatic.h"
#include "fsm_manual.h"
#include "fsm_tuning.h"
#include "software_timer.h"
#include "button.h"
#include "scheduler.h"
#include "led.h"
#include "debug_log.h"

static uint32_t s_sub_task = SCH_NO_TASK_ID;

static void swap_sub_task(void (*run)(void))
{
    /* TODO(A): Delete the current sub-FSM task (if any), then add `run` with delay 0 and period
     *   SCH_MS(FSM_PERIOD_MS); store the new id in s_sub_task.
     */
    (void)run;
}

static void enter_auto(void)
{
    /* TODO(A): g_mode = MODE_AUTO; button_clear_all(); swtimer_clear(TMR_BLINK) and TMR_IDLE;
     *   fsm_automatic_start(); swap_sub_task(fsm_automatic_run); led_set(LED_2, 0); LOG the
     *   change.
     */
    (void)swap_sub_task;
}

static void enter_manual(void)
{
    /* TODO(A): Read fsm_automatic_phase() and swtimer_remaining_ms(TMR_PHASE) BEFORE anything else,
     *   then g_mode = MODE_MANUAL; button_clear_all(); fsm_manual_start(phase, remaining);
     *   swap_sub_task(fsm_manual_run); led_set(LED_2, 1); LOG.
     */
}

static void enter_tuning(void)
{
    /* TODO(A): g_mode = MODE_TUNING; button_clear_all(); fsm_tuning_start();
     *   swap_sub_task(fsm_tuning_run); led_set(LED_2, 1); LOG.
     */
}

void fsm_mode_init(void)
{
    s_sub_task = SCH_NO_TASK_ID;
    enter_auto();
}

void fsm_mode_run(void)
{
    /* TODO(A): switch (g_mode). AUTO: BTN_MODE -> enter_manual. MANUAL: BTN_MODE -> enter_tuning.
     *   TUNING: BTN_MODE -> if fsm_tuning_commit() enter_auto() (else stay: commit already
     *   showed the error); else cancel = BTN_USER pressed OR BTN_SEL long-pressed (call BOTH
     *   getters so no flag goes stale) -> enter_auto() (old times kept); else TMR_IDLE
     *   expired -> enter_auto(). default: enter_auto() (fail-safe).
     */
    (void)enter_manual; (void)enter_tuning;
}

uint32_t fsm_mode_sub_task_id(void) { return s_sub_task; }

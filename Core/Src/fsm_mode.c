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
    if (s_sub_task != SCH_NO_TASK_ID) {
        (void)SCH_Delete_Task(s_sub_task);
        s_sub_task = SCH_NO_TASK_ID;
    }
    s_sub_task = SCH_Add_Task(run, 0u, SCH_MS(FSM_PERIOD_MS));
}

static void enter_auto(void)
{
    g_mode = MODE_AUTO;
    button_clear_all();
    swtimer_clear(TMR_BLINK);
    swtimer_clear(TMR_IDLE);
    fsm_automatic_start();
    swap_sub_task(fsm_automatic_run);
    led_set(LED_2, 0u);
    LOG("MODE -> AUTO\r\n");
}

static void enter_manual(void)
{
    phase_t  ph  = fsm_automatic_phase();
    uint32_t rem = swtimer_remaining_ms(TMR_PHASE);
    g_mode = MODE_MANUAL;
    button_clear_all();
    fsm_manual_start(ph, rem);
    swap_sub_task(fsm_manual_run);
    led_set(LED_2, 1u);
    LOG("MODE -> MANUAL\r\n");
}

static void enter_tuning(void)
{
    g_mode = MODE_TUNING;
    button_clear_all();
    fsm_tuning_start();
    swap_sub_task(fsm_tuning_run);
    led_set(LED_2, 1u);
    LOG("MODE -> TUNING\r\n");
}

void fsm_mode_init(void)
{
    s_sub_task = SCH_NO_TASK_ID;
    enter_auto();
}

void fsm_mode_run(void)
{
    switch (g_mode) {
    case MODE_AUTO:
        if (button_pressed(BTN_MODE)) enter_manual();
        break;
    case MODE_MANUAL:
        if (button_pressed(BTN_MODE)) enter_tuning();
        break;
    case MODE_TUNING:
        if (button_pressed(BTN_MODE)) {
            if (fsm_tuning_commit()) enter_auto();
        } else {
            uint8_t cancel = (uint8_t)(button_pressed(BTN_USER) | button_long_pressed(BTN_SEL));
            if (cancel || swtimer_expired(TMR_IDLE)) {
                enter_auto();
            }
        }
        break;
    default:
        enter_auto();
        break;
    }
}

uint32_t fsm_mode_sub_task_id(void) { return s_sub_task; }

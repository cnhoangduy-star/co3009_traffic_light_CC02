/*
 * fsm_tuning.h - timing adjustment mode
 *
 * Owner: A (core)
 *
 * States = the field being edited:  TUNE_RED -> TUNE_GREEN -> TUNE_AMBER -> TUNE_RED (BTN_SEL)
 * BTN_INC / BTN_DEC: +1 / -1 s (hold >= 1 s: auto-repeat every 200 ms), clamped to [1, 99].
 * Edits go into a WORKING COPY; nothing changes in the running system until commit.
 * Lights: both roads blink amber together (caution), 500 ms on / 500 ms off.
 * Commit / cancel / timeout are decided by fsm_mode (BTN_MODE / hold SEL or USER / 30 s idle).
 */
#ifndef FSM_TUNING_H
#define FSM_TUNING_H

#include <stdint.h>
#include "global.h"

void         fsm_tuning_start(void);       /* copy committed times, start blinking */
void         fsm_tuning_run(void);         /* scheduler task, 10 ms               */
/* Validate the working copy. Valid -> write g_time_* and return 1.
 * Invalid -> keep editing, show an error for MSG_SHOW_MS, return 0.       */
uint8_t      fsm_tuning_commit(void);
void         fsm_tuning_touch(void);       /* restart the idle timeout            */

tune_field_t fsm_tuning_field(void);
uint8_t      fsm_tuning_value(tune_field_t f);
uint8_t      fsm_tuning_pending_valid(void);  /* live check of the working copy   */
uint8_t      fsm_tuning_error_shown(void);    /* error message still on screen    */

#endif /* FSM_TUNING_H */

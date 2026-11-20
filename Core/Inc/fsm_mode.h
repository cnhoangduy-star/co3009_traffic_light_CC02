/*
 * fsm_mode.h - top-level mode-switching state machine
 *
 * Owner: A (core)
 *
 *            BTN_MODE                BTN_MODE
 *   AUTO ------------> MANUAL ------------------> TUNING
 *    ^                                             |  BTN_MODE & valid  (commit)
 *    +---------------------------------------------+  hold SEL 1 s / USER (cancel)
 *                                                     30 s idle         (cancel)
 *   BTN_MODE & invalid: stay in TUNING, LCD shows the error.
 *
 * Only ONE sub-FSM task is in the scheduler at any time: switching mode
 * deletes the old task (SCH_Delete_Task) and adds the new one.
 */
#ifndef FSM_MODE_H
#define FSM_MODE_H

#include <stdint.h>
#include "global.h"

#define FSM_PERIOD_MS   10u

void     fsm_mode_init(void);    /* boot: enter AUTO (all-red first) */
void     fsm_mode_run(void);     /* scheduler task, 10 ms            */
uint32_t fsm_mode_sub_task_id(void);

#endif /* FSM_MODE_H */

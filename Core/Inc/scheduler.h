/*
 * scheduler.h - cooperative O(1) scheduler
 *
 * Owner: A (core)
 *
 * Data structure: ARRAY kept SORTED by due time. Each element stores its
 * Delay RELATIVE to the element before it, so SCH_Update only touches
 * element [0] -> O(1). The O(n) work moves into SCH_Add_Task (find the
 * insertion point) and SCH_Delete_Task (merge the delay into the next one).
 *
 * Units: DELAY and PERIOD are in TICKS (1 tick = TICK_MS = 10 ms).
 *        Use SCH_MS(x) to convert from milliseconds.
 */
#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdint.h>

#define SCH_MAX_TASKS       16u
#define SCH_NO_TASK_ID      0u      /* returned by SCH_Add_Task on failure */

typedef struct {
    void     (*pTask)(void);   /* task function                          */
    uint32_t Delay;            /* ticks remaining, RELATIVE to previous  */
    uint32_t Period;           /* ticks, 0 = one-shot                    */
    uint8_t  RunMe;            /* 1 = due, waiting for the dispatcher    */
    uint32_t TaskID;           /* unique, stable across re-insertions    */
} sTask;

void     SCH_Init(void);
/* Returns the TaskID (>0) or SCH_NO_TASK_ID if the list is full / pFunc NULL. */
uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t DELAY, uint32_t PERIOD);
/* Returns 1 if a task with that ID was found and removed, 0 otherwise.
 * A periodic task may safely delete itself from inside its own body.   */
uint8_t  SCH_Delete_Task(uint32_t taskID);
/* Call from the TIM2 interrupt every tick. O(1).                       */
void     SCH_Update(void);
/* Call from while(1). Runs at most one due task per call.              */
void     SCH_Dispatch_Tasks(void);

/* Diagnostics / tests */
uint8_t  SCH_Get_Count(void);
uint32_t SCH_Get_Lag(void);
const sTask *SCH_Peek(uint8_t index);

#endif /* SCHEDULER_H */

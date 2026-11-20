/*
 * scheduler.c - cooperative O(1) scheduler (sorted array, relative delays)
 *
 * Owner: A (core)
 *
 * Invariants
 *  (I1) s_tasks[0..s_count-1] is sorted by absolute due time.
 *  (I2) s_tasks[i].Delay is relative to s_tasks[i-1] (s_tasks[0]: relative
 *       to the list "reference time").
 *  (I3) s_lag > 0  =>  s_tasks[0].RunMe == 1. s_lag counts ticks that
 *       passed while the head was already due but not yet dispatched, so
 *       no tick is lost when a task runs longer than one tick
 *       (e.g. a full LCD refresh over 100 kHz I2C takes > 10 ms).
 *  (I4) Equal due times keep insertion order (FIFO).
 *
 * Concurrency: SCH_Update runs in the TIM2 ISR and touches only
 * s_tasks[0].Delay / .RunMe and s_lag. Every list modification in thread
 * context is wrapped in a critical section (PRIMASK). Task bodies run
 * OUTSIDE the critical section.
 */
#include <string.h>
#include "main.h"          /* CMSIS __disable_irq / __get_PRIMASK */
#include "scheduler.h"

static sTask             s_tasks[SCH_MAX_TASKS];
static uint8_t           s_count;
static uint32_t          s_next_id;
static volatile uint32_t s_lag;

#define CRITICAL_ENTER()  uint32_t _primask = __get_PRIMASK(); __disable_irq()
#define CRITICAL_EXIT()   __set_PRIMASK(_primask)

/* ---- internal helpers (call with interrupts disabled) ---------------- */

static uint32_t new_id(void)
{
    uint32_t id = s_next_id++;
    if (s_next_id == SCH_NO_TASK_ID) s_next_id = 1;   /* skip 0 on wrap */
    return id;
}

/* Mark the head as due if its delay reached 0. */
static void normalize_head(void)
{
    if (s_count > 0 && s_tasks[0].Delay == 0) s_tasks[0].RunMe = 1;
}

/* Remove element idx, keeping the relative delays consistent. */
static void remove_at(uint8_t idx)
{
    /* TODO(A): Remove element idx. Its Delay must be ADDED to the element right after it (if any)
     *   so later tasks keep their absolute time. Shift the array left, decrement s_count. If
     *   idx == 0, the old head may have been due (RunMe) with s_lag pending: apply the lag
     *   to the NEW head (if new head Delay > lag: Delay -= lag, lag = 0; else lag -= Delay,
     *   Delay = 0, RunMe = 1). If the list becomes empty, s_lag = 0. Finally
     *   normalize_head().
     */
    (void)normalize_head; (void)idx;
}

/*
 * Insert a task due `ticks_from_now` ticks from now (may be negative when a
 * periodic task overran; clamped to 0). Returns 1 on success.
 */
static uint8_t insert_task(void (*pFunc)(void), int32_t ticks_from_now,
                           uint32_t period, uint32_t id)
{
    /* TODO(A): Convert "ticks from now" into "ticks from the list reference" by ADDING s_lag (clamp
     *   negative to 0). Walk the list: while d >= s_tasks[i].Delay, subtract it and advance
     *   (>= keeps FIFO for equal due times). Shift the tail right, write the new element
     *   with Delay = d, then SUBTRACT d from the element right after it. Call
     *   normalize_head(). Return 0 if the list is full.
     */
    (void)pFunc; (void)ticks_from_now; (void)period; (void)id; return 0;
}

/* ---- public API ------------------------------------------------------- */

void SCH_Init(void)
{
    CRITICAL_ENTER();
    memset(s_tasks, 0, sizeof(s_tasks));
    s_count   = 0;
    s_lag     = 0;
    s_next_id = 1;
    CRITICAL_EXIT();
}

uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t DELAY, uint32_t PERIOD)
{
    /* TODO(A): Reject NULL. In a critical section: take a new_id(), call insert_task(pFunc, DELAY,
     *   PERIOD, id). Return the id, or SCH_NO_TASK_ID when insert fails. Guard DELAY >
     *   INT32_MAX.
     */
    (void)new_id; (void)insert_task; (void)pFunc; (void)DELAY; (void)PERIOD; return SCH_NO_TASK_ID;
}

uint8_t SCH_Delete_Task(uint32_t taskID)
{
    /* TODO(A): If taskID == SCH_NO_TASK_ID return 0. In a critical section, linear search for
     *   TaskID == taskID; if found remove_at(i) and return 1, else 0.
     */
    (void)remove_at; (void)taskID; return 0;
}

void SCH_Update(void)
{
    /* TODO(A): O(1): only look at s_tasks[0]. Empty list -> return. If the head is already RunMe,
     *   count the tick in s_lag and return. Otherwise decrement Delay if > 0, and set RunMe
     *   when it reaches 0. NO loops here.
     */
}

void SCH_Dispatch_Tasks(void)
{
    /* TODO(A): In a critical section: if the head is not RunMe, return. Copy the head, remember
     *   lag_at_pop = s_lag, remove_at(0). If Period > 0, re-insert with the SAME TaskID and
     *   ticks_from_now = Period - lag_at_pop (drift-free). Leave the critical section, THEN
     *   call the task function. Re-inserting BEFORE running lets a periodic task delete
     *   itself.
     */
}

uint8_t SCH_Get_Count(void) { return s_count; }
uint32_t SCH_Get_Lag(void)  { return s_lag; }
const sTask *SCH_Peek(uint8_t index)
{
    return (index < s_count) ? &s_tasks[index] : 0;
}

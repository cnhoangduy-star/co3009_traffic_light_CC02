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
    if (idx >= s_count) return;
    if (idx + 1u < s_count) {
        s_tasks[idx + 1u].Delay += s_tasks[idx].Delay;
    }
    for (uint8_t i = idx; i + 1u < s_count; i++) {
        s_tasks[i] = s_tasks[i + 1u];
    }
    s_count--;
    if (s_count == 0u) {
        s_lag = 0u;
        return;
    }
    if (idx == 0u && s_lag > 0u) {
        if (s_tasks[0].Delay > s_lag) {
            s_tasks[0].Delay -= s_lag;
            s_lag = 0u;
        } else {
            s_lag -= s_tasks[0].Delay;
            s_tasks[0].Delay = 0u;
            s_tasks[0].RunMe = 1u;
        }
    }
    normalize_head();
}

/*
 * Insert a task due `ticks_from_now` ticks from now (may be negative when a
 * periodic task overran; clamped to 0). Returns 1 on success.
 */
static uint8_t insert_task(void (*pFunc)(void), int32_t ticks_from_now,
                           uint32_t period, uint32_t id)
{
    if (s_count >= SCH_MAX_TASKS) return 0u;
    int64_t due = (int64_t)ticks_from_now + (int64_t)s_lag;
    uint32_t d = (due < 0) ? 0u : (uint32_t)due;

    uint8_t pos = 0u;
    while (pos < s_count && d >= s_tasks[pos].Delay) {
        d -= s_tasks[pos].Delay;
        pos++;
    }
    for (uint8_t i = s_count; i > pos; i--) {
        s_tasks[i] = s_tasks[i - 1u];
    }
    s_tasks[pos].pTask  = pFunc;
    s_tasks[pos].Delay  = d;
    s_tasks[pos].Period = period;
    s_tasks[pos].RunMe  = 0u;
    s_tasks[pos].TaskID = id;
    s_count++;

    if (pos + 1u < s_count) {
        s_tasks[pos + 1u].Delay -= d;
    }
    normalize_head();
    return 1u;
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
    if (!pFunc || DELAY > (uint32_t)INT32_MAX) return SCH_NO_TASK_ID;
    CRITICAL_ENTER();
    uint32_t id = new_id();
    uint8_t ok = insert_task(pFunc, (int32_t)DELAY, PERIOD, id);
    CRITICAL_EXIT();
    return ok ? id : SCH_NO_TASK_ID;
}

uint8_t SCH_Delete_Task(uint32_t taskID)
{
    if (taskID == SCH_NO_TASK_ID) return 0u;
    CRITICAL_ENTER();
    uint8_t found = 0u;
    for (uint8_t i = 0u; i < s_count; i++) {
        if (s_tasks[i].TaskID == taskID) {
            remove_at(i);
            found = 1u;
            break;
        }
    }
    CRITICAL_EXIT();
    return found;
}

void SCH_Update(void)
{
    if (s_count == 0u) return;
    if (s_tasks[0].RunMe) {
        s_lag++;
        return;
    }
    if (s_tasks[0].Delay > 0u) {
        s_tasks[0].Delay--;
    }
    if (s_tasks[0].Delay == 0u) {
        s_tasks[0].RunMe = 1u;
    }
}

void SCH_Dispatch_Tasks(void)
{
    CRITICAL_ENTER();
    if (s_count == 0u || !s_tasks[0].RunMe) {
        CRITICAL_EXIT();
        return;
    }
    sTask task = s_tasks[0];
    uint32_t lag_at_pop = s_lag;
    remove_at(0u);
    if (task.Period > 0u) {
        int64_t next64 = (int64_t)task.Period - (int64_t)lag_at_pop;
        int32_t next = (next64 < INT32_MIN) ? INT32_MIN :
                       (next64 > INT32_MAX) ? INT32_MAX : (int32_t)next64;
        (void)insert_task(task.pTask, next, task.Period, task.TaskID);
    }
    CRITICAL_EXIT();

    if (task.pTask) {
        task.pTask();
    }
}

uint8_t SCH_Get_Count(void) { return s_count; }
uint32_t SCH_Get_Lag(void)  { return s_lag; }
const sTask *SCH_Peek(uint8_t index)
{
    return (index < s_count) ? &s_tasks[index] : 0;
}

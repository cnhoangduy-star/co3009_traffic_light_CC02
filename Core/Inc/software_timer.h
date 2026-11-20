/*
 * software_timer.h - countdown timers for the state machines
 *
 * Owner: B (I/O)
 *
 * swtimer_run() is a scheduler task with a 1-tick (10 ms) period.
 * A timer's flag is LEVEL-style: it stays 1 after expiry until the timer
 * is set or cleared again, so an FSM that checks it a few ticks late does
 * not miss it.
 */
#ifndef SOFTWARE_TIMER_H
#define SOFTWARE_TIMER_H

#include <stdint.h>

typedef enum {
    TMR_PHASE = 0,   /* traffic phase duration (auto / manual amber)      */
    TMR_BLINK,       /* amber blinking in tuning mode                     */
    TMR_MSG,         /* temporary LCD message                             */
    TMR_IDLE,        /* tuning-mode inactivity timeout                    */
    TMR_COUNT
} swtimer_id_t;

void     swtimer_init(void);
/* Start timer `id` for `ms` milliseconds (rounded UP to whole ticks).
 * ms == 0 -> expires immediately. Clears the flag.                       */
void     swtimer_set(swtimer_id_t id, uint32_t ms);
/* Stop timer `id`; flag = 0, remaining = 0.                              */
void     swtimer_clear(swtimer_id_t id);
/* 1 if the timer has expired since the last set/clear.                   */
uint8_t  swtimer_expired(swtimer_id_t id);
/* Remaining time in ms (0 when stopped/expired).                         */
uint32_t swtimer_remaining_ms(swtimer_id_t id);
/* Scheduler task, period = 1 tick.                                       */
void     swtimer_run(void);

#endif /* SOFTWARE_TIMER_H */

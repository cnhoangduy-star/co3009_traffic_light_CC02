/*
 * fsm_manual.h - manual mode
 *
 * Owner: A (core)
 *
 * HOLD states (stay until BTN_SEL):      R1_G2, G1_R2
 * TIMED states (TMR_PHASE, SEL ignored): R1_A2 -> G1_R2, A1_R2 -> R1_G2,
 *                                        ALL_RED -> R1_G2
 * BTN_SEL in R1_G2 -> R1_A2 (amber for g_time_amber), in G1_R2 -> A1_R2.
 * A green road ALWAYS goes through amber; amber is never cut short.
 */
#ifndef FSM_MANUAL_H
#define FSM_MANUAL_H

#include <stdint.h>
#include "global.h"

/* Take over from the automatic FSM: keep its phase; if it was in a timed
 * phase (amber / all-red) finish the REMAINING time first.               */
void    fsm_manual_start(phase_t from, uint32_t remaining_ms);
void    fsm_manual_run(void);              /* scheduler task, 10 ms */
phase_t fsm_manual_phase(void);
/* Seconds left in a timed phase, 0 in a hold phase.                       */
uint8_t fsm_manual_countdown_s(void);

#endif /* FSM_MANUAL_H */

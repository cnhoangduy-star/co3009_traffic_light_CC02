/*
 * fsm_automatic.h - automatic mode
 *
 * Owner: A (core)
 *
 *   ALL_RED --2s--> R1_G2 --green--> R1_A2 --amber--> G1_R2 --green--> A1_R2 --amber--+
 *                     ^-------------------------------------------------------------+
 * Every transition is a TMR_PHASE timeout. Road 1 red = green + amber of road 2.
 */
#ifndef FSM_AUTOMATIC_H
#define FSM_AUTOMATIC_H

#include <stdint.h>
#include "global.h"

void     fsm_automatic_start(void);       /* enter at ALL_RED, 2 s clearance */
void     fsm_automatic_run(void);         /* scheduler task, 10 ms          */
phase_t  fsm_automatic_phase(void);
/* Seconds left before `road` (1/2) changes color, rounded up.             */
uint8_t  fsm_automatic_countdown_s(uint8_t road);

#endif /* FSM_AUTOMATIC_H */

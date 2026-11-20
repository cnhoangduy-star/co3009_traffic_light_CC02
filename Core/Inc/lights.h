/*
 * lights.h - SAFETY INTERLOCK between the FSMs and the traffic driver
 *
 * Owner: A (core)
 *
 * Every FSM sets the lights ONLY through lights_apply(). A pair of colors
 * is allowed only if it is in the whitelist:
 *   (R,G) (G,R) (R,A) (A,R)   normal cycle
 *   (R,R)                     all-red clearance
 *   (A,A) (OFF,OFF)           synchronous amber blinking (tuning)
 * Any other pair (e.g. G,G or G,A) is REJECTED and both roads go RED.
 */
#ifndef LIGHTS_H
#define LIGHTS_H

#include <stdint.h>
#include "global.h"

uint8_t    lights_is_safe(tl_color_t road1, tl_color_t road2);
/* Returns 1 if applied, 0 if rejected (both roads forced RED). Only
 * writes the hardware when the pair actually changes.                 */
uint8_t    lights_apply(tl_color_t road1, tl_color_t road2);
void       lights_apply_phase(phase_t ph);
void       lights_phase_colors(phase_t ph, tl_color_t *road1, tl_color_t *road2);
tl_color_t lights_get(uint8_t road);
uint32_t   lights_violation_count(void);
void       lights_init(void);

#endif /* LIGHTS_H */

/*
 * led.h - on-board LEDs (PA5 = LED_1, PC9 = LED_2)
 *
 * Owner: B (I/O)
 * LED_1: heartbeat (proves the scheduler is alive).
 * LED_2: ON when not in automatic mode.
 */
#ifndef LED_H
#define LED_H

#include <stdint.h>

#define LED_1   0u
#define LED_2   1u

void led_set(uint8_t led, uint8_t on);
void led_toggle(uint8_t led);

#endif /* LED_H */

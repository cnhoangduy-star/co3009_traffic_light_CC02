/*
 * led.c
 *
 * Owner: B (I/O)
 */
#include "led.h"
#include "board_config.h"

void led_set(uint8_t led, uint8_t on)
{
    /* TODO(B): LED_1 -> LED_1_GPIO_Port/LED_1_Pin, LED_2 -> LED_2_GPIO_Port/LED_2_Pin.
     *   HAL_GPIO_WritePin, SET when on.
     */
    (void)led; (void)on;
}

void led_toggle(uint8_t led)
{
    /* TODO(B): HAL_GPIO_TogglePin on the matching pin.
     */
    (void)led;
}

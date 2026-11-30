/*
 * led.c
 *
 * Owner: B (I/O)
 */
#include "led.h"
#include "board_config.h"

void led_set(uint8_t led, uint8_t on)
{
    GPIO_PinState state = on ? GPIO_PIN_SET : GPIO_PIN_RESET;
    if (led == LED_1) {
        HAL_GPIO_WritePin(LED_1_GPIO_Port, LED_1_Pin, state);
    } else if (led == LED_2) {
        HAL_GPIO_WritePin(LED_2_GPIO_Port, LED_2_Pin, state);
    }
}

void led_toggle(uint8_t led)
{
    if (led == LED_1) {
        HAL_GPIO_TogglePin(LED_1_GPIO_Port, LED_1_Pin);
    } else if (led == LED_2) {
        HAL_GPIO_TogglePin(LED_2_GPIO_Port, LED_2_Pin);
    }
}

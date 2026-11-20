/*
 * mock_hal.h - test-side control of the fake hardware
 */
#ifndef MOCK_HAL_H
#define MOCK_HAL_H

#include <stdint.h>
#include "main.h"

void     mock_reset(void);
void     mock_advance_ms(uint32_t ms);           /* fake HAL_GetTick time */

/* GPIO */
void     mock_set_input(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState level);
uint8_t  mock_get_output(GPIO_TypeDef *port, uint16_t pin);
uint32_t mock_gpio_write_count(void);
void     mock_on_gpio_write(void (*cb)(void));   /* called after every write */

/* I2C bus */
void     mock_i2c_set_lcd_addr(uint8_t addr7);   /* 0 = no LCD on the bus   */
void     mock_i2c_set_dht20_present(uint8_t present);
void     mock_i2c_set_dht20_corrupt_crc(uint8_t on);
void     mock_dht20_set(int16_t temp_x10, uint16_t humi_x10);
uint32_t mock_i2c_lcd_bytes(void);               /* bytes sent to the LCD   */
void     mock_i2c_lcd_bytes_reset(void);

/* LCD emulator: decoded HD44780 screen */
const char *mock_lcd_line(uint8_t row);          /* 16 chars + NUL */

/* UART log: printed when MOCK_LOG=1 in the environment */

#endif

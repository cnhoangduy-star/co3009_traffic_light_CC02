/*
 * lcd.h - 16x2 HD44780 LCD behind a PCF8574 I2C backpack
 *
 * Owner: C (display / I2C)
 *
 * lcd_print_line() keeps a shadow copy of the screen and only sends the
 * characters that changed: a full 32-char refresh costs ~15 ms on a
 * 100 kHz bus, a typical update (a countdown digit) costs < 1 ms.
 */
#ifndef LCD_H
#define LCD_H

#include <stdint.h>

#define LCD_COLS  16u
#define LCD_ROWS  2u

/* Blocking init (uses HAL_Delay) - call ONCE in app_init, BEFORE the
 * scheduler starts. Returns the 7-bit address in use, 0 if not found.   */
uint8_t lcd_init(void);
uint8_t lcd_get_addr(void);
uint8_t lcd_is_ok(void);
void    lcd_clear(void);                                /* + shadow reset */
void    lcd_set_cursor(uint8_t row, uint8_t col);
void    lcd_putc(char c);
void    lcd_print(const char *s);
/* Write `s` on `row`, padded with spaces to 16 columns, diff-only.      */
void    lcd_print_line(uint8_t row, const char *s);

#endif /* LCD_H */

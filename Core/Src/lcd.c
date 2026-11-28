/*
 * lcd.c - HD44780 in 4-bit mode through a PCF8574 (I2C)
 *
 * Owner: C (display / I2C)
 *
 * Every byte to the LCD = 2 nibbles; every nibble = 2 I2C bytes
 * (EN high then EN low) -> one HAL_I2C_Master_Transmit of 4 bytes.
 * PCF8574 byte layout: D7 D6 D5 D4 | BL EN RW RS (see board_config.h).
 */
#include <string.h>
#include "lcd.h"
#include "board_config.h"

#define LCD_I2C_TIMEOUT_MS   5u

/* HD44780 commands */
#define CMD_CLEAR            0x01u
#define CMD_ENTRY_INC        0x06u
#define CMD_DISPLAY_ON       0x0Cu
#define CMD_FUNC_4BIT_2LINE  0x28u
#define CMD_SET_DDRAM        0x80u

static uint8_t s_addr;                 /* 7-bit, 0 = not found          */
static char    s_shadow[LCD_ROWS][LCD_COLS];
static uint8_t s_cur_row, s_cur_col;   /* where the LCD cursor really is */

static void bus_write(const uint8_t *buf, uint16_t n)
{
    if (s_addr == 0) return;
    (void)HAL_I2C_Master_Transmit(BOARD_I2C, (uint16_t)(s_addr << 1), (uint8_t *)buf, n,
                                  LCD_I2C_TIMEOUT_MS);
}

/* Send one byte as two nibbles. rs = 0 command, 1 data. */
static void send_byte(uint8_t value, uint8_t rs)
{
uint8_t hi = value & 0xF0u;
    uint8_t lo = (uint8_t)((value << 4) & 0xF0u);
    uint8_t flags = LCD_PIN_BL | (rs ? LCD_PIN_RS : 0u);
    uint8_t buf[4] = {hi | flags | LCD_PIN_EN, hi | flags,
                      lo | flags | LCD_PIN_EN, lo | flags};
    bus_write(buf, 4);
}

/* Init-only: send a single nibble (high 4 bits of `nib`). */
static void send_nibble(uint8_t nib)
{
    uint8_t flags = LCD_PIN_BL;
    uint8_t buf[2] = { (uint8_t)((nib & 0xF0u) | flags | LCD_PIN_EN),
                       (uint8_t)((nib & 0xF0u) | flags) };
    bus_write(buf, 2);
}

static uint8_t probe(uint8_t addr)
{
    return HAL_I2C_IsDeviceReady(BOARD_I2C, (uint16_t)(addr << 1), 2, 5) == HAL_OK;
}

static uint8_t detect_addr(void)
{
if (LCD_I2C_ADDR != 0u) return probe(LCD_I2C_ADDR) ? LCD_I2C_ADDR : 0u;
    for (uint8_t a = 0x20u; a <= 0x27u; ++a) if (probe(a)) return a;
    /* 0x38 belongs to the DHT20, never probe it as an LCD. */
    for (uint8_t a = 0x39u; a <= 0x3Fu; ++a) if (probe(a)) return a;
    return 0;
}

uint8_t lcd_init(void)
{
s_addr = detect_addr();
    memset(s_shadow, ' ', sizeof(s_shadow));
    s_cur_row = s_cur_col = 0;
    if (!s_addr) return 0;
    HAL_Delay(50);
    send_nibble(0x30u); HAL_Delay(5);
    send_nibble(0x30u); HAL_Delay(1);
    send_nibble(0x30u); HAL_Delay(1);
    send_nibble(0x20u); HAL_Delay(1);
    send_byte(CMD_FUNC_4BIT_2LINE, 0);
    send_byte(CMD_DISPLAY_ON, 0);
    send_byte(CMD_ENTRY_INC, 0);
    lcd_clear();
    return s_addr;
}

uint8_t lcd_get_addr(void) { return s_addr; }
uint8_t lcd_is_ok(void)    { return s_addr != 0; }

void lcd_clear(void)
{
    send_byte(CMD_CLEAR, 0);
    HAL_Delay(2);                       /* clear needs 1.52 ms; init only */
    memset(s_shadow, ' ', sizeof(s_shadow));
    s_cur_row = 0;
    s_cur_col = 0;
}

void lcd_set_cursor(uint8_t row, uint8_t col)
{
if (row >= LCD_ROWS) row = LCD_ROWS - 1u;
    if (col >= LCD_COLS) col = LCD_COLS - 1u;
    send_byte((uint8_t)(CMD_SET_DDRAM | col | (row ? 0x40u : 0u)), 0);
    s_cur_row = row; s_cur_col = col;
}

void lcd_putc(char c)
{
    send_byte((uint8_t)c, 1);
    if (s_cur_col < LCD_COLS) {
        s_shadow[s_cur_row][s_cur_col] = c;
        s_cur_col++;
    }
}

void lcd_print(const char *s)
{
    while (*s) lcd_putc(*s++);
}

void lcd_print_line(uint8_t row, const char *s)
{
if (!s_addr || row >= LCD_ROWS || !s) return;
    for (uint8_t col = 0; col < LCD_COLS; ++col) {
        char wanted = *s ? *s++ : ' ';
        if (wanted == s_shadow[row][col]) continue;
        if (s_cur_row != row || s_cur_col != col) lcd_set_cursor(row, col);
        lcd_putc(wanted);
    }
}

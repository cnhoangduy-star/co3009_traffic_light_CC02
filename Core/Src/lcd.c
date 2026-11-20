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
    /* TODO(C): Build 4 bytes: hi = value & 0xF0, lo = (value << 4) & 0xF0, flags = LCD_PIN_BL | (rs
     *   ? LCD_PIN_RS : 0). Sequence: hi|flags|EN, hi|flags, lo|flags|EN, lo|flags. Send them
     *   with ONE bus_write(buf, 4).
     */
    (void)value; (void)rs;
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
    /* TODO(C): If LCD_I2C_ADDR != 0 just probe that one. Else scan PCF8574 0x20..0x27 then PCF8574A
     *   0x39..0x3F (SKIP 0x38 = DHT20). Return the first address that answers, 0 if none.
     */
    (void)probe; return LCD_I2C_ADDR;
}

uint8_t lcd_init(void)
{
    s_addr = detect_addr();
    if (s_addr == 0) return 0;

    /* TODO(C): HD44780 4-bit init (datasheet fig. 24): wait >40 ms, nibble 0x30 three times (5 ms,
     *   1 ms, 1 ms gaps), nibble 0x20, then commands 0x28 (4-bit, 2 lines), 0x0C (display
     *   on, no cursor), 0x06 (entry: increment), then lcd_clear(). HAL_Delay is allowed here
     *   only (before the scheduler starts).
     */
    (void)send_nibble;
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
    /* TODO(C): Clamp row to 0..1 and col to 0..15. DDRAM address = col + (row ? 0x40 : 0x00). Send
     *   command 0x80 | address. Remember s_cur_row / s_cur_col.
     */
    (void)row; (void)col;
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
    /* TODO(C): For col 0..15: wanted = next char of s, or ' ' once s ended. If wanted !=
     *   s_shadow[row][col]: move the cursor ONLY if it is not already at (row, col), then
     *   lcd_putc(wanted). Unchanged characters cost zero I2C traffic.
     */
    (void)row; (void)s;
}

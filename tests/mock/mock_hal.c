/*
 * mock_hal.c - fake GPIO, I2C bus (HD44780/PCF8574 LCD + DHT20 emulators),
 * UART and time, so Core/Src can be compiled and tested on a PC.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mock_hal.h"
#include "board_config.h"

GPIO_TypeDef mockGPIOA = { "GPIOA", 0, 0xFFFF };
GPIO_TypeDef mockGPIOB = { "GPIOB", 0, 0xFFFF };
GPIO_TypeDef mockGPIOC = { "GPIOC", 0, 0xFFFF };

I2C_HandleTypeDef  hi2c1;
UART_HandleTypeDef huart2;

static uint32_t s_ms;
static uint32_t s_gpio_writes;
static void   (*s_gpio_cb)(void);

/* ---------------- time ---------------- */
void     HAL_Delay(uint32_t ms) { s_ms += ms; }
uint32_t HAL_GetTick(void)      { return s_ms; }
void     mock_advance_ms(uint32_t ms) { s_ms += ms; }

/* ---------------- GPIO ---------------- */
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *port, uint16_t pin)
{
    return (port->idr & pin) ? GPIO_PIN_SET : GPIO_PIN_RESET;
}

void HAL_GPIO_WritePin(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState s)
{
    if (s) port->odr |= pin; else port->odr &= (uint16_t)~pin;
    s_gpio_writes++;
    if (s_gpio_cb) s_gpio_cb();
}

void HAL_GPIO_TogglePin(GPIO_TypeDef *port, uint16_t pin)
{
    port->odr ^= pin;
    s_gpio_writes++;
    if (s_gpio_cb) s_gpio_cb();
}

void mock_set_input(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState level)
{
    if (level) port->idr |= pin; else port->idr &= (uint16_t)~pin;
}

uint8_t  mock_get_output(GPIO_TypeDef *port, uint16_t pin) { return (port->odr & pin) ? 1 : 0; }
uint32_t mock_gpio_write_count(void) { return s_gpio_writes; }
void     mock_on_gpio_write(void (*cb)(void)) { s_gpio_cb = cb; }

/* ---------------- UART ---------------- */
HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *h, const uint8_t *d, uint16_t n, uint32_t t)
{
    (void)h; (void)t;
    const char *e = getenv("MOCK_LOG");
    if (e && e[0] == '1') fwrite(d, 1, n, stdout);
    return HAL_OK;
}

/* ---------------- LCD emulator (PCF8574 -> HD44780, 4-bit) ---------------- */
static uint8_t  s_lcd_addr = 0x27;
static uint32_t s_lcd_bytes;
static char     s_ddram[2][17];
static uint8_t  s_lcd_ac;          /* address counter */
static uint8_t  s_lcd_4bit;
static uint8_t  s_lcd_have_hi;
static uint8_t  s_lcd_hi;
static uint8_t  s_lcd_prev = 0;

static void lcd_exec(uint8_t value, uint8_t rs)
{
    if (rs) {
        uint8_t row = (s_lcd_ac >= 0x40) ? 1 : 0;
        uint8_t col = s_lcd_ac & 0x3F;
        if (col < 16) s_ddram[row][col] = (char)value;
        s_lcd_ac++;
        return;
    }
    if (value & 0x80) {                    /* set DDRAM address */
        s_lcd_ac = value & 0x7F;
    } else if (value == 0x01) {            /* clear */
        memset(s_ddram, ' ', sizeof(s_ddram));
        s_ddram[0][16] = s_ddram[1][16] = '\0';
        s_lcd_ac = 0;
    }
    /* function set / display on / entry mode: accepted, ignored */
}

static void lcd_latch(uint8_t nib, uint8_t rs)   /* nib = high 4 bits */
{
    if (!s_lcd_4bit) {                     /* 8-bit interface during init */
        if ((nib & 0xF0) == 0x20) s_lcd_4bit = 1;
        s_lcd_have_hi = 0;
        return;
    }
    if (!s_lcd_have_hi) {
        s_lcd_hi = nib & 0xF0;
        s_lcd_have_hi = 1;
    } else {
        lcd_exec((uint8_t)(s_lcd_hi | (nib >> 4)), rs);
        s_lcd_have_hi = 0;
    }
}

static void lcd_rx_byte(uint8_t b)
{
    /* data is latched on the falling edge of EN (bit 2) */
    if ((s_lcd_prev & 0x04) && !(b & 0x04)) lcd_latch(s_lcd_prev & 0xF0, s_lcd_prev & 0x01);
    s_lcd_prev = b;
}

const char *mock_lcd_line(uint8_t row) { return s_ddram[row ? 1 : 0]; }
uint32_t    mock_i2c_lcd_bytes(void)    { return s_lcd_bytes; }
void        mock_i2c_lcd_bytes_reset(void) { s_lcd_bytes = 0; }
void        mock_i2c_set_lcd_addr(uint8_t a) { s_lcd_addr = a; }

/* ---------------- DHT20 emulator ---------------- */
static uint8_t  s_dht_present = 1;
static uint8_t  s_dht_corrupt;
static uint32_t s_dht_ready_at;
static uint8_t  s_dht_measuring;
static uint8_t  s_dht_status_req;
static uint32_t s_dht_raw_h, s_dht_raw_t;

void mock_i2c_set_dht20_present(uint8_t p)    { s_dht_present = p; }
void mock_i2c_set_dht20_corrupt_crc(uint8_t c) { s_dht_corrupt = c; }

void mock_dht20_set(int16_t t_x10, uint16_t h_x10)
{
    s_dht_raw_h = (uint32_t)(((uint64_t)h_x10 << 20) / 1000u);
    s_dht_raw_t = (uint32_t)(((uint64_t)(t_x10 + 500) << 20) / 2000u);
}

static uint8_t crc8(const uint8_t *d, int n)
{
    uint8_t c = 0xFF;
    for (int i = 0; i < n; i++) {
        c ^= d[i];
        for (int b = 0; b < 8; b++) c = (c & 0x80) ? (uint8_t)((c << 1) ^ 0x31) : (uint8_t)(c << 1);
    }
    return c;
}

/* ---------------- I2C ---------------- */
HAL_StatusTypeDef HAL_I2C_IsDeviceReady(I2C_HandleTypeDef *h, uint16_t addr, uint32_t tr, uint32_t t)
{
    (void)h; (void)tr; (void)t;
    uint8_t a = (uint8_t)(addr >> 1);
    if (s_lcd_addr && a == s_lcd_addr) return HAL_OK;
    if (s_dht_present && a == 0x38) return HAL_OK;
    return HAL_ERROR;
}

HAL_StatusTypeDef HAL_I2C_Master_Transmit(I2C_HandleTypeDef *h, uint16_t addr, uint8_t *d, uint16_t n, uint32_t t)
{
    (void)h; (void)t;
    uint8_t a = (uint8_t)(addr >> 1);
    if (s_lcd_addr && a == s_lcd_addr) {
        for (uint16_t i = 0; i < n; i++) lcd_rx_byte(d[i]);
        s_lcd_bytes += n;
        return HAL_OK;
    }
    if (a == 0x38 && s_dht_present) {
        if (n == 3 && d[0] == 0xAC && d[1] == 0x33) {
            s_dht_measuring = 1;
            s_dht_ready_at = s_ms + 80;
        } else if (n == 1 && d[0] == 0x71) {
            s_dht_status_req = 1;
        }
        return HAL_OK;
    }
    return HAL_ERROR;
}

HAL_StatusTypeDef HAL_I2C_Master_Receive(I2C_HandleTypeDef *h, uint16_t addr, uint8_t *d, uint16_t n, uint32_t t)
{
    (void)h; (void)t;
    uint8_t a = (uint8_t)(addr >> 1);
    if (a != 0x38 || !s_dht_present) return HAL_ERROR;

    uint8_t busy = (s_dht_measuring && s_ms < s_dht_ready_at) ? 0x80 : 0x00;
    if (n == 1) {
        d[0] = (uint8_t)(0x18 | busy);
        s_dht_status_req = 0;
        return HAL_OK;
    }
    uint8_t f[7];
    f[0] = (uint8_t)(0x18 | busy);
    f[1] = (uint8_t)(s_dht_raw_h >> 12);
    f[2] = (uint8_t)(s_dht_raw_h >> 4);
    f[3] = (uint8_t)(((s_dht_raw_h & 0x0F) << 4) | ((s_dht_raw_t >> 16) & 0x0F));
    f[4] = (uint8_t)(s_dht_raw_t >> 8);
    f[5] = (uint8_t)(s_dht_raw_t);
    f[6] = crc8(f, 6);
    if (s_dht_corrupt) f[6] ^= 0x5A;
    for (uint16_t i = 0; i < n && i < 7; i++) d[i] = f[i];
    if (!busy) s_dht_measuring = 0;
    return HAL_OK;
}

/* ---------------- reset ---------------- */
void mock_reset(void)
{
    s_ms = 0;
    s_gpio_writes = 0;
    s_gpio_cb = 0;
    mockGPIOA.odr = mockGPIOB.odr = mockGPIOC.odr = 0;
    /* traffic pins start at TL_BOOT_CODE, like MX_GPIO_Init would leave them */
    if (TL_BOOT_CODE & 2u) { TL1_A_GPIO_Port->odr |= TL1_A_Pin; TL2_A_GPIO_Port->odr |= TL2_A_Pin; }
    if (TL_BOOT_CODE & 1u) { TL1_B_GPIO_Port->odr |= TL1_B_Pin; TL2_B_GPIO_Port->odr |= TL2_B_Pin; }
    mockGPIOA.idr = mockGPIOB.idr = mockGPIOC.idr = 0xFFFF;   /* buttons released (active low) */
    s_lcd_addr = 0x27;
    s_lcd_bytes = 0;
    memset(s_ddram, ' ', sizeof(s_ddram));
    s_ddram[0][16] = s_ddram[1][16] = '\0';
    s_lcd_ac = 0; s_lcd_4bit = 0; s_lcd_have_hi = 0; s_lcd_prev = 0;
    s_dht_present = 1; s_dht_corrupt = 0; s_dht_measuring = 0; s_dht_status_req = 0;
    mock_dht20_set(285, 652);
}

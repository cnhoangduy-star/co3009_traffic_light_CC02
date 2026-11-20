/*
 * dht20.c
 *
 * Owner: C (display / I2C)
 *
 * Frame read after a measurement (7 bytes):
 *   [0] status  (bit7 = busy, bit3 = calibrated)
 *   [1..3]      humidity raw (20 bits)  = d1<<12 | d2<<4 | d3>>4
 *   [3..5]      temperature raw (20 bits) = (d3&0x0F)<<16 | d4<<8 | d5
 *   [6] CRC-8   poly 0x31, init 0xFF over bytes [0..5]
 *   RH[%] = raw / 2^20 * 100      T[C] = raw / 2^20 * 200 - 50
 */
#include "dht20.h"
#include "board_config.h"

#define DHT20_TIMEOUT_MS   10u
#define ADDR8              ((uint16_t)(DHT20_I2C_ADDR << 1))

static uint8_t  s_valid;
static uint8_t  s_fails = DHT20_MAX_FAILS;
static int16_t  s_temp_x10;
static uint16_t s_humi_x10;

static uint8_t tx(const uint8_t *buf, uint16_t n)
{
    return HAL_I2C_Master_Transmit(BOARD_I2C, ADDR8, (uint8_t *)buf, n, DHT20_TIMEOUT_MS) == HAL_OK;
}

static uint8_t rx(uint8_t *buf, uint16_t n)
{
    return HAL_I2C_Master_Receive(BOARD_I2C, ADDR8, buf, n, DHT20_TIMEOUT_MS) == HAL_OK;
}

uint8_t dht20_crc8(const uint8_t *data, uint8_t len)
{
    /* TODO(C): CRC-8, polynomial 0x31 (x^8+x^5+x^4+1), initial value 0xFF, no reflection, no final
     *   XOR. For each byte: crc ^= byte; 8 times: crc = (crc & 0x80) ? (crc << 1) ^ 0x31 :
     *   crc << 1.
     */
    (void)data; (void)len; return 0;
}

void dht20_convert(const uint8_t frame[7], int16_t *temp_x10, uint16_t *humi_x10)
{
    /* TODO(C): Extract the two 20-bit raws (see the header comment). Use 64-bit math with rounding:
     *   humi_x10 = (raw_h * 1000 + 2^19) >> 20 ; temp_x10 = ((raw_t * 2000 + 2^19) >> 20) -
     *   500.
     */
    (void)frame; *temp_x10 = 0; *humi_x10 = 0;
}

/* Datasheet "reset register" routine for registers 0x1B, 0x1C, 0x1E. */
static void reset_register(uint8_t reg)
{
    uint8_t cmd[3] = { reg, 0x00, 0x00 };
    uint8_t val[3] = { 0 };
    (void)tx(cmd, 3);
    HAL_Delay(5);
    (void)rx(val, 3);
    HAL_Delay(10);
    cmd[0] = (uint8_t)(0xB0u | reg);
    cmd[1] = val[1];
    cmd[2] = val[2];
    (void)tx(cmd, 3);
}

uint8_t dht20_init(void)
{
    /* TODO(C): Reset the module state (s_valid = 0, s_fails = DHT20_MAX_FAILS). Wait 100 ms after
     *   power-up. Send 0x71 and read 1 status byte (return 0 if I2C fails). If (status &
     *   0x18) != 0x18, run reset_register for 0x1B, 0x1C, 0x1E and wait 10 ms. Return 1.
     */
    (void)reset_register; return 0;
}

static void record_fail(void)
{
    if (s_fails < DHT20_MAX_FAILS) s_fails++;
    if (s_fails >= DHT20_MAX_FAILS) s_valid = 0;
}

uint8_t dht20_trigger(void)
{
    static const uint8_t cmd[3] = { 0xACu, 0x33u, 0x00u };
    if (tx(cmd, 3)) return 1;
    record_fail();
    return 0;
}

uint8_t dht20_read(void)
{
    /* TODO(C): Read 7 bytes. Fail (record_fail(), return 0) if I2C fails, if status bit7 (busy) is
     *   set, or if dht20_crc8(frame, 6) != frame[6]. On success: dht20_convert into
     *   s_temp_x10 / s_humi_x10, s_fails = 0, s_valid = 1, return 1.
     */
    return 0;
}

uint8_t  dht20_is_valid(void) { return s_valid; }
int16_t  dht20_temp_x10(void) { return s_temp_x10; }
uint16_t dht20_humi_x10(void) { return s_humi_x10; }

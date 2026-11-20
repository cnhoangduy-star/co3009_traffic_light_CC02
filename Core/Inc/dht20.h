/*
 * dht20.h - DHT20 (AHT20 core) temperature & humidity sensor, I2C 0x38
 *
 * Owner: C (display / I2C)
 *
 * Non-blocking use, driven by the scheduler (see app.c):
 *   periodic task (2 s)  -> dht20_trigger()     : send 0xAC 0x33 0x00
 *   ONE-SHOT task (+80 ms) -> dht20_read()      : read 7 bytes, CRC, convert
 * Values are fixed-point x10 (newlib-nano printf has no %f).
 */
#ifndef DHT20_H
#define DHT20_H

#include <stdint.h>

#define DHT20_MEASURE_MS     80u     /* datasheet: wait >= 80 ms        */
#define DHT20_MAX_FAILS      3u      /* consecutive fails -> invalid    */

/* Blocking (HAL_Delay) - call once before the scheduler starts.
 * Returns 1 if the sensor answered and is calibrated.                  */
uint8_t  dht20_init(void);
uint8_t  dht20_trigger(void);          /* 1 = command sent             */
uint8_t  dht20_read(void);             /* 1 = new valid sample stored  */
uint8_t  dht20_is_valid(void);
int16_t  dht20_temp_x10(void);         /* 28.5 C  -> 285               */
uint16_t dht20_humi_x10(void);         /* 65.2 %  -> 652               */

/* Pure helpers (no I2C) - unit tested on the PC */
uint8_t  dht20_crc8(const uint8_t *data, uint8_t len);
void     dht20_convert(const uint8_t frame[7], int16_t *temp_x10, uint16_t *humi_x10);

#endif /* DHT20_H */

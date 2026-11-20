/*
 * test_dht20.c - owner C
 */
#include "test.h"
#include "mock_hal.h"
#include "dht20.h"

TEST(crc8_matches_datasheet_example)
{
    /* poly 0x31, init 0xFF (same CRC as Sensirion: 0xBEEF -> 0x92) */
    const uint8_t zero[1] = { 0x00 };
    CHECK_EQ(dht20_crc8(zero, 1), 0xAC);
    const uint8_t v[2] = { 0xBE, 0xEF };
    CHECK_EQ(dht20_crc8(v, 2), 0x92);
    CHECK_EQ(dht20_crc8(v, 0), 0xFF);
    CHECK_EQ(dht20_crc8((const uint8_t *)"123456789", 9), 0xF7);   /* catalogue check value */
}

TEST(convert_known_frames)
{
    int16_t t; uint16_t h;
    /* raw_h = 0x80000 (50.0 %), raw_t = 0x60000 -> 0.375*200-50 = 25.0 C */
    const uint8_t f1[7] = { 0x1C, 0x80, 0x00, 0x06, 0x00, 0x00, 0x00 };
    dht20_convert(f1, &t, &h);
    CHECK_EQ(h, 500);
    CHECK_EQ(t, 250);
    /* raw_t = 0 -> -50.0 C, raw_h = 0 -> 0 % */
    const uint8_t f2[7] = { 0x1C, 0, 0, 0, 0, 0, 0 };
    dht20_convert(f2, &t, &h);
    CHECK_EQ(h, 0);
    CHECK_EQ(t, -500);
    /* raw_h max -> ~100.0 %, raw_t max -> ~150.0 C */
    const uint8_t f3[7] = { 0x1C, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0 };
    dht20_convert(f3, &t, &h);
    CHECK_EQ(h, 1000);
    CHECK_EQ(t, 1500);
}

TEST(full_measurement_cycle)
{
    mock_reset();
    mock_dht20_set(285, 652);
    CHECK_EQ(dht20_init(), 1);
    CHECK_EQ(dht20_is_valid(), 0);              /* nothing measured yet */
    CHECK_EQ(dht20_trigger(), 1);
    mock_advance_ms(80);
    CHECK_EQ(dht20_read(), 1);
    CHECK_EQ(dht20_is_valid(), 1);
    CHECK(dht20_temp_x10() >= 284 && dht20_temp_x10() <= 286);
    CHECK(dht20_humi_x10() >= 651 && dht20_humi_x10() <= 653);
}

TEST(negative_temperature)
{
    mock_reset();
    mock_dht20_set(-53, 400);
    dht20_init();
    dht20_trigger(); mock_advance_ms(80);
    CHECK_EQ(dht20_read(), 1);
    CHECK(dht20_temp_x10() >= -54 && dht20_temp_x10() <= -52);
}

TEST(busy_sensor_is_not_accepted)
{
    mock_reset();
    dht20_init();
    dht20_trigger();
    mock_advance_ms(20);                        /* too early */
    CHECK_EQ(dht20_read(), 0);
}

TEST(bad_crc_rejected_and_invalid_after_3_fails)
{
    mock_reset();
    dht20_init();
    dht20_trigger(); mock_advance_ms(80);
    CHECK_EQ(dht20_read(), 1);
    mock_i2c_set_dht20_corrupt_crc(1);
    for (int i = 0; i < 2; i++) { dht20_trigger(); mock_advance_ms(80); CHECK_EQ(dht20_read(), 0); }
    CHECK_EQ(dht20_is_valid(), 1);              /* 2 fails: keep last value */
    dht20_trigger(); mock_advance_ms(80); dht20_read();
    CHECK_EQ(dht20_is_valid(), 0);              /* 3rd fail: invalid */
    mock_i2c_set_dht20_corrupt_crc(0);
    dht20_trigger(); mock_advance_ms(80);
    CHECK_EQ(dht20_read(), 1);
    CHECK_EQ(dht20_is_valid(), 1);              /* recovers */
}

TEST(unplugged_sensor)
{
    mock_reset();
    mock_i2c_set_dht20_present(0);
    CHECK_EQ(dht20_init(), 0);
    CHECK_EQ(dht20_trigger(), 0);
    CHECK_EQ(dht20_read(), 0);
    CHECK_EQ(dht20_is_valid(), 0);
}

int main(void)
{
    printf("test_dht20 (owner C)\n");
    RUN(crc8_matches_datasheet_example);
    RUN(convert_known_frames);
    RUN(full_measurement_cycle);
    RUN(negative_temperature);
    RUN(busy_sensor_is_not_accepted);
    RUN(bad_crc_rejected_and_invalid_after_3_fails);
    RUN(unplugged_sensor);
    TEST_MAIN_END();
}

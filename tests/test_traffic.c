/*
 * test_traffic.c - owner B (traffic_light.c + led.c)
 */
#include "test.h"
#include "mock_hal.h"
#include "traffic_light.h"
#include "led.h"
#include "board_config.h"

static uint8_t code_of(uint8_t road)
{
    if (road == 1)
        return (uint8_t)((mock_get_output(TL1_A_GPIO_Port, TL1_A_Pin) << 1) | mock_get_output(TL1_B_GPIO_Port, TL1_B_Pin));
    return (uint8_t)((mock_get_output(TL2_A_GPIO_Port, TL2_A_Pin) << 1) | mock_get_output(TL2_B_GPIO_Port, TL2_B_Pin));
}

TEST(each_color_writes_its_code)
{
    mock_reset();
    traffic_init();
    CHECK_EQ(code_of(1), TL_CODE_RED);
    CHECK_EQ(code_of(2), TL_CODE_RED);
    const tl_color_t cols[] = { TL_OFF, TL_RED, TL_AMBER, TL_GREEN };
    const uint8_t    code[] = { TL_CODE_OFF, TL_CODE_RED, TL_CODE_AMBER, TL_CODE_GREEN };
    for (int i = 0; i < 4; i++) {
        traffic_set(1, cols[i]);
        CHECK_EQ(code_of(1), code[i]);
        CHECK_EQ(traffic_get(1), cols[i]);
        traffic_set(2, cols[3 - i]);
        CHECK_EQ(code_of(2), code[3 - i]);
        CHECK_EQ(traffic_get(2), cols[3 - i]);
    }
}

TEST(roads_do_not_touch_each_other)
{
    mock_reset();
    traffic_init();
    traffic_set(1, TL_GREEN);
    uint8_t c2 = code_of(2);
    traffic_set(1, TL_AMBER);
    traffic_set(1, TL_OFF);
    CHECK_EQ(code_of(2), c2);
}

TEST(invalid_arguments_are_ignored)
{
    mock_reset();
    traffic_init();
    uint32_t w = mock_gpio_write_count();
    traffic_set(0, TL_GREEN);
    traffic_set(3, TL_GREEN);
    traffic_set(1, (tl_color_t)7);
    CHECK_EQ(mock_gpio_write_count(), w);
    CHECK_EQ(traffic_get(1), TL_RED);
}

static tl_color_t g_target;
static int g_glitches;
static void on_write(void)
{
    uint8_t c1 = code_of(1);
    if (c1 == TL_CODE_GREEN && g_target != TL_GREEN) g_glitches++;
}

/* Changing color never flashes GREEN for a few cycles (pin-by-pin writes). */
TEST(no_green_glitch_between_pin_writes)
{
    const tl_color_t cols[] = { TL_OFF, TL_RED, TL_AMBER, TL_GREEN };
    mock_reset();
    g_glitches = 0;
    for (int from = 0; from < 4; from++)
        for (int to = 0; to < 4; to++) {
            mock_on_gpio_write(0);
            traffic_set(1, cols[from]);
            g_target = cols[to];
            mock_on_gpio_write(on_write);
            traffic_set(1, cols[to]);
            mock_on_gpio_write(0);
        }
    CHECK_EQ(g_glitches, 0);
}

TEST(leds)
{
    mock_reset();
    led_set(LED_1, 1);
    CHECK_EQ(mock_get_output(LED_1_GPIO_Port, LED_1_Pin), 1);
    led_toggle(LED_1);
    CHECK_EQ(mock_get_output(LED_1_GPIO_Port, LED_1_Pin), 0);
    led_set(LED_2, 1);
    CHECK_EQ(mock_get_output(LED_2_GPIO_Port, LED_2_Pin), 1);
    CHECK_EQ(mock_get_output(LED_1_GPIO_Port, LED_1_Pin), 0);
}

int main(void)
{
    printf("test_traffic (owner B)  codes OFF=%u RED=%u GREEN=%u AMBER=%u\n", TL_CODE_OFF, TL_CODE_RED, TL_CODE_GREEN, TL_CODE_AMBER);
    RUN(each_color_writes_its_code);
    RUN(roads_do_not_touch_each_other);
    RUN(invalid_arguments_are_ignored);
    RUN(no_green_glitch_between_pin_writes);
    RUN(leds);
    TEST_MAIN_END();
}

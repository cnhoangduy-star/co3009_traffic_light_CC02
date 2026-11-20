/*
 * test_button.c - owner B
 * Buttons are simulated as active-low (BTN_PRESSED_LEVEL = GPIO_PIN_RESET).
 */
#include "test.h"
#include "mock_hal.h"
#include "button.h"
#include "board_config.h"

static void set_btn(button_id_t id, int down)
{
    GPIO_PinState level = down ? BTN_PRESSED_LEVEL : !BTN_PRESSED_LEVEL;
    if (id == BTN_USER) level = down ? USER_BTN_PRESSED_LEVEL : !USER_BTN_PRESSED_LEVEL;
    switch (id) {
    case BTN_MODE: mock_set_input(BTN_1_GPIO_Port, BTN_1_Pin, level); break;
    case BTN_SEL:  mock_set_input(BTN_2_GPIO_Port, BTN_2_Pin, level); break;
    case BTN_INC:  mock_set_input(BTN_3_GPIO_Port, BTN_3_Pin, level); break;
    case BTN_DEC:  mock_set_input(BTN_4_GPIO_Port, BTN_4_Pin, level); break;
    default:       mock_set_input(USER_BTN_GPIO_Port, USER_BTN_Pin, level); break;
    }
}

static void scan(int n) { for (int i = 0; i < n; i++) button_scan(); }

static void setup(void)
{
    mock_reset();
    for (int i = 0; i < BTN_COUNT; i++) set_btn((button_id_t)i, 0);
    button_init();
    scan(5);
}

TEST(clean_press_gives_one_event)
{
    setup();
    set_btn(BTN_MODE, 1);
    scan(2);
    CHECK_EQ(button_pressed(BTN_MODE), 0);      /* not yet debounced (30 ms) */
    scan(1);
    CHECK_EQ(button_pressed(BTN_MODE), 1);
    CHECK_EQ(button_pressed(BTN_MODE), 0);      /* consumed */
    scan(20);
    CHECK_EQ(button_pressed(BTN_MODE), 0);      /* holding != new press */
    set_btn(BTN_MODE, 0);
    scan(5);
    CHECK_EQ(button_pressed(BTN_MODE), 0);
}

TEST(bouncing_press_counts_once)
{
    setup();
    int pattern[] = { 1, 0, 1, 1, 0, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 0, 0, 0, 0, 0 };
    int presses = 0;
    for (unsigned i = 0; i < sizeof(pattern) / sizeof(pattern[0]); i++) {
        set_btn(BTN_SEL, pattern[i]);
        button_scan();
        presses += button_pressed(BTN_SEL);
    }
    CHECK_EQ(presses, 1);
}

TEST(two_separate_presses_count_twice)
{
    setup();
    int presses = 0;
    for (int k = 0; k < 2; k++) {
        set_btn(BTN_INC, 1); for (int i = 0; i < 6; i++) { button_scan(); presses += button_pressed(BTN_INC); }
        set_btn(BTN_INC, 0); for (int i = 0; i < 6; i++) { button_scan(); presses += button_pressed(BTN_INC); }
    }
    CHECK_EQ(presses, 2);
}

TEST(long_press_and_repeat)
{
    setup();
    set_btn(BTN_INC, 1);
    int longs = 0, repeats = 0;
    /* hold 2.0 s = 200 scans: long at ~1.0 s, repeats at 1.0, 1.2, ..., 2.0 s */
    for (int i = 0; i < 200; i++) {
        button_scan();
        longs   += button_long_pressed(BTN_INC);
        repeats += button_repeat(BTN_INC);
    }
    CHECK_EQ(longs, 1);
    CHECK(repeats >= 5 && repeats <= 6);
    set_btn(BTN_INC, 0);
    scan(10);
    CHECK_EQ(button_repeat(BTN_INC), 0);
}

TEST(short_press_has_no_long_event)
{
    setup();
    set_btn(BTN_DEC, 1); scan(30);
    set_btn(BTN_DEC, 0); scan(10);
    CHECK_EQ(button_pressed(BTN_DEC), 1);
    CHECK_EQ(button_long_pressed(BTN_DEC), 0);
    CHECK_EQ(button_repeat(BTN_DEC), 0);
}

TEST(user_button_and_independence)
{
    setup();
    set_btn(BTN_USER, 1); scan(4);
    CHECK_EQ(button_pressed(BTN_USER), 1);
    CHECK_EQ(button_pressed(BTN_MODE), 0);
    CHECK_EQ(button_is_down(BTN_USER), 1);
    CHECK_EQ(button_is_down(BTN_MODE), 0);
}

TEST(clear_all_drops_pending_events)
{
    setup();
    set_btn(BTN_MODE, 1); set_btn(BTN_SEL, 1); scan(4);
    button_clear_all();
    CHECK_EQ(button_pressed(BTN_MODE), 0);
    CHECK_EQ(button_pressed(BTN_SEL), 0);
}

int main(void)
{
    printf("test_button (owner B)\n");
    RUN(clean_press_gives_one_event);
    RUN(bouncing_press_counts_once);
    RUN(two_separate_presses_count_twice);
    RUN(long_press_and_repeat);
    RUN(short_press_has_no_long_event);
    RUN(user_button_and_independence);
    RUN(clear_all_drops_pending_events);
    TEST_MAIN_END();
}

/*
 * test_system.c - owner A
 * The WHOLE firmware (app_init + every module + scheduler) on a simulated
 * board: 10 ms ticks, button presses on the GPIO pins, lights decoded back
 * from the pins after EVERY single pin write, LCD decoded from the I2C bytes.
 */
#include <stdlib.h>
#include "test.h"
#include "mock_hal.h"
#include "app.h"
#include "global.h"
#include "scheduler.h"
#include "lights.h"
#include "board_config.h"
#include "button.h"

/* ---------------- decoding the lights from the pins ---------------- */
static tl_color_t decode(uint8_t code)
{
    if (code == TL_CODE_RED)   return TL_RED;
    if (code == TL_CODE_GREEN) return TL_GREEN;
    if (code == TL_CODE_AMBER) return TL_AMBER;
    return TL_OFF;
}
static tl_color_t road(int r)
{
    if (r == 1) return decode((uint8_t)((mock_get_output(TL1_A_GPIO_Port, TL1_A_Pin) << 1) | mock_get_output(TL1_B_GPIO_Port, TL1_B_Pin)));
    return decode((uint8_t)((mock_get_output(TL2_A_GPIO_Port, TL2_A_Pin) << 1) | mock_get_output(TL2_B_GPIO_Port, TL2_B_Pin)));
}

/* Invariant checked after every pin write (catches even 1-cycle states). */
static long conflicts;
static void on_pin_write(void)
{
    tl_color_t a = road(1), b = road(2);
    if ((a == TL_GREEN && b != TL_RED) || (b == TL_GREEN && a != TL_RED)) conflicts++;
}

/* ---------------- time & buttons ---------------- */
static uint32_t t_ms;
static tl_color_t prev_sample[2];
static long green_to_red;           /* a road went GREEN -> RED with no AMBER */

static void sample(void)
{
    for (int r = 0; r < 2; r++) {
        tl_color_t c = road(r + 1);
        if (prev_sample[r] == TL_GREEN && c == TL_RED) green_to_red++;
        prev_sample[r] = c;
    }
}

static void step(void)
{
    mock_advance_ms(TICK_MS);
    t_ms += TICK_MS;
    app_tick();
    for (int g = 0; g < 100; g++) {
        const sTask *h = SCH_Peek(0);
        if (!h || !h->RunMe) break;
        app_loop();
    }
    sample();
}
static void wait_ms(uint32_t ms) { for (uint32_t i = 0; i < ms / TICK_MS; i++) step(); }

static void pin_of(button_id_t b, GPIO_TypeDef **p, uint16_t *n, GPIO_PinState *lvl)
{
    *lvl = BTN_PRESSED_LEVEL;
    switch (b) {
    case BTN_MODE: *p = BTN_1_GPIO_Port; *n = BTN_1_Pin; break;
    case BTN_SEL:  *p = BTN_2_GPIO_Port; *n = BTN_2_Pin; break;
    case BTN_INC:  *p = BTN_3_GPIO_Port; *n = BTN_3_Pin; break;
    case BTN_DEC:  *p = BTN_4_GPIO_Port; *n = BTN_4_Pin; break;
    default:       *p = USER_BTN_GPIO_Port; *n = USER_BTN_Pin; *lvl = USER_BTN_PRESSED_LEVEL; break;
    }
}
static void hold(button_id_t b, uint32_t ms)
{
    GPIO_TypeDef *p; uint16_t n; GPIO_PinState lvl;
    pin_of(b, &p, &n, &lvl);
    mock_set_input(p, n, lvl);
    wait_ms(ms);
    mock_set_input(p, n, lvl == GPIO_PIN_SET ? GPIO_PIN_RESET : GPIO_PIN_SET);
    wait_ms(60);                                   /* release + debounce */
}
static void press(button_id_t b) { hold(b, 80); }

static void boot(void)
{
    mock_reset();
    mock_on_gpio_write(on_pin_write);
    conflicts = 0; green_to_red = 0; t_ms = 0;
    prev_sample[0] = prev_sample[1] = TL_OFF;
    app_init();
}

/* wait until (road1, road2) == (a, b); returns elapsed ms or -1 */
static long wait_for(tl_color_t a, tl_color_t b, uint32_t timeout_ms)
{
    uint32_t t0 = t_ms;
    while (t_ms - t0 <= timeout_ms) {
        if (road(1) == a && road(2) == b) return (long)(t_ms - t0);
        step();
    }
    return -1;
}

/* how long the current pair stays unchanged */
static long duration_of_current(uint32_t limit)
{
    tl_color_t a = road(1), b = road(2);
    uint32_t t0 = t_ms;
    while (road(1) == a && road(2) == b && t_ms - t0 <= limit) step();
    return (long)(t_ms - t0);
}

#define NEAR(x, want) do { long _v = (x);                                       \
        if (!(_v >= (long)(want) - 20 && _v <= (long)(want) + 20))                \
            printf("    measured %ld ms, expected %ld ms\n", _v, (long)(want));   \
        CHECK(_v >= (long)(want) - 20 && _v <= (long)(want) + 20); } while (0)

/* ================================================================== */
TEST(boot_all_red_then_cycle_with_exact_durations)
{
    boot();
    CHECK_EQ(road(1), TL_RED);
    CHECK_EQ(road(2), TL_RED);
    CHECK_EQ(g_mode, MODE_AUTO);
    NEAR(duration_of_current(5000), ALL_RED_START_MS);          /* all red 2 s  */
    CHECK(road(1) == TL_RED && road(2) == TL_GREEN);
    NEAR(duration_of_current(9000), DEFAULT_GREEN_S * 1000);    /* R1 G2: 3 s   */
    CHECK(road(1) == TL_RED && road(2) == TL_AMBER);
    NEAR(duration_of_current(9000), DEFAULT_AMBER_S * 1000);    /* R1 A2: 2 s   */
    CHECK(road(1) == TL_GREEN && road(2) == TL_RED);
    NEAR(duration_of_current(9000), DEFAULT_GREEN_S * 1000);
    CHECK(road(1) == TL_AMBER && road(2) == TL_RED);
    NEAR(duration_of_current(9000), DEFAULT_AMBER_S * 1000);
    CHECK(road(1) == TL_RED && road(2) == TL_GREEN);
    CHECK_EQ(conflicts, 0);
    CHECK_EQ(green_to_red, 0);
}

TEST(red_lasts_green_plus_amber)
{
    boot();
    CHECK(wait_for(TL_AMBER, TL_RED, 20000) >= 0);           /* road 1 amber */
    CHECK(wait_for(TL_RED, TL_GREEN, 5000) >= 0);            /* road 1 turns red */
    uint32_t t0 = t_ms;
    while (road(1) == TL_RED) step();
    NEAR((long)(t_ms - t0), DEFAULT_RED_S * 1000);
}

TEST(lcd_shows_auto_and_environment)
{
    boot();
    wait_ms(3000);
    CHECK(strncmp(mock_lcd_line(0), "AUTO 1:R", 8) == 0);
    CHECK_STR(mock_lcd_line(1), "T:28.5C H:65.2% ");
}

TEST(env_one_shot_does_not_leak_tasks)
{
    boot();
    wait_ms(500);
    uint8_t base = SCH_Get_Count();
    uint8_t maxc = base;
    for (int i = 0; i < 6000; i++) { step(); if (SCH_Get_Count() > maxc) maxc = SCH_Get_Count(); }
    CHECK(maxc <= base + 1);                    /* only the transient one-shot */
    CHECK(SCH_Get_Count() <= base + 1);
}

TEST(auto_to_manual_during_amber_finishes_amber)
{
    boot();
    CHECK(wait_for(TL_RED, TL_AMBER, 20000) >= 0);
    wait_ms(500);                                /* 1.5 s of amber left */
    press(BTN_MODE);                             /* ~140 ms spent pressing */
    CHECK_EQ(g_mode, MODE_MANUAL);
    CHECK(road(1) == TL_RED && road(2) == TL_AMBER);   /* lights unchanged */
    long rest = wait_for(TL_GREEN, TL_RED, 5000);
    CHECK(rest >= 1200 && rest <= 1500);         /* the REMAINING amber, not a new one */
    wait_ms(20000);                              /* manual holds */
    CHECK(road(1) == TL_GREEN && road(2) == TL_RED);
    CHECK(strncmp(mock_lcd_line(0), "MAN  1:G-- 2:R--", 16) == 0);
    CHECK_EQ(green_to_red, 0);
}

TEST(manual_next_phase_goes_through_amber_and_ignores_extra_presses)
{
    boot();
    wait_ms(2500);                               /* in R1_G2 */
    press(BTN_MODE);
    CHECK_EQ(g_mode, MODE_MANUAL);
    CHECK(road(1) == TL_RED && road(2) == TL_GREEN);
    press(BTN_SEL);
    CHECK(road(1) == TL_RED && road(2) == TL_AMBER);
    press(BTN_SEL); press(BTN_SEL);              /* ignored during amber */
    CHECK(wait_for(TL_GREEN, TL_RED, 3000) >= 0);
    wait_ms(3000);
    CHECK(road(1) == TL_GREEN && road(2) == TL_RED); /* extra presses not queued */
    press(BTN_SEL);
    CHECK(road(1) == TL_AMBER && road(2) == TL_RED);
    CHECK(wait_for(TL_RED, TL_GREEN, 3000) >= 0);
    CHECK_EQ(conflicts, 0);
    CHECK_EQ(green_to_red, 0);
}

TEST(manual_to_tuning_blinks_amber_both_roads)
{
    boot();
    wait_ms(2500);
    press(BTN_MODE);
    press(BTN_MODE);
    CHECK_EQ(g_mode, MODE_TUNING);
    int on = 0, off = 0, other = 0;
    for (int i = 0; i < 300; i++) {
        step();
        if (road(1) == TL_AMBER && road(2) == TL_AMBER) on++;
        else if (road(1) == TL_OFF && road(2) == TL_OFF) off++;
        else other++;
    }
    CHECK(on > 120 && off > 120);
    CHECK_EQ(other, 0);
    CHECK(strncmp(mock_lcd_line(0), "TUNE RED   = 05s", 16) == 0);
    CHECK_EQ(green_to_red, 0);
}

static void goto_tuning(void)
{
    boot();
    wait_ms(2500);
    press(BTN_MODE);
    press(BTN_MODE);
}

TEST(invalid_commit_is_rejected_valid_commit_applies)
{
    goto_tuning();
    press(BTN_INC);                              /* R = 6, G = 3, A = 2 -> invalid */
    CHECK_EQ(g_mode, MODE_TUNING);
    press(BTN_MODE);                             /* try to commit */
    CHECK_EQ(g_mode, MODE_TUNING);               /* rejected */
    CHECK(strncmp(mock_lcd_line(1), "ERR: R != G+A", 13) == 0);
    CHECK_EQ(g_time_red, DEFAULT_RED_S);         /* nothing changed */
    press(BTN_SEL);                              /* -> GREEN */
    press(BTN_INC);                              /* G = 4: 6 = 4 + 2 valid */
    CHECK(strncmp(mock_lcd_line(1), "R06 G04 A02 OK", 14) == 0);
    press(BTN_MODE);
    CHECK_EQ(g_mode, MODE_AUTO);
    CHECK_EQ(g_time_red, 6); CHECK_EQ(g_time_green, 4); CHECK_EQ(g_time_amber, 2);
    CHECK(road(1) == TL_RED && road(2) == TL_RED);   /* restarts with all red */
    long all_red = duration_of_current(5000);        /* minus the ~110 ms spent in press() */
    CHECK(all_red >= 1800 && all_red <= 2000);
    NEAR(duration_of_current(9000), 4000);           /* new green */
}

TEST(cancel_with_user_button_keeps_old_times)
{
    goto_tuning();
    press(BTN_INC); press(BTN_INC);
    press(BTN_USER);
    CHECK_EQ(g_mode, MODE_AUTO);
    CHECK_EQ(g_time_red, DEFAULT_RED_S);
}

TEST(cancel_by_holding_sel_keeps_old_times)
{
    goto_tuning();
    press(BTN_INC);                              /* R = 6 (not saved) */
    hold(BTN_SEL, 1200);                         /* 4-button cancel */
    CHECK_EQ(g_mode, MODE_AUTO);
    CHECK_EQ(g_time_red, DEFAULT_RED_S);
    CHECK(road(1) == TL_RED && road(2) == TL_RED);
}

TEST(idle_timeout_returns_to_auto)
{
    goto_tuning();
    wait_ms(TUNING_IDLE_MS - 1000);
    CHECK_EQ(g_mode, MODE_TUNING);
    wait_ms(1500);
    CHECK_EQ(g_mode, MODE_AUTO);
}

TEST(hold_inc_auto_repeats_and_clamps)
{
    goto_tuning();
    hold(BTN_INC, 2000);                         /* 1 press + repeats at 1.0..2.0 s */
    CHECK(strncmp(mock_lcd_line(0), "TUNE RED   = 1", 14) == 0);   /* 11 or 12 */
    hold(BTN_INC, 20000);
    CHECK(strncmp(mock_lcd_line(0), "TUNE RED   = 99s", 16) == 0);
    hold(BTN_DEC, 25000);
    CHECK(strncmp(mock_lcd_line(0), "TUNE RED   = 01s", 16) == 0);
}

TEST(sensor_unplugged_shows_dashes)
{
    boot();
    mock_i2c_set_dht20_present(0);
    wait_ms(10000);
    CHECK_STR(mock_lcd_line(1), "T:--.-C H:--.-% ");
    CHECK_EQ(g_mode, MODE_AUTO);                 /* traffic unaffected */
}

TEST(only_one_sub_fsm_task_at_a_time)
{
    boot();
    wait_ms(1000);
    uint8_t n = SCH_Get_Count();
    for (int i = 0; i < 9; i++) {                /* AUTO->MAN->TUNE(cancel)->... */
        press(i % 3 == 2 ? BTN_USER : BTN_MODE);
        wait_ms(300);
        CHECK(SCH_Get_Count() <= n + 1);
    }
}

/* Random button storm: 2 hours of simulated time, all invariants hold. */
TEST(random_button_storm_two_hours)
{
    boot();
    srand(2026);
    const button_id_t btns[] = { BTN_MODE, BTN_SEL, BTN_INC, BTN_DEC, BTN_USER };
    uint32_t end = 2u * 3600u * 1000u;
    long mode_changes = 0;
    app_mode_t last = g_mode;
    int fail0 = t_fail;
    while (t_ms < end) {
        int r = rand() % 100;
        if (r < 50)      wait_ms((uint32_t)(rand() % 3000));
        else if (r < 95) hold(btns[rand() % 5], (uint32_t)(20 + rand() % 400));
        else             hold(btns[rand() % 5], (uint32_t)(900 + rand() % 2500));
        if (g_mode != last) { mode_changes++; last = g_mode; }
        CHECK(g_mode <= MODE_TUNING);
        if (t_fail != fail0) break;
    }
    printf("    storm: %u s simulated, %ld mode changes\n", t_ms / 1000u, mode_changes);
    CHECK(mode_changes > 100);
    CHECK_EQ(conflicts, 0);                      /* never green vs non-red, even 1 cycle */
    CHECK_EQ(green_to_red, 0);                   /* green always via amber */
    CHECK_EQ(lights_violation_count(), 0);       /* FSMs never asked for an unsafe pair */
    CHECK(SCH_Get_Count() <= 8);
}

int main(void)
{
    printf("test_system (owner A)\n");
    RUN(boot_all_red_then_cycle_with_exact_durations);
    RUN(red_lasts_green_plus_amber);
    RUN(lcd_shows_auto_and_environment);
    RUN(env_one_shot_does_not_leak_tasks);
    RUN(auto_to_manual_during_amber_finishes_amber);
    RUN(manual_next_phase_goes_through_amber_and_ignores_extra_presses);
    RUN(manual_to_tuning_blinks_amber_both_roads);
    RUN(invalid_commit_is_rejected_valid_commit_applies);
    RUN(cancel_with_user_button_keeps_old_times);
    RUN(cancel_by_holding_sel_keeps_old_times);
    RUN(idle_timeout_returns_to_auto);
    RUN(hold_inc_auto_repeats_and_clamps);
    RUN(sensor_unplugged_shows_dashes);
    RUN(only_one_sub_fsm_task_at_a_time);
    RUN(random_button_storm_two_hours);
    TEST_MAIN_END();
}

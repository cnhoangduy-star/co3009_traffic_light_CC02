/*
 * test_display.c - owner C
 * display.c is tested against fakes/fake_app_state.c, so it does not
 * depend on owner A's progress.
 */
#include "test.h"
#include "mock_hal.h"
#include "display.h"
#include "global.h"
#include "lcd.h"

extern tl_color_t   fake_road[2];
extern uint8_t      fake_auto_cd[2], fake_manual_cd, fake_val[3], fake_valid, fake_err, fake_env_valid;
extern tune_field_t fake_field;
extern int16_t      fake_temp;
extern uint16_t     fake_humi;

static char l1[17], l2[17];
static void render(void) { memset(l1, '#', 17); memset(l2, '#', 17); display_render(l1, l2); }

TEST(auto_screen)
{
    g_mode = MODE_AUTO;
    fake_road[0] = TL_RED; fake_road[1] = TL_GREEN;
    fake_auto_cd[0] = 5; fake_auto_cd[1] = 3;
    fake_env_valid = 1; fake_temp = 285; fake_humi = 652;
    render();
    CHECK_STR(l1, "AUTO 1:R05 2:G03");
    CHECK_STR(l2, "T:28.5C H:65.2%");
}

TEST(auto_amber_and_big_numbers_clamped)
{
    g_mode = MODE_AUTO;
    fake_road[0] = TL_AMBER; fake_road[1] = TL_RED;
    fake_auto_cd[0] = 2; fake_auto_cd[1] = 150;
    render();
    CHECK_STR(l1, "AUTO 1:A02 2:R99");
    CHECK(strlen(l1) <= 16);
}

TEST(env_invalid_and_negative)
{
    g_mode = MODE_AUTO;
    fake_env_valid = 0;
    render();
    CHECK_STR(l2, "T:--.-C H:--.-%");
    fake_env_valid = 1; fake_temp = -53; fake_humi = 400;
    render();
    CHECK_STR(l2, "T:-5.3C H:40.0%");
    fake_temp = -7; render();
    CHECK_STR(l2, "T:-0.7C H:40.0%");
    fake_temp = 0; fake_humi = 1000; render();
    CHECK_STR(l2, "T:0.0C H:100.0%");
    CHECK(strlen(l2) <= 16);
}

TEST(manual_screen_hold_and_amber)
{
    g_mode = MODE_MANUAL;
    fake_env_valid = 1; fake_temp = 285; fake_humi = 652;
    fake_road[0] = TL_GREEN; fake_road[1] = TL_RED; fake_manual_cd = 0;
    render();
    CHECK_STR(l1, "MAN  1:G-- 2:R--");
    fake_road[0] = TL_AMBER; fake_manual_cd = 2;
    render();
    CHECK_STR(l1, "MAN  1:A02 2:R--");
    fake_road[0] = TL_RED; fake_road[1] = TL_AMBER;
    render();
    CHECK_STR(l1, "MAN  1:R-- 2:A02");
}

TEST(tuning_screen)
{
    g_mode = MODE_TUNING;
    fake_field = FIELD_GREEN;
    fake_val[0] = 5; fake_val[1] = 3; fake_val[2] = 2;
    fake_valid = 1; fake_err = 0;
    render();
    CHECK_STR(l1, "TUNE GREEN = 03s");
    CHECK_STR(l2, "R05 G03 A02 OK");
    fake_field = FIELD_RED; fake_val[0] = 9; fake_valid = 0;
    render();
    CHECK_STR(l1, "TUNE RED   = 09s");
    CHECK_STR(l2, "R09 G03 A02 !!");
    fake_err = 1;
    render();
    CHECK_STR(l2, "ERR: R != G+A");
    fake_err = 0;
}

TEST(update_reaches_the_lcd)
{
    mock_reset();
    lcd_init();
    g_mode = MODE_AUTO;
    fake_road[0] = TL_RED; fake_road[1] = TL_GREEN;
    fake_auto_cd[0] = 5; fake_auto_cd[1] = 3;
    fake_env_valid = 1; fake_temp = 285; fake_humi = 652;
    display_update();
    CHECK_STR(mock_lcd_line(0), "AUTO 1:R05 2:G03");
    CHECK_STR(mock_lcd_line(1), "T:28.5C H:65.2% ");
}

int main(void)
{
    printf("test_display (owner C)\n");
    RUN(auto_screen);
    RUN(auto_amber_and_big_numbers_clamped);
    RUN(env_invalid_and_negative);
    RUN(manual_screen_hold_and_amber);
    RUN(tuning_screen);
    RUN(update_reaches_the_lcd);
    TEST_MAIN_END();
}

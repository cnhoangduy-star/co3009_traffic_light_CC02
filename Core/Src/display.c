/*
 * display.c
 *
 * Owner: C (display / I2C)
 * Reads state only through public APIs; never calls HAL.
 */
#include <stdio.h>
#include "display.h"
#include "global.h"
#include "lights.h"
#include "fsm_automatic.h"
#include "fsm_manual.h"
#include "fsm_tuning.h"
#include "dht20.h"
#include "lcd.h"

/* Every line is formatted into a 32-byte scratch buffer, then cut to 16
 * columns: no format-truncation warnings, never an overflow.            */
#define SCRATCH  32u

static void fit16(char *dst, const char *src)
{
    uint8_t i = 0;
    for (; i < 16u && src[i] != '\0'; i++) dst[i] = src[i];
    dst[i] = '\0';
}

static char color_char(tl_color_t c)
{
    switch (c) {
    case TL_RED:   return 'R';
    case TL_GREEN: return 'G';
    case TL_AMBER: return 'A';
    default:       return '-';
    }
}

static void render_env(char *l2)
{
char b[SCRATCH];
    if (!dht20_is_valid()) { fit16(l2, "T:--.-C H:--.-%"); return; }
    int32_t t = dht20_temp_x10();
    unsigned a = (unsigned)(t < 0 ? -t : t), h = dht20_humi_x10();
    snprintf(b, sizeof b, "T:%s%u.%uC H:%u.%u%%", t < 0 ? "-" : "",
             a / 10u, a % 10u, h / 10u, h % 10u);
    fit16(l2, b);
}

void display_render(char line1[17], char line2[17])
{
static const char *const field_name[FIELD_COUNT] = {"RED  ", "GREEN", "AMBER"};
    char b1[SCRATCH], b2[SCRATCH];
    unsigned a, b;
    switch (g_mode) {
    case MODE_AUTO:
        a = fsm_automatic_countdown_s(1); b = fsm_automatic_countdown_s(2);
        snprintf(b1, sizeof b1, "AUTO 1:%c%02u 2:%c%02u", color_char(lights_get(1)),
                 a > 99 ? 99 : a, color_char(lights_get(2)), b > 99 ? 99 : b);
        render_env(line2); break;
    case MODE_MANUAL:
        a = fsm_manual_countdown_s(); if (a > 99) a = 99;
        {
            char cd1[3] = "--", cd2[3] = "--";
            if (a && lights_get(1) == TL_AMBER) snprintf(cd1, sizeof cd1, "%02u", a);
            if (a && lights_get(2) == TL_AMBER) snprintf(cd2, sizeof cd2, "%02u", a);
            snprintf(b1, sizeof b1, "MAN  1:%c%s 2:%c%s",
                     color_char(lights_get(1)), cd1, color_char(lights_get(2)), cd2);
        }
        render_env(line2); break;
    case MODE_TUNING: {
        tune_field_t f = fsm_tuning_field(); if (f >= FIELD_COUNT) f = FIELD_RED;
        a = fsm_tuning_value(f);
        snprintf(b1, sizeof b1, "TUNE %s = %02us", field_name[f], a > 99 ? 99 : a);
        unsigned r = fsm_tuning_value(FIELD_RED), g = fsm_tuning_value(FIELD_GREEN);
        unsigned y = fsm_tuning_value(FIELD_AMBER);
        if (fsm_tuning_error_shown()) snprintf(b2, sizeof b2, "ERR: R != G+A");
        else snprintf(b2, sizeof b2, "R%02u G%02u A%02u %s", r > 99 ? 99 : r,
                      g > 99 ? 99 : g, y > 99 ? 99 : y, fsm_tuning_pending_valid() ? "OK" : "!!");
        fit16(line2, b2); break;
    }
    default: snprintf(b1, sizeof b1, "ERR: MODE"); render_env(line2); break;
    }
    fit16(line1, b1);
}

void display_update(void)
{
    char l1[17], l2[17];
    display_render(l1, l2);
    lcd_print_line(0, l1);
    lcd_print_line(1, l2);
}

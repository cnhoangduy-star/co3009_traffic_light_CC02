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
    /* TODO(C): If !dht20_is_valid(): "T:--.-C H:--.-%". Else print temperature with ONE decimal
     *   from the x10 integer, handling negatives by hand (sign + abs/10 + '.' + abs%10),
     *   e.g. "T:28.5C H:65.2%", "T:-5.3C H:40.0%". No %f (newlib-nano). Format into b[] then
     *   fit16(l2, b).
     */
    (void)b; fit16(l2, "T:--.-C H:--.-%");
}

void display_render(char line1[17], char line2[17])
{
    static const char *const field_name[FIELD_COUNT] = { "RED  ", "GREEN", "AMBER" };
    char b1[SCRATCH], b2[SCRATCH];

    /* TODO(C): switch (g_mode), following the layout in display.h exactly. AUTO: colors from
     *   lights_get(1/2), seconds from fsm_automatic_countdown_s(1/2) as %02u. MANUAL:
     *   countdown = fsm_manual_countdown_s(); print "--" when it is 0. TUNING: line 1 from
     *   fsm_tuning_field()/fsm_tuning_value(); line 2 = error text if
     *   fsm_tuning_error_shown(), else "R%02u G%02u A%02u %s" with "OK" or "!!" from
     *   fsm_tuning_pending_valid(). Clamp numbers to 99. Format into b1/b2 (32 bytes) then
     *   fit16(line1, b1), fit16(line2, b2).
     */
    (void)b1; (void)b2; (void)field_name; (void)color_char; (void)render_env; fit16(line1, "TODO display"); fit16(line2, "");
}

void display_update(void)
{
    char l1[17], l2[17];
    display_render(l1, l2);
    lcd_print_line(0, l1);
    lcd_print_line(1, l2);
}

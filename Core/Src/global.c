/*
 * global.c
 *
 * Owner: A (core)
 */
#include "global.h"

app_mode_t g_mode;
uint8_t    g_time_red;
uint8_t    g_time_green;
uint8_t    g_time_amber;

void global_init(void)
{
    g_mode       = MODE_AUTO;
    g_time_red   = DEFAULT_RED_S;
    g_time_green = DEFAULT_GREEN_S;
    g_time_amber = DEFAULT_AMBER_S;
}

uint8_t global_times_valid(uint8_t red, uint8_t green, uint8_t amber)
{
    /* TODO(A): Every value must be in [TIME_MIN_S, TIME_MAX_S] and red must equal green + amber
     *   (use a wider type for the sum). Explain WHY in the report: road 1 is red while road
     *   2 shows green then amber.
     */
    (void)red; (void)green; (void)amber; return 0;
}

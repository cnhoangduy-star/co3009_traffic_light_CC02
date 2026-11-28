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
    if (red < TIME_MIN_S || red > TIME_MAX_S) return 0u;
    if (green < TIME_MIN_S || green > TIME_MAX_S) return 0u;
    if (amber < TIME_MIN_S || amber > TIME_MAX_S) return 0u;
    return ((uint16_t)red == (uint16_t)green + (uint16_t)amber) ? 1u : 0u;
}

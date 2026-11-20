/*
 * fake_app_state.c - lets owner C test display.c WITHOUT owner A's FSMs.
 * Implements the public getters display.c uses, backed by plain variables
 * the test sets directly (fake_*).
 */
#include "global.h"
#include "lights.h"
#include "fsm_automatic.h"
#include "fsm_manual.h"
#include "fsm_tuning.h"
#include "dht20.h"

app_mode_t g_mode;
uint8_t    g_time_red, g_time_green, g_time_amber;

tl_color_t   fake_road[2]      = { TL_RED, TL_GREEN };
uint8_t      fake_auto_cd[2]   = { 5, 3 };
uint8_t      fake_manual_cd    = 0;
tune_field_t fake_field        = FIELD_RED;
uint8_t      fake_val[3]       = { 5, 3, 2 };
uint8_t      fake_valid        = 1;
uint8_t      fake_err          = 0;
uint8_t      fake_env_valid    = 1;
int16_t      fake_temp         = 285;
uint16_t     fake_humi         = 652;

tl_color_t   lights_get(uint8_t road)               { return fake_road[road == 2 ? 1 : 0]; }
uint8_t      fsm_automatic_countdown_s(uint8_t road) { return fake_auto_cd[road == 2 ? 1 : 0]; }
uint8_t      fsm_manual_countdown_s(void)           { return fake_manual_cd; }
tune_field_t fsm_tuning_field(void)                 { return fake_field; }
uint8_t      fsm_tuning_value(tune_field_t f)       { return f < FIELD_COUNT ? fake_val[f] : 0; }
uint8_t      fsm_tuning_pending_valid(void)         { return fake_valid; }
uint8_t      fsm_tuning_error_shown(void)           { return fake_err; }
uint8_t      dht20_is_valid(void)                   { return fake_env_valid; }
int16_t      dht20_temp_x10(void)                   { return fake_temp; }
uint16_t     dht20_humi_x10(void)                   { return fake_humi; }

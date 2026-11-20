/*
 * global.h - shared application state (guide 6.2)
 *
 * Owner: A (core)
 */
#ifndef GLOBAL_H
#define GLOBAL_H

#include <stdint.h>
#include "board_config.h"
#include "traffic_light.h"

/* Convert milliseconds to scheduler ticks. */
#define SCH_MS(ms)              ((uint32_t)(ms) / TICK_MS)

/* ---- Main modes --------------------------------------------------- */
typedef enum {
    MODE_AUTO = 0,
    MODE_MANUAL,
    MODE_TUNING
} app_mode_t;

/* ---- Phases shared by the automatic and manual FSMs --------------- */
typedef enum {
    PH_ALL_RED = 0,   /* both RED - start-up clearance              */
    PH_R1_G2,         /* road 1 RED,   road 2 GREEN                 */
    PH_R1_A2,         /* road 1 RED,   road 2 AMBER                 */
    PH_G1_R2,         /* road 1 GREEN, road 2 RED                   */
    PH_A1_R2,         /* road 1 AMBER, road 2 RED                   */
    PH_COUNT
} phase_t;

/* ---- Durations (seconds) ------------------------------------------ */
#define TIME_MIN_S              1u
#define TIME_MAX_S              99u
#define DEFAULT_RED_S           5u
#define DEFAULT_GREEN_S         3u
#define DEFAULT_AMBER_S         2u
/* Validity rule (two-road cycle): RED = GREEN + AMBER, all in [1, 99]. */

#define ALL_RED_START_MS        2000u    /* clearance when (re)entering AUTO */
#define BLINK_HALF_PERIOD_MS    500u     /* amber blink in TUNING            */
#define TUNING_IDLE_MS          30000u   /* no button for 30 s -> cancel     */
#define MSG_SHOW_MS             2000u    /* LCD error message                */

typedef enum {
    FIELD_RED = 0,
    FIELD_GREEN,
    FIELD_AMBER,
    FIELD_COUNT
} tune_field_t;

/* ---- Shared variables --------------------------------------------- */
extern app_mode_t g_mode;
extern uint8_t    g_time_red;      /* committed durations (s) */
extern uint8_t    g_time_green;
extern uint8_t    g_time_amber;

void global_init(void);
/* 1 if (red, green, amber) satisfies the validity rule above. */
uint8_t global_times_valid(uint8_t red, uint8_t green, uint8_t amber);

#endif /* GLOBAL_H */

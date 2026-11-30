/*
 * lights.c - safety interlock
 *
 * Owner: A (core)
 */
#include "lights.h"
#include "debug_log.h"

static tl_color_t s_road[2];
static uint8_t    s_valid;        /* s_road reflects the hardware */
static uint32_t   s_violations;

void lights_init(void)
{
    s_valid = 0;
    s_violations = 0;
    (void)lights_apply(TL_RED, TL_RED);
}

uint8_t lights_is_safe(tl_color_t r1, tl_color_t r2)
{
    if (r1 == TL_RED   && r2 == TL_GREEN) return 1u;
    if (r1 == TL_GREEN && r2 == TL_RED)   return 1u;
    if (r1 == TL_RED   && r2 == TL_AMBER) return 1u;
    if (r1 == TL_AMBER && r2 == TL_RED)   return 1u;
    if (r1 == TL_RED   && r2 == TL_RED)   return 1u;
    if (r1 == TL_AMBER && r2 == TL_AMBER) return 1u;
    if (r1 == TL_OFF   && r2 == TL_OFF)   return 1u;
    return 0u;
}

uint8_t lights_apply(tl_color_t r1, tl_color_t r2)
{
    uint8_t ok = lights_is_safe(r1, r2);
    if (!ok) {
        s_violations++;
        LOG("INTERLOCK VIOLATION (%u,%u) -> RED/RED\r\n", (unsigned)r1, (unsigned)r2);
        r1 = TL_RED;
        r2 = TL_RED;
    }
    if (s_valid && s_road[0] == r1 && s_road[1] == r2) {
        return ok;
    }
    if ((s_valid && s_road[1] == TL_GREEN) || r1 == TL_GREEN) {
        traffic_set(TL_ROAD_2, r2);
        traffic_set(TL_ROAD_1, r1);
    } else {
        traffic_set(TL_ROAD_1, r1);
        traffic_set(TL_ROAD_2, r2);
    }
    s_road[0] = r1;
    s_road[1] = r2;
    s_valid   = 1u;
    return ok;
}

void lights_phase_colors(phase_t ph, tl_color_t *r1, tl_color_t *r2)
{
    switch (ph) {
    case PH_R1_G2: *r1 = TL_RED;   *r2 = TL_GREEN; break;
    case PH_R1_A2: *r1 = TL_RED;   *r2 = TL_AMBER; break;
    case PH_G1_R2: *r1 = TL_GREEN; *r2 = TL_RED;   break;
    case PH_A1_R2: *r1 = TL_AMBER; *r2 = TL_RED;   break;
    case PH_ALL_RED:
    default:       *r1 = TL_RED;   *r2 = TL_RED;   break;
    }
}

void lights_apply_phase(phase_t ph)
{
    tl_color_t r1, r2;
    lights_phase_colors(ph, &r1, &r2);
    (void)lights_apply(r1, r2);
}

tl_color_t lights_get(uint8_t road)
{
    if (road == TL_ROAD_1) return s_road[0];
    if (road == TL_ROAD_2) return s_road[1];
    return TL_OFF;
}

uint32_t lights_violation_count(void) { return s_violations; }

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
    /* TODO(A): Return 1 only for the whitelisted pairs listed in lights.h. Everything else (in
     *   particular any pair where one road is GREEN and the other is not RED) returns 0.
     */
    (void)r1; (void)r2; return 0;
}

uint8_t lights_apply(tl_color_t r1, tl_color_t r2)
{
    /* TODO(A): If the pair is not safe: count a violation, LOG it, and replace it by (RED, RED). If
     *   the pair equals what is already shown (s_valid), do nothing. Otherwise call
     *   traffic_set for BOTH roads in a safe ORDER: the road that is currently GREEN changes
     *   first, the road that becomes GREEN changes last, so no intermediate pair is unsafe.
     *   Return 1 if the requested pair was applied.
     */
    (void)r1; (void)r2; return 0;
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

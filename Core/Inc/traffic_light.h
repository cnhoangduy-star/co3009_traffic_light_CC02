/*
 * traffic_light.h - drive the two 2-pin traffic light modules
 *
 * Owner: B (I/O)
 *
 * Raw driver: it does NOT check safety. The application always goes
 * through lights_apply() (lights.h), which enforces the interlock.
 */
#ifndef TRAFFIC_LIGHT_H
#define TRAFFIC_LIGHT_H

#include <stdint.h>

typedef enum {
    TL_OFF = 0,
    TL_RED,
    TL_AMBER,
    TL_GREEN,
    TL_COLOR_COUNT
} tl_color_t;

#define TL_ROAD_1   1u
#define TL_ROAD_2   2u

void       traffic_init(void);                           /* both RED   */
void       traffic_set(uint8_t road, tl_color_t color);  /* road 1 / 2 */
tl_color_t traffic_get(uint8_t road);                    /* last set   */

#endif /* TRAFFIC_LIGHT_H */

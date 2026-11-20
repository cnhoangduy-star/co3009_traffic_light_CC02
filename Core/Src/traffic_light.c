/*
 * traffic_light.c
 *
 * Owner: B (I/O)
 * The ONLY file that writes the traffic light pins.
 */
#include "traffic_light.h"
#include "board_config.h"

/* Compile-time check: the 4 codes in board_config.h must be distinct 2-bit values. */
#define TL_BIT(c)  (1u << (c))
_Static_assert(TL_CODE_OFF < 4u && TL_CODE_RED < 4u &&
               TL_CODE_GREEN < 4u && TL_CODE_AMBER < 4u,
               "TL_CODE_* must be 0..3");
_Static_assert((TL_BIT(TL_CODE_OFF) | TL_BIT(TL_CODE_RED) |
                TL_BIT(TL_CODE_GREEN) | TL_BIT(TL_CODE_AMBER)) == 0x0Fu,
               "TL_CODE_* must be four DIFFERENT codes");

static const uint8_t s_code[TL_COLOR_COUNT] = {
    [TL_OFF]   = TL_CODE_OFF,
    [TL_RED]   = TL_CODE_RED,
    [TL_AMBER] = TL_CODE_AMBER,
    [TL_GREEN] = TL_CODE_GREEN,
};

static tl_color_t s_current[2] = { TL_OFF, TL_OFF };
static uint8_t    s_pins[2]    = { TL_BOOT_CODE, TL_BOOT_CODE };   /* code now on the pins */

/*
 * Glitch-free write. When BOTH pins change, the module briefly shows an
 * intermediate code for a few CPU cycles: A-first gives (newA, oldB),
 * B-first gives (oldA, newB). If the A-first intermediate is the GREEN
 * code (and GREEN is not the target), write B first instead. The two
 * intermediates are different codes, so one order is always green-free.
 */
static void write_road(uint8_t road, uint8_t code)
{
    /* TODO(B): Road 1 = TL1_A/TL1_B, road 2 = TL2_A/TL2_B (labels from the .ioc). Signal A = bit 1
     *   of code, B = bit 0. old = s_pins[road-1]; a_first = (code & 2) | (old & 1); if
     *   a_first == TL_CODE_GREEN and code != TL_CODE_GREEN, write pin B before pin A, else A
     *   before B. Store code in s_pins[road-1]. Use HAL_GPIO_WritePin.
     */
    (void)road; (void)code;
}

void traffic_set(uint8_t road, tl_color_t color)
{
    /* TODO(B): Ignore a road other than 1/2 or an invalid color. Look up the code in s_code[],
     *   write it, remember it in s_current[road-1].
     */
    (void)write_road; (void)s_code; (void)road; (void)color;
}

tl_color_t traffic_get(uint8_t road)
{
    if (road != TL_ROAD_1 && road != TL_ROAD_2) return TL_OFF;
    return s_current[road - 1u];
}

void traffic_init(void)
{
    /* What MX_GPIO_Init left on the pins (see TL_BOOT_CODE). */
    s_pins[0] = TL_BOOT_CODE;
    s_pins[1] = TL_BOOT_CODE;
    traffic_set(TL_ROAD_1, TL_RED);
    traffic_set(TL_ROAD_2, TL_RED);
}

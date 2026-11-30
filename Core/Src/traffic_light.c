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
    GPIO_TypeDef *port_a = (road == TL_ROAD_1) ? TL1_A_GPIO_Port : TL2_A_GPIO_Port;
    uint16_t      pin_a  = (road == TL_ROAD_1) ? TL1_A_Pin       : TL2_A_Pin;
    GPIO_TypeDef *port_b = (road == TL_ROAD_1) ? TL1_B_GPIO_Port : TL2_B_GPIO_Port;
    uint16_t      pin_b  = (road == TL_ROAD_1) ? TL1_B_Pin       : TL2_B_Pin;

    GPIO_PinState lvl_a = (code & 2u) ? GPIO_PIN_SET : GPIO_PIN_RESET;
    GPIO_PinState lvl_b = (code & 1u) ? GPIO_PIN_SET : GPIO_PIN_RESET;

    uint8_t old     = s_pins[road - 1u];
    uint8_t a_first = (uint8_t)((code & 2u) | (old & 1u));

    if (a_first == TL_CODE_GREEN && code != TL_CODE_GREEN) {
        HAL_GPIO_WritePin(port_b, pin_b, lvl_b);
        HAL_GPIO_WritePin(port_a, pin_a, lvl_a);
    } else {
        HAL_GPIO_WritePin(port_a, pin_a, lvl_a);
        HAL_GPIO_WritePin(port_b, pin_b, lvl_b);
    }

    s_pins[road - 1u] = code;
}

void traffic_set(uint8_t road, tl_color_t color)
{
    if ((road != TL_ROAD_1 && road != TL_ROAD_2) || (unsigned)color >= TL_COLOR_COUNT) {
        return;
    }
    write_road(road, s_code[color]);
    s_current[road - 1u] = color;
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

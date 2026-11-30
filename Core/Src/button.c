/*
 * button.c
 *
 * Owner: B (I/O)
 * The ONLY file that reads the button pins.
 */
#include "button.h"
#include "board_config.h"

typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
    GPIO_PinState pressed_level;
} button_hw_t;

static const button_hw_t s_hw[BTN_COUNT] = {
    [BTN_MODE] = { BTN_1_GPIO_Port,    BTN_1_Pin,    BTN_PRESSED_LEVEL      },
    [BTN_SEL]  = { BTN_2_GPIO_Port,    BTN_2_Pin,    BTN_PRESSED_LEVEL      },
    [BTN_INC]  = { BTN_3_GPIO_Port,    BTN_3_Pin,    BTN_PRESSED_LEVEL      },
    [BTN_DEC]  = { BTN_4_GPIO_Port,    BTN_4_Pin,    BTN_PRESSED_LEVEL      },
    [BTN_USER] = { USER_BTN_GPIO_Port, USER_BTN_Pin, USER_BTN_PRESSED_LEVEL },
};

#define LONG_TICKS    (BTN_LONG_MS / TICK_MS)
#define REPEAT_TICKS  (BTN_REPEAT_MS / TICK_MS)

typedef struct {
    uint8_t  last_raw;      /* last raw sample (1 = down)            */
    uint8_t  same_count;    /* consecutive equal raw samples         */
    uint8_t  stable;        /* debounced level (1 = down)            */
    uint16_t hold_ticks;    /* ticks held since debounced press      */
    uint8_t  ev_press;
    uint8_t  ev_long;
    uint8_t  ev_repeat;
} button_state_t;

static button_state_t s_btn[BTN_COUNT];

static uint8_t read_raw(button_id_t id)
{
    return (HAL_GPIO_ReadPin(s_hw[id].port, s_hw[id].pin) == s_hw[id].pressed_level) ? 1u : 0u;
}

void button_init(void)
{
    for (uint8_t i = 0; i < BTN_COUNT; i++) {
        s_btn[i] = (button_state_t){0};
    }
}

void button_scan(void)
{
    for (uint8_t i = 0; i < BTN_COUNT; i++) {
        button_state_t *b = &s_btn[i];
        uint8_t raw = read_raw((button_id_t)i);

        /* (1) Debounce: require BTN_DEBOUNCE_SAMPLES consecutive equal samples */
        if (raw == b->last_raw) {
            if (b->same_count < BTN_DEBOUNCE_SAMPLES) {
                b->same_count++;
            }
        } else {
            b->last_raw   = raw;
            b->same_count = 1u;
        }

        if (b->same_count >= BTN_DEBOUNCE_SAMPLES && raw != b->stable) {
            b->stable = raw;
            if (b->stable) {
                /* (2) Accepted 0 -> 1 press edge */
                b->ev_press   = 1u;
                b->hold_ticks = 0u;
            } else {
                /* (4) Accepted 1 -> 0 release edge */
                b->hold_ticks = 0u;
                b->ev_repeat  = 0u;
            }
        } else if (b->stable) {
            /* (3) Held down: detect long press and periodic auto-repeat */
            if (b->hold_ticks < LONG_TICKS) {
                b->hold_ticks++;
                if (b->hold_ticks == LONG_TICKS) {
                    b->ev_long   = 1u;
                    b->ev_repeat = 1u;
                }
            } else {
                b->hold_ticks++;
                if (b->hold_ticks >= (uint16_t)(LONG_TICKS + REPEAT_TICKS)) {
                    b->hold_ticks = (uint16_t)LONG_TICKS;
                    b->ev_repeat  = 1u;
                }
            }
        }
    }
}

static uint8_t take(uint8_t *flag)
{
    uint8_t v = *flag;
    *flag = 0;
    return v;
}

uint8_t button_pressed(button_id_t id)
{
    return (id < BTN_COUNT) ? take(&s_btn[id].ev_press) : 0u;
}

uint8_t button_long_pressed(button_id_t id)
{
    return (id < BTN_COUNT) ? take(&s_btn[id].ev_long) : 0u;
}

uint8_t button_repeat(button_id_t id)
{
    return (id < BTN_COUNT) ? take(&s_btn[id].ev_repeat) : 0u;
}

uint8_t button_is_down(button_id_t id)
{
    return (id < BTN_COUNT) ? s_btn[id].stable : 0u;
}

void button_clear_all(void)
{
    for (uint8_t i = 0; i < BTN_COUNT; i++) {
        s_btn[i].ev_press  = 0;
        s_btn[i].ev_long   = 0;
        s_btn[i].ev_repeat = 0;
    }
}

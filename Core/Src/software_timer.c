/*
 * software_timer.c
 *
 * Owner: B (I/O)
 */
#include "software_timer.h"
#include "board_config.h"

static uint32_t s_counter[TMR_COUNT];   /* ticks left */
static uint8_t  s_flag[TMR_COUNT];

void swtimer_init(void)
{
    for (uint8_t i = 0; i < TMR_COUNT; i++) {
        s_counter[i] = 0;
        s_flag[i]    = 0;
    }
}

void swtimer_set(swtimer_id_t id, uint32_t ms)
{
    if ((unsigned)id >= TMR_COUNT) return;
    uint32_t ticks = (ms == 0u) ? 0u : (1u + (ms - 1u) / TICK_MS);
    if (ticks == 0u) {
        s_counter[id] = 0u;
        s_flag[id]    = 1u;
    } else {
        s_counter[id] = ticks;
        s_flag[id]    = 0u;
    }
}

void swtimer_clear(swtimer_id_t id)
{
    if ((unsigned)id >= TMR_COUNT) return;
    s_counter[id] = 0;
    s_flag[id]    = 0;
}

uint8_t swtimer_expired(swtimer_id_t id)
{
    if ((unsigned)id >= TMR_COUNT) return 0u;
    return s_flag[id];
}

uint32_t swtimer_remaining_ms(swtimer_id_t id)
{
    if ((unsigned)id >= TMR_COUNT) return 0u;
    return s_counter[id] * TICK_MS;
}

void swtimer_run(void)
{
    for (uint8_t i = 0; i < TMR_COUNT; i++) {
        if (s_counter[i] > 0u) {
            s_counter[i]--;
            if (s_counter[i] == 0u) {
                s_flag[i] = 1u;
            }
        }
    }
}

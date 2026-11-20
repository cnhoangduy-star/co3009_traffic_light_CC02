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
    /* TODO(B): Ignore invalid id. Convert ms to ticks rounding UP: (ms + TICK_MS - 1) / TICK_MS. If
     *   ticks == 0 the flag is set immediately (counter 0); otherwise counter = ticks, flag
     *   = 0.
     */
    (void)id; (void)ms;
}

void swtimer_clear(swtimer_id_t id)
{
    if (id >= TMR_COUNT) return;
    s_counter[id] = 0;
    s_flag[id]    = 0;
}

uint8_t swtimer_expired(swtimer_id_t id)
{
    /* TODO(B): Return the flag (0 for an invalid id). Do NOT clear it here: the flag is level-
     *   style.
     */
    (void)id; return 0;
}

uint32_t swtimer_remaining_ms(swtimer_id_t id)
{
    /* TODO(B): counter * TICK_MS (0 for an invalid id).
     */
    (void)id; return 0;
}

void swtimer_run(void)
{
    /* TODO(B): For every timer whose counter > 0: decrement; when it reaches 0 set its flag.
     */
}

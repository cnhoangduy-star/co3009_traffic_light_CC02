/*
 * test_swtimer.c - owner B
 */
#include "test.h"
#include "software_timer.h"
#include "board_config.h"

static void run(uint32_t ticks) { for (uint32_t i = 0; i < ticks; i++) swtimer_run(); }

TEST(expires_after_exact_ticks)
{
    swtimer_init();
    swtimer_set(TMR_PHASE, 1000);               /* 100 ticks */
    run(99);
    CHECK_EQ(swtimer_expired(TMR_PHASE), 0);
    CHECK_EQ(swtimer_remaining_ms(TMR_PHASE), 10);
    run(1);
    CHECK_EQ(swtimer_expired(TMR_PHASE), 1);
    CHECK_EQ(swtimer_remaining_ms(TMR_PHASE), 0);
}

TEST(flag_is_level_not_consumed)
{
    swtimer_init();
    swtimer_set(TMR_MSG, 20);
    run(5);
    CHECK_EQ(swtimer_expired(TMR_MSG), 1);
    CHECK_EQ(swtimer_expired(TMR_MSG), 1);      /* still 1 */
    swtimer_set(TMR_MSG, 20);                   /* re-arm clears it */
    CHECK_EQ(swtimer_expired(TMR_MSG), 0);
}

TEST(rounds_up_and_zero_is_immediate)
{
    swtimer_init();
    swtimer_set(TMR_BLINK, 15);                 /* 1.5 ticks -> 2 */
    run(1);
    CHECK_EQ(swtimer_expired(TMR_BLINK), 0);
    run(1);
    CHECK_EQ(swtimer_expired(TMR_BLINK), 1);
    swtimer_set(TMR_IDLE, 0);
    CHECK_EQ(swtimer_expired(TMR_IDLE), 1);
}

TEST(timers_are_independent_and_clear_works)
{
    swtimer_init();
    swtimer_set(TMR_PHASE, 100);
    swtimer_set(TMR_IDLE, 50);
    run(5);
    CHECK_EQ(swtimer_expired(TMR_IDLE), 1);
    CHECK_EQ(swtimer_expired(TMR_PHASE), 0);
    swtimer_clear(TMR_PHASE);
    run(20);
    CHECK_EQ(swtimer_expired(TMR_PHASE), 0);    /* cleared timers never fire */
    CHECK_EQ(swtimer_remaining_ms(TMR_PHASE), 0);
}

TEST(invalid_id_is_harmless)
{
    swtimer_init();
    swtimer_set((swtimer_id_t)TMR_COUNT, 100);
    swtimer_clear((swtimer_id_t)200);
    CHECK_EQ(swtimer_expired((swtimer_id_t)TMR_COUNT), 0);
    CHECK_EQ(swtimer_remaining_ms((swtimer_id_t)99), 0);
}

int main(void)
{
    printf("test_swtimer (owner B)\n");
    RUN(expires_after_exact_ticks);
    RUN(flag_is_level_not_consumed);
    RUN(rounds_up_and_zero_is_immediate);
    RUN(timers_are_independent_and_clear_works);
    RUN(invalid_id_is_harmless);
    TEST_MAIN_END();
}

/*
 * test_scheduler.c - owner A
 * Exact-timing tests + randomized comparison against a reference model.
 */
#include <stdlib.h>
#include "test.h"
#include "scheduler.h"

/* ---------- harness: a fake "time" advanced by every SCH_Update ---------- */
static uint32_t now;
static void tick_isr(void) { now++; SCH_Update(); }

static void dispatch_all(void)
{
    for (int guard = 0; guard < 1000; guard++) {
        const sTask *h = SCH_Peek(0);
        if (!h || !h->RunMe) return;
        SCH_Dispatch_Tasks();
    }
}

static void run_ticks(uint32_t n)
{
    dispatch_all();
    for (uint32_t i = 0; i < n; i++) { tick_isr(); dispatch_all(); }
}

/* ---------- execution log ---------- */
#define LOG_MAX 20000
static struct { uint32_t t; int who; } logv[LOG_MAX];
static int nlog;
static void rec(int who) { if (nlog < LOG_MAX) { logv[nlog].t = now; logv[nlog].who = who; nlog++; } }
static void reset(void) { SCH_Init(); now = 0; nlog = 0; }

/* NULL-safe accessors: an unimplemented scheduler must FAIL, not crash */
static long delay_at(uint8_t i) { const sTask *t = SCH_Peek(i); return t ? (long)t->Delay : -1; }

static int count_of(int who) { int c = 0; for (int i = 0; i < nlog; i++) c += logv[i].who == who; return c; }

static void tA(void) { rec('A'); }
static void tB(void) { rec('B'); }
static void tC(void) { rec('C'); }
static void tD(void) { rec('D'); }
static void tE(void) { rec('E'); }

/* ------------------------------------------------------------------------ */
TEST(periods_are_exact)
{
    reset();
    SCH_Add_Task(tA, 0, 50);
    SCH_Add_Task(tB, 0, 100);
    run_ticks(1000);
    CHECK_EQ(count_of('A'), 21);           /* t = 0,50,...,1000 */
    CHECK_EQ(count_of('B'), 11);
    for (int i = 0; i < nlog; i++) {
        if (logv[i].who == 'A') CHECK_EQ(logv[i].t % 50, 0);
        if (logv[i].who == 'B') CHECK_EQ(logv[i].t % 100, 0);
    }
}

TEST(one_shot_runs_once_and_is_removed)
{
    reset();
    SCH_Add_Task(tA, 0, 50);
    SCH_Add_Task(tC, 300, 0);
    CHECK_EQ(SCH_Get_Count(), 2);
    run_ticks(1000);
    CHECK_EQ(count_of('C'), 1);
    for (int i = 0; i < nlog; i++) if (logv[i].who == 'C') CHECK_EQ(logv[i].t, 300);
    CHECK_EQ(SCH_Get_Count(), 1);
}

TEST(insert_head_middle_tail)
{
    reset();
    SCH_Add_Task(tA, 30, 0);   /* first            */
    SCH_Add_Task(tB, 10, 0);   /* new head         */
    SCH_Add_Task(tC, 20, 0);   /* middle           */
    SCH_Add_Task(tD, 5, 0);    /* new head again   */
    SCH_Add_Task(tE, 40, 0);   /* tail             */
    /* relative delays must be 5,5,10,10,10 */
    uint32_t expect_rel[5] = { 5, 5, 10, 10, 10 };
    for (uint8_t i = 0; i < 5; i++) CHECK_EQ(delay_at(i), expect_rel[i]);
    run_ticks(100);
    const char order[] = "DBCAE";
    const uint32_t when[] = { 5, 10, 20, 30, 40 };
    CHECK_EQ(nlog, 5);
    for (int i = 0; i < 5 && i < nlog; i++) {
        CHECK_EQ(logv[i].who, order[i]);
        CHECK_EQ(logv[i].t, when[i]);
    }
    CHECK_EQ(SCH_Get_Count(), 0);
}

TEST(equal_due_times_are_fifo)
{
    reset();
    SCH_Add_Task(tA, 10, 10);
    SCH_Add_Task(tB, 10, 10);
    SCH_Add_Task(tC, 10, 10);
    run_ticks(30);
    const char order[] = "ABCABCABC";
    CHECK_EQ(nlog, 9);
    for (int i = 0; i < 9 && i < nlog; i++) CHECK_EQ(logv[i].who, order[i]);
}

TEST(delete_keeps_other_timings)
{
    reset();
    uint32_t a = SCH_Add_Task(tA, 0, 50);
    uint32_t b = SCH_Add_Task(tB, 0, 70);
    uint32_t c = SCH_Add_Task(tC, 0, 100);
    (void)a;
    run_ticks(120);
    CHECK_EQ(SCH_Delete_Task(b), 1);
    CHECK_EQ(SCH_Delete_Task(b), 0);          /* already gone */
    CHECK_EQ(SCH_Delete_Task(9999), 0);       /* unknown id   */
    CHECK_EQ(SCH_Delete_Task(SCH_NO_TASK_ID), 0);
    int nb = count_of('B');
    run_ticks(880);
    CHECK_EQ(count_of('B'), nb);              /* B never ran again */
    for (int i = 0; i < nlog; i++) {
        if (logv[i].who == 'A') CHECK_EQ(logv[i].t % 50, 0);
        if (logv[i].who == 'C') CHECK_EQ(logv[i].t % 100, 0);
    }
    CHECK_EQ(count_of('A'), 21);
    CHECK_EQ(count_of('C'), 11);
    CHECK(SCH_Delete_Task(c) == 1);
    CHECK_EQ(SCH_Get_Count(), 1);
}

TEST(delete_head_and_tail)
{
    reset();
    uint32_t a = SCH_Add_Task(tA, 10, 0);
    SCH_Add_Task(tB, 20, 0);
    uint32_t c = SCH_Add_Task(tC, 30, 0);
    CHECK_EQ(SCH_Delete_Task(a), 1);          /* head: its delay goes to B */
    CHECK_EQ(SCH_Delete_Task(c), 1);          /* tail */
    run_ticks(50);
    CHECK_EQ(nlog, 1);
    CHECK_EQ(logv[0].who, 'B');
    CHECK_EQ(logv[0].t, 20);
}

static uint32_t self_id;
static int self_runs;
static void t_self_delete(void) { rec('S'); if (++self_runs == 3) CHECK_EQ(SCH_Delete_Task(self_id), 1); }

TEST(periodic_task_can_delete_itself)
{
    reset();
    self_runs = 0;
    self_id = SCH_Add_Task(t_self_delete, 0, 10);
    SCH_Add_Task(tA, 0, 25);
    run_ticks(200);
    CHECK_EQ(count_of('S'), 3);
    CHECK_EQ(SCH_Get_Count(), 1);
}

TEST(full_list_is_rejected)
{
    reset();
    for (unsigned i = 0; i < SCH_MAX_TASKS; i++) CHECK(SCH_Add_Task(tA, i, 0) != SCH_NO_TASK_ID);
    CHECK_EQ(SCH_Add_Task(tB, 1, 0), SCH_NO_TASK_ID);
    CHECK_EQ(SCH_Add_Task(0, 1, 0), SCH_NO_TASK_ID);
}

TEST(update_touches_only_the_head)
{
    reset();
    for (unsigned i = 0; i < 10; i++) SCH_Add_Task(tA, 10 + 5 * i, 0);
    long before[10];
    for (uint8_t i = 0; i < 10; i++) before[i] = delay_at(i);
    CHECK_EQ(SCH_Get_Count(), 10);
    SCH_Update();
    CHECK_EQ(delay_at(0), before[0] - 1);
    for (uint8_t i = 1; i < 10; i++) CHECK_EQ(delay_at(i), before[i]);
}

/* A task that takes 3 ticks to run must not make the others drift. */
static void t_slow(void) { rec('L'); tick_isr(); tick_isr(); tick_isr(); }

TEST(long_task_does_not_cause_drift)
{
    reset();
    SCH_Add_Task(tA, 0, 10);
    SCH_Add_Task(t_slow, 0, 7);
    dispatch_all();
    while (now < 2000) { tick_isr(); dispatch_all(); }
    /* A is due at 0,10,...,2000 -> ~201 runs (no drift), each a few ticks late at most */
    CHECK(count_of('A') >= 199 && count_of('A') <= 202);
    for (int i = 0; i < nlog; i++) {
        if (logv[i].who != 'A') continue;
        uint32_t late = logv[i].t % 10;
        CHECK(late <= 6);
    }
}

static uint32_t oneshot_added_at;
static void t_oneshot(void) { rec('O'); }
static void t_adder(void)
{
    rec('P');
    tick_isr(); tick_isr(); tick_isr();      /* body runs 3 ticks */
    oneshot_added_at = now;
    SCH_Add_Task(t_oneshot, 8, 0);
}

TEST(add_during_lag_is_relative_to_now)
{
    reset();
    SCH_Add_Task(tA, 0, 1);                  /* keeps the head busy */
    SCH_Add_Task(t_adder, 5, 0);
    run_ticks(40);
    int found = 0;
    for (int i = 0; i < nlog; i++)
        if (logv[i].who == 'O') { found = 1; CHECK_EQ(logv[i].t, oneshot_added_at + 8); }
    CHECK(found);
}

/* ---------- randomized comparison against a reference model ---------- */
#define NSLOT 12
static void slot0(void){rec(0);}  static void slot1(void){rec(1);}  static void slot2(void){rec(2);}
static void slot3(void){rec(3);}  static void slot4(void){rec(4);}  static void slot5(void){rec(5);}
static void slot6(void){rec(6);}  static void slot7(void){rec(7);}  static void slot8(void){rec(8);}
static void slot9(void){rec(9);}  static void slot10(void){rec(10);} static void slot11(void){rec(11);}
static void (*const slot_fn[NSLOT])(void) = { slot0,slot1,slot2,slot3,slot4,slot5,slot6,slot7,slot8,slot9,slot10,slot11 };

typedef struct { int live; uint32_t id, due, period, seq; } ref_t;
static ref_t ref[NSLOT];
static uint32_t ref_seq;

TEST(random_against_reference_model)
{
    srand(12345);
    for (int round = 0; round < 40; round++) {
        reset();
        memset(ref, 0, sizeof(ref));
        ref_seq = 0;
        int mismatches = 0;
        for (uint32_t step = 0; step < 3000; step++) {
            /* 1. tick */
            tick_isr();
            /* 2. random operations */
            int r = rand() % 100;
            int k = rand() % NSLOT;
            if (r < 8 && !ref[k].live) {
                uint32_t d = (uint32_t)(rand() % 60), p = (uint32_t)((rand() % 3) ? rand() % 60 : 0);
                uint32_t id = SCH_Add_Task(slot_fn[k], d, p);
                if (id != SCH_NO_TASK_ID) ref[k] = (ref_t){ 1, id, now + d, p, ref_seq++ };
            } else if (r < 12 && ref[k].live) {
                CHECK_EQ(SCH_Delete_Task(ref[k].id), 1);
                ref[k].live = 0;
            }
            /* 3. dispatch and compare with the model, one task at a time */
            for (;;) {
                int best = -1;
                for (int i = 0; i < NSLOT; i++)
                    if (ref[i].live && ref[i].due <= now &&
                        (best < 0 || ref[i].due < ref[best].due ||
                         (ref[i].due == ref[best].due && ref[i].seq < ref[best].seq))) best = i;
                int before = nlog;
                const sTask *h = SCH_Peek(0);
                if (h && h->RunMe) SCH_Dispatch_Tasks();
                int ran = (nlog > before) ? logv[nlog - 1].who : -1;
                if (ran != best) { mismatches++; break; }
                if (best < 0) break;
                if (ref[best].period) { ref[best].due += ref[best].period; ref[best].seq = ref_seq++; }
                else ref[best].live = 0;
            }
            if (mismatches) break;
        }
        CHECK_EQ(mismatches, 0);
    }
}

int main(void)
{
    printf("test_scheduler (owner A)\n");
    RUN(periods_are_exact);
    RUN(one_shot_runs_once_and_is_removed);
    RUN(insert_head_middle_tail);
    RUN(equal_due_times_are_fifo);
    RUN(delete_keeps_other_timings);
    RUN(delete_head_and_tail);
    RUN(periodic_task_can_delete_itself);
    RUN(full_list_is_rejected);
    RUN(update_touches_only_the_head);
    RUN(long_task_does_not_cause_drift);
    RUN(add_during_lag_is_relative_to_now);
    RUN(random_against_reference_model);
    TEST_MAIN_END();
}

/* Isolated tuning tests: actual tuning code, simulated button/timer/light APIs. */
#include "test.h"
#include "fsm_tuning.h"
#include "button.h"
#include "software_timer.h"
#include "lights.h"

app_mode_t g_mode;
uint8_t g_time_red, g_time_green, g_time_amber;
static uint8_t pressed[BTN_COUNT], repeated[BTN_COUNT];
static uint8_t take(uint8_t *p) { uint8_t v=*p; *p=0; return v; }
uint8_t button_pressed(button_id_t b) { return take(&pressed[b]); }
uint8_t button_repeat(button_id_t b) { return take(&repeated[b]); }
void swtimer_set(swtimer_id_t id,uint32_t ms) { (void)id;(void)ms; }
void swtimer_clear(swtimer_id_t id) { (void)id; }
uint8_t swtimer_expired(swtimer_id_t id) { (void)id;return 0; }
uint8_t lights_apply(tl_color_t a,tl_color_t b) { (void)a;(void)b;return 1; }
void log_printf(const char *fmt,...) { (void)fmt; }
uint8_t global_times_valid(uint8_t r,uint8_t g,uint8_t a)
{ return r>=1 && r<=99 && g>=1 && g<=99 && a>=1 && a<=99 && (unsigned)r==(unsigned)g+a; }

static void start(unsigned g,unsigned a,tune_field_t f)
{
    memset(pressed,0,sizeof pressed);memset(repeated,0,sizeof repeated);
    g_time_red=(uint8_t)(g+a);g_time_green=(uint8_t)g;g_time_amber=(uint8_t)a;
    fsm_tuning_start();
    for(unsigned i=0;i<(unsigned)f;i++){pressed[BTN_SEL]=1;fsm_tuning_run();}
}
static void change(int delta)
{ pressed[delta>0?BTN_INC:BTN_DEC]=1;fsm_tuning_run(); }
static void valid(void)
{
    unsigned r=fsm_tuning_value(FIELD_RED),g=fsm_tuning_value(FIELD_GREEN),a=fsm_tuning_value(FIELD_AMBER);
    CHECK_EQ(r,g+a);CHECK(r>=2 && r<=99);CHECK(g>=1 && g<=98);CHECK(a>=1 && a<=98);
    CHECK_EQ(fsm_tuning_pending_valid(),1);
}
TEST(exhaustive_edits_preserve_equation_and_bounds)
{
    for(unsigned g=1;g<99;g++)for(unsigned a=1;g+a<=99;a++)
        for(unsigned f=0;f<FIELD_COUNT;f++)for(int d=-1;d<=1;d+=2){
            start(g,a,(tune_field_t)f);change(d);valid();
            CHECK_EQ(g_time_red,g+a); /* Draft edits never commit implicitly. */
        }
}
TEST(red_adjusts_green_then_amber_at_the_lower_bound)
{
    start(3,2,FIELD_RED);change(1);
    CHECK_EQ(fsm_tuning_value(FIELD_RED),6);CHECK_EQ(fsm_tuning_value(FIELD_GREEN),4);
    CHECK_EQ(fsm_tuning_value(FIELD_AMBER),2);
    start(1,4,FIELD_RED);change(-1);
    CHECK_EQ(fsm_tuning_value(FIELD_RED),4);CHECK_EQ(fsm_tuning_value(FIELD_GREEN),1);
    CHECK_EQ(fsm_tuning_value(FIELD_AMBER),3);
    start(1,1,FIELD_RED);change(-1);valid();CHECK_EQ(fsm_tuning_value(FIELD_RED),2);
}
TEST(component_edits_update_red_and_commit_together)
{
    start(3,2,FIELD_GREEN);change(1);
    CHECK_EQ(fsm_tuning_value(FIELD_RED),6);CHECK_EQ(fsm_tuning_value(FIELD_AMBER),2);
    CHECK_EQ(fsm_tuning_commit(),1);CHECK_EQ(g_time_red,6);CHECK_EQ(g_time_green,4);CHECK_EQ(g_time_amber,2);
    start(3,2,FIELD_AMBER);change(1);
    CHECK_EQ(fsm_tuning_value(FIELD_RED),6);CHECK_EQ(fsm_tuning_value(FIELD_GREEN),3);
    start(97,2,FIELD_GREEN);change(1);valid();CHECK_EQ(fsm_tuning_value(FIELD_GREEN),97);
    start(2,97,FIELD_AMBER);change(1);valid();CHECK_EQ(fsm_tuning_value(FIELD_AMBER),97);
}
TEST(repeat_and_simultaneous_buttons)
{
    start(3,2,FIELD_RED);repeated[BTN_INC]=1;fsm_tuning_run();valid();
    CHECK_EQ(fsm_tuning_value(FIELD_RED),6);
    pressed[BTN_INC]=pressed[BTN_DEC]=1;fsm_tuning_run();valid();
    CHECK_EQ(fsm_tuning_value(FIELD_RED),6);
}
int main(void)
{
    RUN(exhaustive_edits_preserve_equation_and_bounds);
    RUN(red_adjusts_green_then_amber_at_the_lower_bound);
    RUN(component_edits_update_red_and_commit_together);
    RUN(repeat_and_simultaneous_buttons);
    TEST_MAIN_END();
}

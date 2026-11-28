/*
 * app.c - system task list (report table 3.2.3)
 *
 * Owner: A (core)
 *
 *  Task                    Delay      Period     Notes
 *  swtimer_run             0          10 ms      software timers
 *  button_scan             0          10 ms      debounce + events
 *  fsm_mode_run            0          10 ms      top-level mode FSM
 *  fsm_<mode>_run          0          10 ms      ONE at a time, swapped by fsm_mode
 *  display_update          50 ms      200 ms     LCD (diff-only writes)
 *  app_env_trigger_task    100 ms     2000 ms    DHT20 start measurement
 *  app_env_read_task       80 ms      0 (ONE-SHOT) DHT20 read result (+ UART log)
 *  app_heartbeat_task      0          500 ms     LED_1 blink = scheduler alive
 *
 * FIFO order among tasks due on the same tick = insertion order below, so
 * buttons are scanned before the FSMs read them.
 */
#include "app.h"
#include "global.h"
#include "scheduler.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"
#include "lights.h"
#include "led.h"
#include "lcd.h"
#include "dht20.h"
#include "display.h"
#include "fsm_mode.h"
#include "debug_log.h"

void app_heartbeat_task(void)
{
    led_toggle(LED_1);
}

void app_env_read_task(void)
{
    if (!dht20_read()) return;
#if APP_DEBUG_LOG
    /* Also stream T/H to the PC (ST-LINK COM, 115200): debug without the LCD. */
    int16_t  t  = dht20_temp_x10();
    uint16_t h  = dht20_humi_x10();
    unsigned ta = (unsigned)(t < 0 ? -t : t);
    LOG("ENV T=%s%u.%uC H=%u.%u%%\r\n", t < 0 ? "-" : "", ta / 10u, ta % 10u,
        (unsigned)(h / 10u), (unsigned)(h % 10u));
#endif
}

void app_env_trigger_task(void)
{
    if (dht20_trigger()) {
        (void)SCH_Add_Task(app_env_read_task, SCH_MS(DHT20_MEASURE_MS), 0u);
    }
}

void app_init(void)
{
    global_init();
    swtimer_init();
    button_init();
    traffic_init();
    lights_init();
    uint8_t lcd_addr = lcd_init();
    uint8_t dht_ok   = dht20_init();

    SCH_Init();
    (void)SCH_Add_Task(swtimer_run,          0u,          SCH_MS(TICK_MS));
    (void)SCH_Add_Task(button_scan,          0u,          SCH_MS(TICK_MS));
    (void)SCH_Add_Task(fsm_mode_run,         0u,          SCH_MS(FSM_PERIOD_MS));
    (void)SCH_Add_Task(display_update,       SCH_MS(50u), SCH_MS(DISPLAY_PERIOD_MS));
    (void)SCH_Add_Task(app_env_trigger_task, SCH_MS(100u), SCH_MS(ENV_PERIOD_MS));
    (void)SCH_Add_Task(app_heartbeat_task,   0u,          SCH_MS(HEARTBEAT_MS));

    fsm_mode_init();
    LOG("BOOT: LCD @0x%02X, DHT20 %s\r\n", (unsigned)lcd_addr, dht_ok ? "OK" : "ERR");
}

void app_loop(void)
{
    SCH_Dispatch_Tasks();
}

void app_tick(void)
{
    SCH_Update();
}

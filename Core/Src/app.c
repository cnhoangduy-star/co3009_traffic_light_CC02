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
    /* TODO(A): dht20_trigger(); if it succeeded, schedule app_env_read_task as a ONE-SHOT task
     *   (period 0) after SCH_MS(DHT20_MEASURE_MS). This is the project's one-shot showcase:
     *   it removes itself after running.
     */
}

void app_init(void)
{
    /* TODO(A): Init order: global_init, swtimer_init, button_init, traffic_init, lights_init
     *   (lights RED/RED before anything else), lcd_init, dht20_init (both blocking, BEFORE
     *   the scheduler runs), SCH_Init. Then add the tasks in the table above, in that order,
     *   then fsm_mode_init() (adds the first sub-FSM task). LOG the LCD address and the
     *   DHT20 status.
     */
}

void app_loop(void)
{
    SCH_Dispatch_Tasks();
}

void app_tick(void)
{
    SCH_Update();
}

/*
 * app.h - glue between main.c (CubeMX) and the application
 *
 * Owner: A (core)
 *
 * main.c (USER CODE sections only):
 *   USER CODE BEGIN Includes : #include "app.h"
 *   USER CODE BEGIN 2        : app_init(); HAL_TIM_Base_Start_IT(&htim2);
 *   USER CODE BEGIN 3        : app_loop();            (inside while(1))
 *   USER CODE BEGIN 4        : void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
 *                              { if (htim->Instance == TIM2) app_tick(); }
 */
#ifndef APP_H
#define APP_H

#include <stdint.h>

#define HEARTBEAT_MS     500u
#define ENV_PERIOD_MS    2000u

void app_init(void);   /* modules + scheduler task list          */
void app_loop(void);   /* = SCH_Dispatch_Tasks()                 */
void app_tick(void);   /* = SCH_Update(), from the TIM2 interrupt */

/* Exposed for the report / tests */
void app_env_trigger_task(void);   /* periodic 2 s                    */
void app_env_read_task(void);      /* ONE-SHOT, added +80 ms by above */
void app_heartbeat_task(void);     /* periodic 500 ms, LED_1          */

#endif /* APP_H */

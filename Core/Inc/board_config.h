/*
 * board_config.h
 *
 * Every value in this file can ONLY be confirmed on the real XNUCLEO-F103RB
 * board (guide Step 3). Debugging on hardware should mean editing this file,
 * not editing logic.
 *
 * Owner: B (I/O). Fill in after the hardware tests in Step 3.
 */
#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

#include "main.h"

/* ---------------- Scheduler tick ---------------------------------------
 * TIM2 interrupt period. T = (PSC+1)(ARR+1)/f_TIM.
 * NUCLEO-F103RB Board Selector default: SYSCLK 64 MHz, APB1 = 32 MHz,
 * TIM2 clock = 64 MHz  ->  PSC = 6399, ARR = 99  ->  10 ms.
 * CHECK the Clock Configuration tab of your own .ioc and recompute.      */
#define TICK_MS                 10u

/* ---------------- Traffic light module (guide 3.2) ---------------------
 * Each module has 2 signals (A = D3/D5, B = D4/D6) -> 4 states.
 * Code is (A << 1) | B.  PLACEHOLDER VALUES - measure on the board and
 * fix them. The four codes must be all different (checked at compile time
 * in traffic_light.c).                                                   */
#ifndef TL_CODE_OFF        /* (#ifndef: the PC tests try all 24 orders) */
#define TL_CODE_OFF             0u   /* (A,B) = (0,0)  <- TODO: measure */
#define TL_CODE_RED             1u   /* (A,B) = (0,1)  <- TODO: measure */
#define TL_CODE_GREEN           2u   /* (A,B) = (1,0)  <- TODO: measure */
#define TL_CODE_AMBER           3u   /* (A,B) = (1,1)  <- TODO: measure */
#endif
/* Code the TL pins hold right after MX_GPIO_Init = the "GPIO output level"
 * chosen in the .ioc (Low/Low -> 0). BEST PRACTICE once the table is known:
 * set the .ioc output levels of TL1_A/B and TL2_A/B to the RED code and put
 * that code here, so both roads are RED from the very first microsecond.  */
#ifndef TL_BOOT_CODE
#define TL_BOOT_CODE            0u
#endif

/* ---------------- Buttons (guide 3.3) ---------------------------------
 * Logic level read on the pin while the button is HELD DOWN.
 * The button modules are a bare switch to GND with NO resistor (confirmed
 * by the lecturer on the course group): the .ioc MUST enable the internal
 * Pull-up on D7..D10, and a press reads 0.                               */
#define BTN_PRESSED_LEVEL       GPIO_PIN_RESET   /* D7..D10: pull-up, active low */
#define USER_BTN_PRESSED_LEVEL  GPIO_PIN_RESET   /* PC13 B1 on Nucleo: active low */

/* ---------------- I2C devices (guide 3.4) -----------------------------
 * 7-bit addresses. HAL wants (addr << 1).                               */
extern I2C_HandleTypeDef hi2c1;
#define BOARD_I2C               (&hi2c1)
#define DHT20_I2C_ADDR          0x38u
/* 0 = auto-detect the LCD at boot (scans PCF8574 / PCF8574A ranges).
 * After the I2C scan at school, you may hard-code it, e.g. 0x27.        */
#define LCD_I2C_ADDR            0x00u

/* PCF8574 -> HD44780 wiring of the LCD backpack (standard backpack).    */
#define LCD_PIN_RS              0x01u
#define LCD_PIN_RW              0x02u
#define LCD_PIN_EN              0x04u
#define LCD_PIN_BL              0x08u

/* ---------------- Debug log over ST-LINK virtual COM (USART2) ---------- */
#define APP_DEBUG_LOG           1

#endif /* BOARD_CONFIG_H */

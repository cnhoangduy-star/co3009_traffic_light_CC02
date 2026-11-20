/*
 * button.h - debounced buttons with press / long-press / auto-repeat events
 *
 * Owner: B (I/O)
 *
 * button_scan() is a scheduler task, period 1 tick (10 ms).
 * Debounce: a new level is accepted only after BTN_DEBOUNCE_SAMPLES equal
 * consecutive raw readings (3 x 10 ms = 30 ms).
 *
 * Events are FLAGS consumed by the getter (read once -> cleared):
 *   button_pressed()      : once, on the debounced press edge
 *   button_long_pressed() : once, when held for BTN_LONG_MS
 *   button_repeat()       : at BTN_LONG_MS, then every BTN_REPEAT_MS while held
 */
#ifndef BUTTON_H
#define BUTTON_H

#include <stdint.h>

typedef enum {
    BTN_MODE = 0,    /* D7  - BTN_1 : change mode / confirm               */
    BTN_SEL,         /* D8  - BTN_2 : manual: next phase, tuning: field, hold 1 s = cancel */
    BTN_INC,         /* D9  - BTN_3 : tuning: +1 s                        */
    BTN_DEC,         /* D10 - BTN_4 : tuning: -1 s                        */
    BTN_USER,        /* PC13 USER   : tuning: cancel (same as holding SEL) */
    BTN_COUNT
} button_id_t;

#define BTN_DEBOUNCE_SAMPLES  3u
#define BTN_LONG_MS           1000u
#define BTN_REPEAT_MS         200u

void    button_init(void);
void    button_scan(void);                    /* scheduler task, 10 ms */
uint8_t button_pressed(button_id_t id);       /* consumes the event    */
uint8_t button_long_pressed(button_id_t id);  /* consumes the event    */
uint8_t button_repeat(button_id_t id);        /* consumes the event    */
uint8_t button_is_down(button_id_t id);       /* debounced level       */
void    button_clear_all(void);               /* drop pending events   */

#endif /* BUTTON_H */

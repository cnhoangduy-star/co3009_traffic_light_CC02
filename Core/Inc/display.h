/*
 * display.h - what the LCD shows in each mode (application layer, no HAL)
 *
 * Owner: C (display / I2C)
 *
 *            0123456789012345
 *  AUTO   L1 "AUTO 1:R05 2:G03"   color + seconds left per road
 *         L2 "T:28.5C H:65.2% "   or "T:--.-C H:--.-% " if sensor invalid
 *  MANUAL L1 "MAN  1:R-- 2:G--"   "--" = held; digits = amber countdown
 *         L2 (same as AUTO)
 *  TUNING L1 "TUNE GREEN = 03s"   field being edited + its value
 *         L2 "R05 G03 A02 OK  "   working copy, OK / !! (R must = G + A)
 *         L2 "ERR: R != G+A   "   for 2 s after a rejected commit
 */
#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdint.h>

#define DISPLAY_PERIOD_MS   200u

/* Pure: build both lines (each buffer >= 17 bytes). Unit-tested on PC. */
void display_render(char line1[17], char line2[17]);
/* Scheduler task: render + lcd_print_line (diff-only). */
void display_update(void);

#endif /* DISPLAY_H */

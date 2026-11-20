/*
 * debug_log.c
 *
 * Owner: B (I/O)
 */
#include <stdarg.h>
#include <stdio.h>
#include "debug_log.h"

#if APP_DEBUG_LOG
extern UART_HandleTypeDef huart2;

void log_printf(const char *fmt, ...)
{
    /* TODO(B): vsnprintf into a 96-byte local buffer, then HAL_UART_Transmit(&huart2, buf, len,
     *   10). Clamp len to the buffer size. Keep it short: it is blocking (~8 ms for 96 chars
     *   at 115200).
     */
    (void)fmt;
}
#endif

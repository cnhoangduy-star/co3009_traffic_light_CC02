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
    char buf[96];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    if (n <= 0) return;
    uint16_t len = ((size_t)n >= sizeof(buf)) ? (uint16_t)(sizeof(buf) - 1u) : (uint16_t)n;
    (void)HAL_UART_Transmit(&huart2, (uint8_t *)buf, len, 10u);
}
#endif

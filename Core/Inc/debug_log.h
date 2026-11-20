/*
 * debug_log.h - printf-style log over USART2 (ST-LINK virtual COM port)
 *
 * Owner: B (I/O)
 *
 * On the board: open a serial terminal on the ST-LINK COM port,
 * 115200 8N1, to see mode changes / safety events while debugging.
 * Disable with APP_DEBUG_LOG 0 in board_config.h (LOG() compiles away).
 */
#ifndef DEBUG_LOG_H
#define DEBUG_LOG_H

#include "board_config.h"

#if APP_DEBUG_LOG
void log_printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
#define LOG(...)   log_printf(__VA_ARGS__)
#else
#define LOG(...)   ((void)0)
#endif

#endif /* DEBUG_LOG_H */

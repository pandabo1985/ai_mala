/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB Logging Driver Header
 *
 * Provides a simple logging wrapper around Zephyr's logging system.
 */

#pragma once

/**
 * @brief Initialize logging subsystem
 *
 * Prints "[BOOT] 23AB firmware start" on initialization.
 */
void drv_log_init(void);

/**
 * @brief Log informational message
 *
 * @param fmt Format string (printf-style)
 * @param ... Variable arguments
 */
void log_info(const char *fmt, ...);

/**
 * @brief Log warning message
 *
 * @param fmt Format string (printf-style)
 * @param ... Variable arguments
 */
void log_warn(const char *fmt, ...);

/**
 * @brief Log error message
 *
 * @param fmt Format string (printf-style)
 * @param ... Variable arguments
 */
void log_error(const char *fmt, ...);

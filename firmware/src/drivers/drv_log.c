/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB Logging Driver Implementation
 *
 * Wraps Zephyr's logging system with a simplified interface.
 */

#include "drv_log.h"
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <stdarg.h>
#include <stdio.h>

LOG_MODULE_REGISTER(drv_log, LOG_LEVEL_INF);

static bool initialized = false;

void drv_log_init(void)
{
    /* Return if already initialized (idempotent) */
    if (initialized) {
        return;
    }

    /* Zephyr logging is initialized by the kernel */
    /* Print startup banner */
    LOG_INF("[BOOT] 23AB firmware start");
    initialized = true;
}

void log_info(const char *fmt, ...)
{
    char buffer[128];
    va_list args;

    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);

    LOG_INF("%s", buffer);
}

void log_warn(const char *fmt, ...)
{
    char buffer[128];
    va_list args;

    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);

    LOG_WRN("%s", buffer);
}

void log_error(const char *fmt, ...)
{
    char buffer[128];
    va_list args;

    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);

    LOG_ERR("%s", buffer);
}

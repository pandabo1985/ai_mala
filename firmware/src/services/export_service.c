/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB Export Service Implementation
 *
 * Collects RMS data, events, and audio summary for export/debugging.
 */

#include "export_service.h"
#include "../drivers/drv_log.h"
#include <string.h>
#include <zephyr/sys/crc.h>

/* Configuration */
#define EXPORT_RMS_BUFFER_SIZE      100     /* Store up to 100 RMS samples */
#define EXPORT_EVENT_BUFFER_SIZE    10      /* Store up to 10 events */
#define EXPORT_RMS_SAMPLE_INTERVAL  10      /* Sample every 10th RMS value */

/* Event entry */
typedef struct {
    char name[32];
    uint32_t timestamp_ms;
} export_event_t;

/* Export service state */
static struct {
    bool initialized;
    float rms_buffer[EXPORT_RMS_BUFFER_SIZE];
    uint16_t rms_count;
    uint16_t rms_push_counter;
    export_event_t events[EXPORT_EVENT_BUFFER_SIZE];
    uint16_t event_count;
    uint32_t audio_bytes;
    uint32_t audio_duration_ms;
    bool export_complete;
    uint32_t tick_counter;
} export_state = {0};

void export_service_init(void)
{
    if (export_state.initialized) {
        log_info("[EXPORT] Already initialized");
        return;
    }

    memset(&export_state, 0, sizeof(export_state));
    export_state.initialized = true;
    export_state.export_complete = true;  /* Start in complete state */

    log_info("[EXPORT] Service initialized");
}

void export_push_rms(float rms)
{
    if (!export_state.initialized) {
        return;
    }

    export_state.rms_push_counter++;

    /* Sample RMS values at reduced rate to avoid buffer overflow */
    if (export_state.rms_push_counter % EXPORT_RMS_SAMPLE_INTERVAL != 0) {
        return;
    }

    if (export_state.rms_count < EXPORT_RMS_BUFFER_SIZE) {
        export_state.rms_buffer[export_state.rms_count] = rms;
        export_state.rms_count++;
    }
}

void export_mark_event(const char *event_name)
{
    if (!export_state.initialized || event_name == NULL) {
        return;
    }

    if (export_state.event_count < EXPORT_EVENT_BUFFER_SIZE) {
        export_event_t *event = &export_state.events[export_state.event_count];
        strncpy(event->name, event_name, sizeof(event->name) - 1);
        event->name[sizeof(event->name) - 1] = '\0';
        event->timestamp_ms = export_state.tick_counter * 10;  /* Approximate timestamp */
        export_state.event_count++;
    }

    /* Mark export as incomplete when recording starts */
    if (strcmp(event_name, "recording") == 0) {
        export_state.export_complete = false;
    }

    log_info("[APP] %s", event_name);
}

void export_audio_summary(uint32_t bytes, uint32_t duration_ms)
{
    if (!export_state.initialized) {
        return;
    }

    export_state.audio_bytes = bytes;
    export_state.audio_duration_ms = duration_ms;
}

void export_flush(void)
{
    if (!export_state.initialized) {
        return;
    }

    log_info("[EXPORT] === Export Start ===");

    /* Calculate CRC32 for data integrity */
    uint32_t crc = 0;

    /* CRC events data */
    if (export_state.event_count > 0) {
        crc = crc32_ieee_update(crc, (uint8_t*)export_state.events,
                                export_state.event_count * sizeof(export_event_t));
    }

    /* CRC RMS data */
    if (export_state.rms_count > 0) {
        crc = crc32_ieee_update(crc, (uint8_t*)export_state.rms_buffer,
                                export_state.rms_count * sizeof(float));
    }

    log_info("[EXPORT] Data CRC32: 0x%08X", crc);

    /* Export events */
    log_info("[EXPORT] Events recorded: %u", export_state.event_count);
    for (uint16_t i = 0; i < export_state.event_count; i++) {
        log_info("[EXPORT] Event[%u]: %s @ %u ms",
                 i, export_state.events[i].name, export_state.events[i].timestamp_ms);
    }

    /* Export audio summary */
    log_info("[EXPORT] Audio: %u bytes, %u ms",
             export_state.audio_bytes, export_state.audio_duration_ms);

    /* Export RMS samples */
    log_info("[EXPORT] RMS samples: %u", export_state.rms_count);
    for (uint16_t i = 0; i < export_state.rms_count; i++) {
        /* Print RMS values in groups of 10 for readability */
        if (i % 10 == 0) {
            log_info("[RMS] %02u", (uint8_t)(export_state.rms_buffer[i]));
        }
    }

    log_info("[EXPORT] === Export Complete ===");

    /* Reset state for next recording */
    export_state.rms_count = 0;
    export_state.rms_push_counter = 0;
    export_state.event_count = 0;
    export_state.audio_bytes = 0;
    export_state.audio_duration_ms = 0;
    export_state.export_complete = true;
}

bool export_done(void)
{
    return export_state.export_complete;
}

void export_tick(uint32_t tick)
{
    export_state.tick_counter = tick;
}

/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB PDM Microphone Driver Implementation
 *
 * Implements PDM microphone interface using Zephyr PDM API.
 * Supports compile-time fake mode for testing without hardware.
 */

#include "drv_pdm_mic.h"
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(drv_pdm_mic, LOG_LEVEL_INF);

/* Audio configuration */
#define MIC_SAMPLE_RATE_HZ      8000
#define MIC_SAMPLES_PER_FRAME   400     /* 50ms at 8kHz */
#define MIC_BITS_PER_SAMPLE     16
#define MIC_NUM_BUFFERS         2       /* Double buffering */

/* Driver state */
static struct {
    bool initialized;
    bool running;
    int16_t buffers[MIC_NUM_BUFFERS][MIC_SAMPLES_PER_FRAME];
    uint8_t write_idx;
    uint8_t read_idx;
    bool frame_ready;
} mic_state = {0};

#ifdef CONFIG_PDM_MIC_FAKE_MODE
/* Fake mode: Generate simple test pattern */
static void mic_generate_fake_frame(void)
{
    static uint16_t counter = 0;

    /* Check for buffer overrun */
    if (mic_state.frame_ready) {
        LOG_WRN("Frame overrun - previous frame not consumed");
        return;  /* Drop new frame to prevent overwrite */
    }

    int16_t *buf = mic_state.buffers[mic_state.write_idx];

    /* Generate simple sine-like pattern for testing */
    for (int i = 0; i < MIC_SAMPLES_PER_FRAME; i++) {
        buf[i] = (int16_t)((counter + i) % 1000 - 500);
    }
    counter += MIC_SAMPLES_PER_FRAME;

    mic_state.frame_ready = true;
    mic_state.write_idx = (mic_state.write_idx + 1) % MIC_NUM_BUFFERS;
}

static void mic_fake_timer_handler(struct k_timer *timer)
{
    ARG_UNUSED(timer);
    if (mic_state.running) {
        mic_generate_fake_frame();
    }
}

K_TIMER_DEFINE(mic_fake_timer, mic_fake_timer_handler, NULL);
#endif /* CONFIG_PDM_MIC_FAKE_MODE */

bool mic_init(void)
{
    if (mic_state.initialized) {
        LOG_WRN("Microphone already initialized");
        return true;
    }

#ifdef CONFIG_PDM_MIC_FAKE_MODE
    LOG_INF("PDM microphone driver init (FAKE MODE)");
    LOG_INF("Sample rate: %d Hz, Frame size: %d samples",
            MIC_SAMPLE_RATE_HZ, MIC_SAMPLES_PER_FRAME);
#else
    LOG_INF("PDM microphone driver init");
    LOG_INF("Sample rate: %d Hz, Frame size: %d samples",
            MIC_SAMPLE_RATE_HZ, MIC_SAMPLES_PER_FRAME);

    /* TODO: Initialize Zephyr PDM device when hardware is available */
    /* Example:
     * const struct device *pdm_dev = DEVICE_DT_GET(DT_NODELABEL(pdm0));
     * if (!device_is_ready(pdm_dev)) {
     *     LOG_ERR("PDM device not ready");
     *     return false;
     * }
     */
#endif

    mic_state.initialized = true;
    mic_state.running = false;
    mic_state.write_idx = 0;
    mic_state.read_idx = 0;
    mic_state.frame_ready = false;

    return true;
}

bool mic_start(void)
{
    if (!mic_state.initialized) {
        LOG_ERR("Microphone not initialized");
        return false;
    }

    if (mic_state.running) {
        LOG_WRN("Microphone already running");
        return true;
    }

    LOG_INF("Starting microphone capture");

#ifdef CONFIG_PDM_MIC_FAKE_MODE
    /* Start fake timer: 50ms period for 8kHz/400 samples */
    k_timer_start(&mic_fake_timer, K_MSEC(50), K_MSEC(50));
#else
    /* TODO: Start PDM capture when hardware is available */
    /* Example:
     * struct pcm_stream_cfg stream = {
     *     .pcm_rate = MIC_SAMPLE_RATE_HZ,
     *     .pcm_width = MIC_BITS_PER_SAMPLE,
     *     .block_size = MIC_SAMPLES_PER_FRAME * sizeof(int16_t),
     *     .mem_slab = &pdm_mem_slab,
     * };
     * pdm_pcm_start(pdm_dev, &stream);
     */
#endif

    mic_state.running = true;
    mic_state.frame_ready = false;

    return true;
}

void mic_stop(void)
{
    if (!mic_state.running) {
        return;
    }

    LOG_INF("Stopping microphone capture");

#ifdef CONFIG_PDM_MIC_FAKE_MODE
    k_timer_stop(&mic_fake_timer);
#else
    /* TODO: Stop PDM capture when hardware is available */
    /* Example:
     * pdm_pcm_stop(pdm_dev);
     */
#endif

    mic_state.running = false;
    mic_state.frame_ready = false;
}

bool mic_has_frame(void)
{
    return mic_state.frame_ready;
}

bool mic_get_frame(int16_t **pcm, uint16_t *samples)
{
    if (!mic_state.frame_ready) {
        return false;
    }

    if (pcm == NULL || samples == NULL) {
        LOG_ERR("Invalid parameters");
        return false;
    }

    /* Return pointer to read buffer */
    *pcm = mic_state.buffers[mic_state.read_idx];
    *samples = MIC_SAMPLES_PER_FRAME;

    /* Advance read index and clear frame ready flag */
    mic_state.read_idx = (mic_state.read_idx + 1) % MIC_NUM_BUFFERS;
    mic_state.frame_ready = false;

    return true;
}

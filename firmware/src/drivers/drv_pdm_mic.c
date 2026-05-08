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
#ifndef CONFIG_PDM_MIC_FAKE_MODE
#include <zephyr/audio/dmic.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#endif /* !CONFIG_PDM_MIC_FAKE_MODE */

LOG_MODULE_REGISTER(drv_pdm_mic, LOG_LEVEL_INF);

/* Audio configuration */
#define MIC_SAMPLE_RATE_HZ      8000
#define MIC_SAMPLES_PER_FRAME   400     /* 50ms at 8kHz */
#define MIC_BITS_PER_SAMPLE     16
#define MIC_NUM_BUFFERS         2       /* Double buffering */

#ifndef CONFIG_PDM_MIC_FAKE_MODE
K_MEM_SLAB_DEFINE(mic_slab, (MIC_SAMPLES_PER_FRAME * sizeof(int16_t)), 2, 4);

static const struct device *dmic_dev;
#endif /* !CONFIG_PDM_MIC_FAKE_MODE */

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

    /* Update write index first, then set flag (ensures atomicity) */
    mic_state.write_idx = (mic_state.write_idx + 1) % MIC_NUM_BUFFERS;

    /* Memory barrier to ensure write_idx is updated before frame_ready */
    __sync_synchronize();

    mic_state.frame_ready = true;
}

static void mic_fake_timer_handler(struct k_timer *timer)
{
    ARG_UNUSED(timer);
    if (mic_state.running) {
        mic_generate_fake_frame();
    }
}

K_TIMER_DEFINE(mic_fake_timer, mic_fake_timer_handler, NULL);
#else /* !CONFIG_PDM_MIC_FAKE_MODE */
static void mic_real_timer_handler(struct k_timer *timer)
{
    ARG_UNUSED(timer);
    if (!mic_state.running || mic_state.frame_ready) {
        return;
    }
    void *buf = NULL;
    size_t size = 0;
    if (dmic_read(dmic_dev, 0, &buf, &size, 0) == 0 && buf != NULL) {
        memcpy(mic_state.buffers[mic_state.write_idx], buf,
               MIN(size, MIC_SAMPLES_PER_FRAME * 2));
        k_mem_slab_free(&mic_slab, &buf);
        mic_state.frame_ready = true;
        mic_state.write_idx = (mic_state.write_idx + 1) % MIC_NUM_BUFFERS;
    }
}
K_TIMER_DEFINE(mic_real_timer, mic_real_timer_handler, NULL);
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
    mic_state.initialized = true;
    mic_state.running = false;
    mic_state.write_idx = 0;
    mic_state.read_idx = 0;
    mic_state.frame_ready = false;
    return true;
#else
    LOG_INF("PDM microphone driver init");
    LOG_INF("Sample rate: %d Hz, Frame size: %d samples",
            MIC_SAMPLE_RATE_HZ, MIC_SAMPLES_PER_FRAME);

    dmic_dev = DEVICE_DT_GET(DT_NODELABEL(pdm20));
    if (!device_is_ready(dmic_dev)) {
        LOG_ERR("DMIC device not ready");
        return false;
    }
    mic_state.initialized = true;
    mic_state.running = false;
    mic_state.write_idx = 0;
    mic_state.read_idx = 0;
    mic_state.frame_ready = false;
    LOG_INF("Microphone initialized (real DMIC)");
    return true;
#endif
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
    /* stream 必须先于 cfg 声明 */
    struct pcm_stream_cfg stream = {
        .pcm_rate   = MIC_SAMPLE_RATE_HZ,
        .pcm_width  = MIC_BITS_PER_SAMPLE,
        .block_size = MIC_SAMPLES_PER_FRAME * 2,
        .mem_slab   = &mic_slab,
    };
    struct dmic_cfg cfg = {
        .io = {
            .min_pdm_clk_freq = 1000000U,
            .max_pdm_clk_freq = 3500000U,
            .min_pdm_clk_dc = 40,
            .max_pdm_clk_dc = 60,
        },
        .streams = &stream,
        .channel = {
            .req_num_chan = 1,
            .req_num_streams = 1,
            .req_chan_map_lo = dmic_build_channel_map(0, 0, PDM_CHAN_LEFT),
        },
    };
    if (dmic_configure(dmic_dev, &cfg) != 0) {
        LOG_ERR("DMIC configure failed");
        return false;
    }
    if (dmic_trigger(dmic_dev, DMIC_TRIGGER_START) != 0) {
        LOG_ERR("DMIC start failed");
        return false;
    }
    mic_state.write_idx = 0;
    mic_state.read_idx = 0;
    mic_state.frame_ready = false;
    k_timer_start(&mic_real_timer, K_MSEC(50), K_MSEC(50));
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
    dmic_trigger(dmic_dev, DMIC_TRIGGER_STOP);
    k_timer_stop(&mic_real_timer);
#endif

    mic_state.running = false;
    mic_state.frame_ready = false;
}

bool mic_has_frame(void)
{
    /* Use interrupt lock for atomic read */
    unsigned int key = irq_lock();
    bool result = mic_state.frame_ready;
    irq_unlock(key);
    return result;
}

bool mic_get_frame(int16_t **pcm, uint16_t *samples)
{
    /* Check parameters first */
    if (pcm == NULL || samples == NULL) {
        LOG_ERR("Invalid parameters");
        return false;
    }

    /* Use interrupt lock to protect critical section */
    unsigned int key = irq_lock();

    if (!mic_state.frame_ready) {
        irq_unlock(key);
        return false;
    }

    /* Boundary check for read_idx */
    if (mic_state.read_idx >= MIC_NUM_BUFFERS) {
        LOG_ERR("Invalid read_idx: %u", mic_state.read_idx);
        mic_state.read_idx = 0;  /* Recover */
        irq_unlock(key);
        return false;
    }

    /* Return pointer to read buffer */
    *pcm = mic_state.buffers[mic_state.read_idx];
    *samples = MIC_SAMPLES_PER_FRAME;

    /* Advance read index and clear frame ready flag */
    mic_state.read_idx = (mic_state.read_idx + 1) % MIC_NUM_BUFFERS;
    mic_state.frame_ready = false;

    irq_unlock(key);
    return true;
}

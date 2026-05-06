/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * NFC Driver - Near Field Communication
 *
 * Hardware: NFC1/NFC2 pins connected to nRF54L15 integrated NFC peripheral
 * Status: Framework implemented, waiting for Zephyr nRF54L15 NFC support
 *
 * Note: The nRF54L15 has integrated NFC capability, but Zephyr RTOS support
 * for nRF54L15 NFC peripheral is pending. Once available, this driver can be
 * upgraded from fake mode to real NFC communication.
 *
 * Reference: docs/reference/23AB_02_电路原理图技术指导.md - Section 6
 */

#include "drv_nfc.h"
#include "drv_log.h"
#include <zephyr/kernel.h>
#include <stdio.h>
#include <string.h>

/* NFC state */
static bool initialized = false;
static bool enabled = false;
static uint8_t nfc_message[256];
static uint16_t nfc_message_len = 0;

/* Initialize NFC */
bool nfc_init(void)
{
    /* Return success if already initialized (idempotent) */
    if (initialized) {
        return true;
    }

    log_info("[NFC] Initializing NFC driver");

#ifdef CONFIG_NFC
    /* Check if NFC is available in device tree */
    #if DT_NODE_HAS_STATUS(DT_NODELABEL(nfct), okay)
        const struct device *nfc_dev = DEVICE_DT_GET(DT_NODELABEL(nfct));
        if (!device_is_ready(nfc_dev)) {
            log_warn("[NFC] NFC device not ready, using fake mode");
            initialized = true;
            enabled = false;
            return true;
        }
        log_info("[NFC] NFC peripheral available");
        /* NFC peripheral initialization pending Zephyr nRF54L15 support
         *
         * Hardware ready: NFC1/NFC2 pins connected to nRF54L15
         * Waiting for: Zephyr RTOS NFC driver for nRF54L15
         *
         * When available, implement:
         * 1. NFC peripheral initialization
         * 2. NDEF message formatting
         * 3. NFC field detection
         * 4. Read/write operations
         */
    #else
        log_warn("[NFC] NFC not configured in device tree");
    #endif
#else
    log_warn("[NFC] CONFIG_NFC not enabled, using fake mode");
#endif

    initialized = true;
    enabled = false;

    log_info("[NFC] NFC driver initialized (fake mode)");
    return true;
}

/* Set NFC message */
bool nfc_set_message(nfc_msg_type_t type, const uint8_t *data, uint16_t len)
{
    if (!initialized) {
        log_error("[NFC] NFC not initialized");
        return false;
    }

    if (!data || len == 0 || len > sizeof(nfc_message)) {
        log_error("[NFC] Invalid message data");
        return false;
    }

    /* Store message */
    memcpy(nfc_message, data, len);
    nfc_message_len = len;

    log_info("[NFC] Message set: type=%d, len=%d", type, len);
    return true;
}

/* Set device info message */
bool nfc_set_device_info(const char *device_name, const char *firmware_version)
{
    if (!initialized) {
        return false;
    }

    if (!device_name || !firmware_version) {
        return false;
    }

    /* Create simple text message */
    char info[128];
    int len = snprintf(info, sizeof(info), "%s v%s", device_name, firmware_version);

    if (len < 0 || len >= sizeof(info)) {
        log_error("[NFC] Device info too long");
        return false;
    }

    return nfc_set_message(NFC_MSG_TYPE_DEVICE_INFO, (const uint8_t *)info, len);
}

/* Set Bluetooth pairing info */
bool nfc_set_bt_pairing_info(const uint8_t *bt_addr, const char *device_name)
{
    if (!initialized) {
        return false;
    }

    if (!bt_addr || !device_name) {
        return false;
    }

    /* Create Bluetooth pairing message
     * Format: [BT_ADDR(6)] + [NAME_LEN(1)] + [NAME(N)]
     */
    uint8_t pairing_msg[64];
    uint8_t name_len = strlen(device_name);

    if (name_len > 50) {
        log_error("[NFC] Device name too long");
        return false;
    }

    /* Copy BT address */
    memcpy(pairing_msg, bt_addr, 6);

    /* Copy name length and name */
    pairing_msg[6] = name_len;
    memcpy(&pairing_msg[7], device_name, name_len);

    uint16_t total_len = 7 + name_len;

    log_info("[NFC] BT pairing info set: %02X:%02X:%02X:%02X:%02X:%02X, %s",
             bt_addr[0], bt_addr[1], bt_addr[2],
             bt_addr[3], bt_addr[4], bt_addr[5],
             device_name);

    return nfc_set_message(NFC_MSG_TYPE_BT_PAIRING, pairing_msg, total_len);
}

/* Enable/disable NFC */
bool nfc_enable(bool enable)
{
    if (!initialized) {
        return false;
    }

    enabled = enable;

    log_info("[NFC] NFC %s", enable ? "enabled" : "disabled");
    return true;
}

/* Check if NFC field detected */
bool nfc_field_detected(void)
{
    if (!initialized || !enabled) {
        return false;
    }

    /* In fake mode, always return false */
    return false;
}

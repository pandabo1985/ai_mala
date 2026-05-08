/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * NFC Driver - Near Field Communication
 *
 * Hardware: NFC1/NFC2 pins connected to nRF54L15 integrated NFC peripheral
 *
 * This driver publishes the current device information as an NFC Forum
 * Type 2 Tag using Nordic's T2T/NDEF libraries.
 *
 * Reference: docs/reference/23AB_02_电路原理图技术指导.md - Section 6
 */

#include "drv_nfc.h"
#include "drv_log.h"

#include <errno.h>
#include <nfc_t2t_lib.h>
#include <nfc/ndef/msg.h>
#include <nfc/ndef/text_rec.h>
#include <stdio.h>
#include <string.h>
#include <zephyr/kernel.h>

/* NFC state */
static bool initialized = false;
static bool enabled = false;
static bool field_detected = false;
static nfc_msg_type_t nfc_message_type = NFC_MSG_TYPE_DEVICE_INFO;
static uint8_t nfc_message[128];
static uint16_t nfc_message_len = 0;
static uint8_t ndef_msg_buf[256];
static const uint8_t lang_code[] = {'e', 'n'};
static const uint8_t default_message[] = "ARCH_BEAD";

static void nfc_callback(void *context,
                         nfc_t2t_event_t event,
                         const uint8_t *data,
                         size_t data_length)
{
    ARG_UNUSED(context);
    ARG_UNUSED(data);
    ARG_UNUSED(data_length);

    switch (event) {
    case NFC_T2T_EVENT_FIELD_ON:
        field_detected = true;
        log_info("[NFC] Field detected");
        break;
    case NFC_T2T_EVENT_FIELD_OFF:
        field_detected = false;
        log_info("[NFC] Field removed");
        break;
    case NFC_T2T_EVENT_STOPPED:
        enabled = false;
        field_detected = false;
        log_info("[NFC] Emulation stopped");
        break;
    default:
        break;
    }
}

static int nfc_encode_text_message(const uint8_t *text,
                                   uint16_t text_len,
                                   uint32_t *encoded_len)
{
    int err;

    NFC_NDEF_TEXT_RECORD_DESC_DEF(text_rec,
                                  UTF_8,
                                  lang_code,
                                  sizeof(lang_code),
                                  text,
                                  text_len);

    NFC_NDEF_MSG_DEF(text_msg, 1);

    err = nfc_ndef_msg_record_add(&NFC_NDEF_MSG(text_msg),
                                  &NFC_NDEF_TEXT_RECORD_DESC(text_rec));
    if (err < 0) {
        log_error("[NFC] Failed to add text record: %d", err);
        return err;
    }

    err = nfc_ndef_msg_encode(&NFC_NDEF_MSG(text_msg), ndef_msg_buf, encoded_len);
    if (err < 0) {
        log_error("[NFC] Failed to encode NDEF message: %d", err);
        return err;
    }

    return 0;
}

static bool nfc_apply_payload_and_start(void)
{
    uint32_t encoded_len = sizeof(ndef_msg_buf);
    int err;

    err = nfc_t2t_emulation_stop();
    if (err < 0) {
        log_warn("[NFC] nfc_t2t_emulation_stop returned %d", err);
    }

    err = nfc_t2t_done();
    if (err < 0) {
        log_warn("[NFC] nfc_t2t_done returned %d", err);
    }

    err = nfc_t2t_setup(nfc_callback, NULL);
    if (err < 0) {
        log_error("[NFC] Failed to re-setup NFC T2T: %d", err);
        return false;
    }

    err = nfc_encode_text_message(nfc_message, nfc_message_len, &encoded_len);
    if (err < 0) {
        return false;
    }

    err = nfc_t2t_payload_set(ndef_msg_buf, encoded_len);
    if (err < 0) {
        log_error("[NFC] Failed to set NFC payload: %d", err);
        return false;
    }

    err = nfc_t2t_emulation_start();
    if (err < 0) {
        log_error("[NFC] Failed to start NFC emulation: %d", err);
        return false;
    }

    enabled = true;
    field_detected = false;
    log_info("[NFC] NFC emulation started");
    return true;
}

/* Initialize NFC */
bool nfc_init(void)
{
    if (initialized) {
        return true;
    }

    log_info("[NFC] Initializing NFC driver");

    if (!IS_ENABLED(CONFIG_NFC_T2T_NRFXLIB)) {
        log_warn("[NFC] CONFIG_NFC_T2T_NRFXLIB not enabled, using fake mode");
        initialized = true;
        enabled = false;
        return true;
    }

#if DT_NODE_HAS_STATUS(DT_NODELABEL(nfct), okay)
    if (nfc_t2t_setup(nfc_callback, NULL) < 0) {
        log_warn("[NFC] NFC T2T setup failed, using fake mode");
        initialized = true;
        enabled = false;
        return true;
    }
#else
    log_warn("[NFC] NFC peripheral not enabled in device tree");
    initialized = true;
    enabled = false;
    return true;
#endif

    nfc_message_type = NFC_MSG_TYPE_DEVICE_INFO;
    memcpy(nfc_message, default_message, sizeof(default_message) - 1);
    nfc_message_len = sizeof(default_message) - 1;

    initialized = true;
    enabled = false;
    field_detected = false;

    log_info("[NFC] NFC driver initialized");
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

    nfc_message_type = type;
    memcpy(nfc_message, data, len);
    nfc_message_len = len;

    log_info("[NFC] Message set: type=%d, len=%d", type, len);

    if (enabled) {
        return nfc_apply_payload_and_start();
    }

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

    char info[128];
    int len = snprintf(info, sizeof(info), "%s v%s", device_name, firmware_version);

    if (len < 0 || len >= (int)sizeof(info)) {
        log_error("[NFC] Device info too long");
        return false;
    }

    return nfc_set_message(NFC_MSG_TYPE_DEVICE_INFO, (const uint8_t *)info, (uint16_t)len);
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

    char pairing_msg[128];

    int len = snprintf(pairing_msg, sizeof(pairing_msg),
                       "BT %02X:%02X:%02X:%02X:%02X:%02X %s",
                       bt_addr[0], bt_addr[1], bt_addr[2],
                       bt_addr[3], bt_addr[4], bt_addr[5],
                       device_name);

    if (len < 0 || len >= (int)sizeof(pairing_msg)) {
        log_error("[NFC] Pairing info too long");
        return false;
    }

    log_info("[NFC] BT pairing info set: %02X:%02X:%02X:%02X:%02X:%02X, %s",
             bt_addr[0], bt_addr[1], bt_addr[2],
             bt_addr[3], bt_addr[4], bt_addr[5],
             device_name);

    return nfc_set_message(NFC_MSG_TYPE_BT_PAIRING, (const uint8_t *)pairing_msg, (uint16_t)len);
}

/* Enable/disable NFC */
bool nfc_enable(bool enable)
{
    if (!initialized) {
        return false;
    }

    if (!enable) {
        if (enabled) {
            int err = nfc_t2t_emulation_stop();
            if (err < 0) {
                log_warn("[NFC] Failed to stop NFC emulation: %d", err);
            }

            err = nfc_t2t_done();
            if (err < 0) {
                log_warn("[NFC] Failed to release NFC callback: %d", err);
            }
        }

        enabled = false;
        field_detected = false;
        log_info("[NFC] NFC disabled");
        return true;
    }

    if (nfc_message_len == 0) {
        memcpy(nfc_message, default_message, sizeof(default_message) - 1);
        nfc_message_len = sizeof(default_message) - 1;
        nfc_message_type = NFC_MSG_TYPE_DEVICE_INFO;
    }

    if (!nfc_apply_payload_and_start()) {
        return false;
    }

    log_info("[NFC] NFC enabled (type=%d)", nfc_message_type);
    return true;
}

/* Check if NFC field detected */
bool nfc_field_detected(void)
{
    if (!initialized || !enabled) {
        return false;
    }

    return field_detected;
}

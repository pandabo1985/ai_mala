/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * NFC Driver - Near Field Communication
 *
 * Provides NFC tag emulation for device pairing and information sharing.
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief NFC message type
 */
typedef enum {
    NFC_MSG_TYPE_TEXT = 0,      /**< Plain text message */
    NFC_MSG_TYPE_URI,           /**< URI/URL message */
    NFC_MSG_TYPE_BT_PAIRING,    /**< Bluetooth pairing info */
    NFC_MSG_TYPE_DEVICE_INFO    /**< Device information */
} nfc_msg_type_t;

/**
 * @brief Initialize NFC driver
 *
 * Configures NFC peripheral and starts tag emulation.
 *
 * @return true if initialization successful, false otherwise
 */
bool nfc_init(void);

/**
 * @brief Set NFC message
 *
 * Sets the message that will be transmitted when NFC reader is detected.
 *
 * @param type Message type
 * @param data Message data
 * @param len Data length
 * @return true if successful, false otherwise
 */
bool nfc_set_message(nfc_msg_type_t type, const uint8_t *data, uint16_t len);

/**
 * @brief Set device info message
 *
 * Sets device information (name, version, etc.) as NFC message.
 *
 * @param device_name Device name string
 * @param firmware_version Firmware version string
 * @return true if successful, false otherwise
 */
bool nfc_set_device_info(const char *device_name, const char *firmware_version);

/**
 * @brief Set Bluetooth pairing info
 *
 * Sets Bluetooth pairing information for easy pairing via NFC.
 *
 * @param bt_addr Bluetooth address (6 bytes)
 * @param device_name Device name
 * @return true if successful, false otherwise
 */
bool nfc_set_bt_pairing_info(const uint8_t *bt_addr, const char *device_name);

/**
 * @brief Enable/disable NFC
 *
 * @param enable true to enable, false to disable
 * @return true if successful, false otherwise
 */
bool nfc_enable(bool enable);

/**
 * @brief Check if NFC field is detected
 *
 * @return true if NFC reader field detected, false otherwise
 */
bool nfc_field_detected(void);

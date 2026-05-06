/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * BLE Service - Core Bluetooth Management
 */

#include "ble_service.h"
#include <zephyr/kernel.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/uuid.h>
#include "../drivers/drv_log.h"

/* BLE state */
static ble_state_t current_state = BLE_STATE_DISCONNECTED;
static struct bt_conn *current_conn = NULL;
static ble_state_callback_t state_callback = NULL;

/* Device name */
#define DEVICE_NAME "ARCH_BEAD"
#define DEVICE_NAME_LEN (sizeof(DEVICE_NAME) - 1)

/* Advertising data */
static const struct bt_data ad[] = {
    BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
    BT_DATA(BT_DATA_NAME_COMPLETE, DEVICE_NAME, DEVICE_NAME_LEN),
};

/* Update BLE state */
static void update_state(ble_state_t new_state)
{
    if (current_state != new_state) {
        current_state = new_state;
        log_info("[BLE] State changed to %d", new_state);

        if (state_callback) {
            state_callback(new_state);
        }
    }
}

/* Connection callbacks */
static void connected(struct bt_conn *conn, uint8_t err)
{
    if (err) {
        log_error("[BLE] Connection failed (err %u)", err);
        update_state(BLE_STATE_ERROR);
        return;
    }

    log_info("[BLE] Connected");
    current_conn = bt_conn_ref(conn);
    update_state(BLE_STATE_CONNECTED);
}

static void disconnected(struct bt_conn *conn, uint8_t reason)
{
    log_info("[BLE] Disconnected (reason %u)", reason);

    if (current_conn) {
        bt_conn_unref(current_conn);
        current_conn = NULL;
    }

    update_state(BLE_STATE_DISCONNECTED);

    /* Restart advertising */
    ble_service_start_advertising();
}

BT_CONN_CB_DEFINE(conn_callbacks) = {
    .connected = connected,
    .disconnected = disconnected,
};

/* Initialize BLE service */
bool ble_service_init(void)
{
    int err;

    log_info("[BLE] Initializing Bluetooth");

    /* Enable Bluetooth */
    err = bt_enable(NULL);
    if (err) {
        log_error("[BLE] Bluetooth init failed (err %d)", err);
        update_state(BLE_STATE_ERROR);
        return false;
    }

    log_info("[BLE] Bluetooth initialized");

    /* Start advertising */
    if (!ble_service_start_advertising()) {
        return false;
    }

    return true;
}

/* Start advertising */
bool ble_service_start_advertising(void)
{
    int err;

    log_info("[BLE] Starting advertising");

    err = bt_le_adv_start(BT_LE_ADV_CONN, ad, ARRAY_SIZE(ad), NULL, 0);
    if (err) {
        log_error("[BLE] Advertising failed to start (err %d)", err);
        update_state(BLE_STATE_ERROR);
        return false;
    }

    log_info("[BLE] Advertising started");
    update_state(BLE_STATE_ADVERTISING);
    return true;
}

/* Stop advertising */
bool ble_service_stop_advertising(void)
{
    int err;

    log_info("[BLE] Stopping advertising");

    err = bt_le_adv_stop();
    if (err) {
        log_error("[BLE] Failed to stop advertising (err %d)", err);
        return false;
    }

    log_info("[BLE] Advertising stopped");
    update_state(BLE_STATE_DISCONNECTED);
    return true;
}

/* Get current state */
ble_state_t ble_service_get_state(void)
{
    return current_state;
}

/* Check if connected */
bool ble_service_is_connected(void)
{
    return current_state == BLE_STATE_CONNECTED;
}

/* Register callback */
void ble_service_register_callback(ble_state_callback_t callback)
{
    state_callback = callback;
}

/* Disconnect */
bool ble_service_disconnect(void)
{
    if (!current_conn) {
        log_warn("[BLE] No active connection to disconnect");
        return false;
    }

    int err = bt_conn_disconnect(current_conn, BT_HCI_ERR_REMOTE_USER_TERM_CONN);
    if (err) {
        log_error("[BLE] Disconnect failed (err %d)", err);
        return false;
    }

    return true;
}

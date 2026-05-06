/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * BLE Control Service - LED and Device Control
 */

#include "ble_control_service.h"
#include "ble_service.h"
#include <zephyr/kernel.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/uuid.h>
#include "../drivers/drv_log.h"

/* Custom UUID for control service: 0000FFE0-0000-1000-8000-00805F9B34FB */
#define BT_UUID_CONTROL_SERVICE_VAL \
    BT_UUID_128_ENCODE(0x0000ffe0, 0x0000, 0x1000, 0x8000, 0x00805f9b34fb)

#define BT_UUID_CONTROL_SERVICE \
    BT_UUID_DECLARE_128(BT_UUID_CONTROL_SERVICE_VAL)

/* LED control characteristic: 0000FFE1-0000-1000-8000-00805F9B34FB */
#define BT_UUID_LED_CONTROL_CHAR_VAL \
    BT_UUID_128_ENCODE(0x0000ffe1, 0x0000, 0x1000, 0x8000, 0x00805f9b34fb)

#define BT_UUID_LED_CONTROL_CHAR \
    BT_UUID_DECLARE_128(BT_UUID_LED_CONTROL_CHAR_VAL)

/* Device command characteristic: 0000FFE2-0000-1000-8000-00805F9B34FB */
#define BT_UUID_DEVICE_CMD_CHAR_VAL \
    BT_UUID_128_ENCODE(0x0000ffe2, 0x0000, 0x1000, 0x8000, 0x00805f9b34fb)

#define BT_UUID_DEVICE_CMD_CHAR \
    BT_UUID_DECLARE_128(BT_UUID_DEVICE_CMD_CHAR_VAL)

/* Callbacks */
static led_control_callback_t led_callback = NULL;
static device_cmd_callback_t cmd_callback = NULL;

/* GATT write callbacks */
static ssize_t write_led_control(struct bt_conn *conn,
                                 const struct bt_gatt_attr *attr,
                                 const void *buf, uint16_t len,
                                 uint16_t offset, uint8_t flags)
{
    if (offset != 0) {
        return BT_GATT_ERR(BT_ATT_ERR_INVALID_OFFSET);
    }

    if (len != 4) {
        log_error("[BLE] Invalid LED control data length: %d", len);
        return BT_GATT_ERR(BT_ATT_ERR_INVALID_ATTRIBUTE_LEN);
    }

    const uint8_t *data = buf;
    led_control_t control = {
        .red = data[0],
        .green = data[1],
        .blue = data[2],
        .brightness = data[3]
    };

    log_info("[BLE] LED control: R=%d G=%d B=%d Br=%d",
             control.red, control.green, control.blue, control.brightness);

    if (led_callback) {
        led_callback(&control);
    }

    return len;
}

static ssize_t write_device_cmd(struct bt_conn *conn,
                               const struct bt_gatt_attr *attr,
                               const void *buf, uint16_t len,
                               uint16_t offset, uint8_t flags)
{
    if (offset != 0) {
        return BT_GATT_ERR(BT_ATT_ERR_INVALID_OFFSET);
    }

    if (len != 1) {
        log_error("[BLE] Invalid device command length: %d", len);
        return BT_GATT_ERR(BT_ATT_ERR_INVALID_ATTRIBUTE_LEN);
    }

    const uint8_t *data = buf;
    device_cmd_t cmd = (device_cmd_t)data[0];

    log_info("[BLE] Device command: 0x%02X", cmd);

    if (cmd_callback) {
        cmd_callback(cmd);
    }

    return len;
}

/* Control service definition */
BT_GATT_SERVICE_DEFINE(control_svc,
    BT_GATT_PRIMARY_SERVICE(BT_UUID_CONTROL_SERVICE),

    /* LED control characteristic */
    BT_GATT_CHARACTERISTIC(BT_UUID_LED_CONTROL_CHAR,
                          BT_GATT_CHRC_WRITE | BT_GATT_CHRC_WRITE_WITHOUT_RESP,
                          BT_GATT_PERM_WRITE,
                          NULL, write_led_control, NULL),

    /* Device command characteristic */
    BT_GATT_CHARACTERISTIC(BT_UUID_DEVICE_CMD_CHAR,
                          BT_GATT_CHRC_WRITE,
                          BT_GATT_PERM_WRITE,
                          NULL, write_device_cmd, NULL),
);

/* Initialize control service */
bool ble_control_service_init(void)
{
    log_info("[BLE] Control service initialized");
    return true;
}

/* Register LED callback */
void ble_control_register_led_callback(led_control_callback_t callback)
{
    led_callback = callback;
}

/* Register command callback */
void ble_control_register_cmd_callback(device_cmd_callback_t callback)
{
    cmd_callback = callback;
}

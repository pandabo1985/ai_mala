/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * BLE Status Service - Battery and Sensor Status
 */

#include "ble_status_service.h"
#include "ble_service.h"
#include <zephyr/kernel.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/uuid.h>
#include "../drivers/drv_log.h"

/* Custom UUID for status service: 0000FFF0-0000-1000-8000-00805F9B34FB */
#define BT_UUID_STATUS_SERVICE_VAL \
    BT_UUID_128_ENCODE(0x0000fff0, 0x0000, 0x1000, 0x8000, 0x00805f9b34fb)

#define BT_UUID_STATUS_SERVICE \
    BT_UUID_DECLARE_128(BT_UUID_STATUS_SERVICE_VAL)

/* Battery characteristic: 0000FFF1-0000-1000-8000-00805F9B34FB */
#define BT_UUID_BATTERY_CHAR_VAL \
    BT_UUID_128_ENCODE(0x0000fff1, 0x0000, 0x1000, 0x8000, 0x00805f9b34fb)

#define BT_UUID_BATTERY_CHAR \
    BT_UUID_DECLARE_128(BT_UUID_BATTERY_CHAR_VAL)

/* IMU characteristic: 0000FFF2-0000-1000-8000-00805F9B34FB */
#define BT_UUID_IMU_CHAR_VAL \
    BT_UUID_128_ENCODE(0x0000fff2, 0x0000, 0x1000, 0x8000, 0x00805f9b34fb)

#define BT_UUID_IMU_CHAR \
    BT_UUID_DECLARE_128(BT_UUID_IMU_CHAR_VAL)

/* Status data */
static battery_status_t battery_status = {0};
static imu_status_t imu_status = {0};

/* Battery data format: [level(1), voltage_h(1), voltage_l(1), charging(1)] */
static uint8_t battery_data[4] = {0};

/* IMU data format: [gyro_x(4), gyro_y(4), gyro_z(4), tap(1)] */
static uint8_t imu_data[13] = {0};

/* GATT read callbacks */
static ssize_t read_battery(struct bt_conn *conn,
                           const struct bt_gatt_attr *attr,
                           void *buf, uint16_t len, uint16_t offset)
{
    return bt_gatt_attr_read(conn, attr, buf, len, offset,
                            battery_data, sizeof(battery_data));
}

static ssize_t read_imu(struct bt_conn *conn,
                       const struct bt_gatt_attr *attr,
                       void *buf, uint16_t len, uint16_t offset)
{
    return bt_gatt_attr_read(conn, attr, buf, len, offset,
                            imu_data, sizeof(imu_data));
}

/* CCC changed callback */
static void battery_ccc_changed(const struct bt_gatt_attr *attr, uint16_t value)
{
    log_info("[BLE] Battery notifications %s",
             value == BT_GATT_CCC_NOTIFY ? "enabled" : "disabled");
}

static void imu_ccc_changed(const struct bt_gatt_attr *attr, uint16_t value)
{
    log_info("[BLE] IMU notifications %s",
             value == BT_GATT_CCC_NOTIFY ? "enabled" : "disabled");
}

/* Status service definition */
BT_GATT_SERVICE_DEFINE(status_svc,
    BT_GATT_PRIMARY_SERVICE(BT_UUID_STATUS_SERVICE),

    /* Battery characteristic */
    BT_GATT_CHARACTERISTIC(BT_UUID_BATTERY_CHAR,
                          BT_GATT_CHRC_READ | BT_GATT_CHRC_NOTIFY,
                          BT_GATT_PERM_READ,
                          read_battery, NULL, NULL),
    BT_GATT_CCC(battery_ccc_changed, BT_GATT_PERM_READ | BT_GATT_PERM_WRITE),

    /* IMU characteristic */
    BT_GATT_CHARACTERISTIC(BT_UUID_IMU_CHAR,
                          BT_GATT_CHRC_READ | BT_GATT_CHRC_NOTIFY,
                          BT_GATT_PERM_READ,
                          read_imu, NULL, NULL),
    BT_GATT_CCC(imu_ccc_changed, BT_GATT_PERM_READ | BT_GATT_PERM_WRITE),
);

/* Initialize status service */
bool ble_status_service_init(void)
{
    log_info("[BLE] Status service initialized");
    return true;
}

/* Update battery status */
bool ble_status_update_battery(const battery_status_t *status)
{
    if (!status) {
        return false;
    }

    battery_status = *status;

    /* Pack data */
    battery_data[0] = status->level;
    battery_data[1] = (status->voltage_mv >> 8) & 0xFF;
    battery_data[2] = status->voltage_mv & 0xFF;
    battery_data[3] = status->charging ? 1 : 0;

    /* Notify if connected */
    if (ble_service_is_connected()) {
        bt_gatt_notify(NULL, &status_svc.attrs[1], battery_data, sizeof(battery_data));
    }

    return true;
}

/* Update IMU status */
bool ble_status_update_imu(const imu_status_t *status)
{
    if (!status) {
        return false;
    }

    imu_status = *status;

    /* Pack data (float as bytes) */
    memcpy(&imu_data[0], &status->gyro_x, 4);
    memcpy(&imu_data[4], &status->gyro_y, 4);
    memcpy(&imu_data[8], &status->gyro_z, 4);
    imu_data[12] = status->double_tap ? 1 : 0;

    /* Notify if connected */
    if (ble_service_is_connected()) {
        bt_gatt_notify(NULL, &status_svc.attrs[4], imu_data, sizeof(imu_data));
    }

    return true;
}

/* Get battery status */
bool ble_status_get_battery(battery_status_t *status)
{
    if (!status) {
        return false;
    }

    *status = battery_status;
    return true;
}

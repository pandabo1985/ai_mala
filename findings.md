# 23AB_02 Module Implementation Review Findings

Working notes for per-function implementation review.

## Hardware Baseline From `23AB_02_circuit_analysis.md`
- MCU: nRF54L15 / 54L15.
- NFC: `NFC1=P1.02`, `NFC2=P1.03`; no external NFC controller.
- LED: single-wire digital LED DIN, confirmed from `23AB_02.pdf` schematic as `P1.12`.
- PDM: `MP_CLOCK=P1.06`, `MP_DATA=P2.10`; `P1.06` consumes AIN2.
- IMU: BMI1720 on I2C_0, `SCL=P2.01`, `SDA=P2.05`; no INT1/INT2.
- Fuel gauge: LP6248 on I2C_1, `MAX_SCL=P1.08`, `MAX_SDA=P1.07`; no ALRT; `CELL=Battery+`, `VDD=+3V0`.
- Wireless charger: NU1680 exists, but V2 does not assign NU1680 SCL/SDA to MCU; firmware should not assume controllable I2C/GPIO unless later confirmed.
- Charger: 4054 exists; `BAT_Full / ~CHRG` is one status net, not known to be connected to MCU.
- Removed/non-scope items: battery ADC divider, IMU/fuel gauge interrupts, external NFC controller, external Flash/SPI.

## Implementation Inventory
- Board DTS: `firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15_nrf54l15_cpuapp.dts`
- Board metadata: `firmware/src/board/board_config.{c,h}`
- Project config: `firmware/prj.conf`
- Driver modules: `drv_led_strip`, `drv_bmi1720`, `drv_pdm_mic`, `drv_fuel_gauge`, `drv_charger`, `drv_wireless_charger`, `drv_nfc`
- Services/app integration: `main.c`, `light_service`, `motion_service`, `audio_service`, BLE services, `board_self_test`

## Findings
- Board configuration mismatch: DTS `rgb_led.gpios` is still `gpio0 4` with a placeholder comment, while the current hardware baseline says LED DIN is `P1.12` from `23AB_02.pdf`. `board_config.c` also reports `.led_din_pin = 4` as a P0.xx placeholder. Evidence: `cb23_nrf54l15_nrf54l15_cpuapp.dts:24-30`, `board_config.c:13-21`.
- Board configuration match: IMU I2C_0 maps to SDA `P2.05`, SCL `P2.01`; fuel gauge I2C_1 maps to SDA `P1.07`, SCL `P1.08`; PDM maps CLK `P1.06`, DIN `P2.10`. Evidence: `cb23_nrf54l15_nrf54l15_cpuapp.dts:99-125`, `174-229`.
- NU1680 hardware assumption mostly respected at DTS level: `i2c22`/`nu1680@61` is present but disabled with a comment that NU1680 control/status pins are not assigned. Evidence: `cb23_nrf54l15_nrf54l15_cpuapp.dts:127-140`.
- Potential metadata ambiguity: `board_config_t` stores only numeric pin values without port numbers, so P1/P2 pins cannot be represented unambiguously if consumers use this metadata beyond display/logging. Evidence: `board_config.h:18-25`, `board_config.c:14-21`.
- LED implementation status: `drv_led_strip.c` implements a single-wire WS2812-like bit-banged driver using `DT_CHOSEN(zephyr_led_strip)` and supports GPIO ports 0/1/2, so the driver can technically support P1.12. However, current DTS binds it to P0.04, so hardware behavior is wrong until DTS is corrected. Evidence: `drv_led_strip.c:20-46`, `72-124`, `127-151`; DTS evidence above.
- IMU implementation status: BMI1720 driver initializes over I2C, verifies chip ID, configures gyro, and reads gyro data by polling. It does not configure INT GPIOs, matching the hardware baseline. Risk: `imu_is_double_tap()` still exposes a polled double-tap helper despite interrupts being NC, so higher layers should not use it as a wake/event path. Evidence: `drv_bmi1720.c:71-121`, `140-193`.
- PDM implementation status: `drv_pdm_mic.c` uses Zephyr DMIC on `pdm20`; pin mapping comes from DTS and matches `P1.06/P2.10`. It configures one 8 kHz 16-bit mono stream and polls frames via timer. Evidence: `drv_pdm_mic.c:123-188`.
- Fuel gauge implementation status: LP6248 driver uses I2C bus from `DT_NODELABEL(fuel_gauge)` and address `0x36`, matching the DTS/baseline. It provides SOC, voltage, and charging reads. Risk: register map/conversion constants appear locally defined and still need datasheet/hardware validation; the baseline itself said LP6248 needs a new driver and register details must be confirmed. Evidence: `drv_fuel_gauge.c:12-19`, `29-59`, `63-113`.
- 4054 charger implementation status: driver recognizes that 23AB_02 V2 does not assign 4054 status pins to MCU and returns initialized without GPIOs. This matches the current hardware baseline. Risk: the optional GPIO path still models separate `bat_full` and `chrg` nodes, while the reviewed schematic has one `BAT_Full / ~CHRG` net, so it should not be enabled without a board revision. Evidence: `drv_charger.c:14-17`, `53-57`, `99-138`.
- NU1680 wireless implementation status: driver treats NU1680 I2C as optional/future and returns success with no status bus when `i2c22` is disabled. This matches the baseline that NU1680 SCL/SDA are not assigned to MCU. Evidence: `drv_wireless_charger.c:13-18`, `31-37`, `61-75`, `97-126`.
- NFC implementation status: driver uses Nordic integrated NFC Type 2 Tag/NDEF APIs and does not configure any external NFC controller, matching the baseline. Evidence: `drv_nfc.c:6-11`, `140-178`, `261-299`.
- Main integration status: startup initializes self-test first, then BLE/fuel gauge/charger/wireless/LED/NFC/IMU/PDM/app, and the main loop polls battery every 60s plus app/light ticks every 10ms. Evidence: `main.c:124-207`, `216-287`.
- Board self-test status: self-test only gates PDM init as fatal and treats fuel gauge detection as non-fatal. It does not test LED GPIO, IMU I2C, NFC, charger, wireless charger, or BLE. Evidence: `board_self_test.c:12-41`.
- Light service status: service drives the single LED through `drv_led_strip`, so it depends on fixing DTS to P1.12. It supports breath, RMS resonance, white flash, and fadeout modes. Evidence: `light_service.c:83-163`, `165-224`.
- Motion/app status: app leaves IDLE only on `motion_get_double_tap()`, which calls `imu_is_double_tap()`. The hardware baseline removed IMU INT1/INT2, and the BMI1720 driver does not configure double-tap detection registers, so the primary app trigger path is not implemented reliably for current hardware. Evidence: `app_state_machine.c:170-183`, `motion_service.c:135-142`, `drv_bmi1720.c:173-193`.
- Audio service status: audio service uses the PDM driver and provides 10-second recording frame collection, which aligns with the PDM module being present. Evidence: `audio_service.c:89-151`, `154-220`.
- BLE status/control: BLE advertising, custom battery/IMU status, and LED/device-control GATT services exist. Battery status is updated from the main 60s polling loop; IMU status update API exists but no main-loop producer was found in the inspected path. Evidence: `ble_service.c:77-119`, `ble_status_service.c:96-147`, `ble_control_service.c:100-134`, `main.c:224-259`.

## Verification
- Existing `firmware/build` artifacts are stale for this review: generated `.config` still has `CONFIG_PDM_MIC_FAKE_MODE=y` even though `firmware/prj.conf` sets it to `n`, and generated `zephyr.dts` lacks the current `zephyr,led-strip` chosen node. A fresh build is required before relying on build artifacts. Evidence: `firmware/build/firmware/zephyr/.config`, `firmware/build/firmware/zephyr/zephyr.dts`, `firmware/prj.conf:32-35`.

# 23AB Firmware Bring-Up Checklist

## Overview

This checklist guides you through bringing up the 23AB firmware on new hardware. It assumes you have received a board from the hardware team with schematic, pinmap, and BOM information.

## Prerequisites

### Software Requirements

- **nRF Connect SDK**: v2.x or later installed and configured
- **West Tool**: Installed and in PATH
- **Toolchain**: ARM GCC toolchain (installed with nRF Connect SDK)
- **Debug Tools**: J-Link software or compatible debug probe drivers
- **Terminal**: Serial terminal (screen, minicom, or PuTTY) or J-Link RTT Viewer

### Hardware Requirements

- **23AB Board**: nRF52840-based custom board
- **Debug Probe**: J-Link or compatible (for flashing and debugging)
- **USB Cable**: For debug probe connection
- **Power Supply**: 3.3V power source (or USB-powered via debug probe)

### Documentation Needed

- Board schematic (PDF)
- Pinmap spreadsheet or table
- BOM with key component part numbers
- Debug header pinout

## Phase 1: Hardware Verification (Day 1)

### Step 1.1: Review Documentation

- [ ] Obtain and review board schematic
- [ ] Create simplified pinmap table with the following:
  - RGB LED pins (R, G, B) - must be PWM-capable
  - BMI270 IMU pins (I2C SDA, SCL, INT)
  - PDM microphone pins (CLK, DATA)
  - Debug interface pins (SWDIO, SWCLK, GND, VDD)
  - UART/RTT logging interface (if separate from debug)
- [ ] Verify component part numbers:
  - MCU: nRF52840
  - IMU: BMI270 (confirm I2C address: 0x68 or 0x69)
  - Microphone: PDM-compatible model
- [ ] Identify power supply requirements and connections

### Step 1.2: Physical Inspection

- [ ] Inspect board for obvious defects (shorts, cold solder joints, missing components)
- [ ] Verify power supply voltage (3.3V nominal)
- [ ] Check debug header orientation and pinout
- [ ] Confirm LED, IMU, and microphone are populated

### Step 1.3: Initial Power-On

- [ ] Connect debug probe to board
- [ ] Apply power (via debug probe or external supply)
- [ ] Verify power LED (if present) illuminates
- [ ] Check current draw (should be <50mA idle for nRF52840)
- [ ] Use J-Link Commander to verify chip connection:
  ```bash
  JLinkExe
  > connect
  > device nRF52840_xxAA
  > speed 4000
  > halt
  > go
  ```

**Expected Result**: J-Link successfully connects to nRF52840 and reports chip ID.

**If Failed**: Check power supply, debug header connections, and SWDIO/SWCLK wiring.

## Phase 2: Board Configuration (Day 1-2)

### Step 2.1: Update Device Tree

- [ ] Open `firmware/boards/arm/23ab_nrf52840/23ab_nrf52840.dts`
- [ ] Update PWM pin assignments for RGB LED:
  ```dts
  &pwm0 {
      status = "okay";
      pinctrl-0 = <&pwm0_default>;
      pinctrl-names = "default";
  };

  &pinctrl {
      pwm0_default: pwm0_default {
          group1 {
              psels = <NRF_PSEL(PWM_OUT0, 0, X)>,  // Red LED pin
                      <NRF_PSEL(PWM_OUT1, 0, Y)>,  // Green LED pin
                      <NRF_PSEL(PWM_OUT2, 0, Z)>;  // Blue LED pin
          };
      };
  };
  ```
- [ ] Update I2C configuration for BMI270:
  ```dts
  &i2c0 {
      status = "okay";
      pinctrl-0 = <&i2c0_default>;
      pinctrl-names = "default";
      clock-frequency = <I2C_BITRATE_FAST>;

      bmi270@68 {
          compatible = "bosch,bmi270";
          reg = <0x68>;  // Or 0x69 depending on hardware
      };
  };

  &pinctrl {
      i2c0_default: i2c0_default {
          group1 {
              psels = <NRF_PSEL(TWIM_SDA, 0, A)>,
                      <NRF_PSEL(TWIM_SCL, 0, B)>;
          };
      };
  };
  ```
- [ ] Update PDM configuration for microphone:
  ```dts
  &pdm0 {
      status = "okay";
      pinctrl-0 = <&pdm0_default>;
      pinctrl-names = "default";
  };

  &pinctrl {
      pdm0_default: pdm0_default {
          group1 {
              psels = <NRF_PSEL(PDM_CLK, 0, C)>,
                      <NRF_PSEL(PDM_DIN, 0, D)>;
          };
      };
  };
  ```

### Step 2.2: Update Board Configuration

- [ ] Open `firmware/src/board/board_config.c`
- [ ] Update pin definitions to match hardware:
  ```c
  static const board_config_t board_cfg = {
      .led_r_pin = X,
      .led_g_pin = Y,
      .led_b_pin = Z,
      .imu_scl_pin = B,
      .imu_sda_pin = A,
      .imu_int_pin = E,
      .mic_clk_pin = C,
      .mic_data_pin = D,
      .use_rtt_log = true,
  };
  ```

### Step 2.3: Build Firmware

- [ ] Navigate to project root
- [ ] Build firmware:
  ```bash
  west build -b 23ab_nrf52840 firmware
  ```
- [ ] Verify build completes without errors
- [ ] Check binary size (should be <256KB for nRF52840)

**Expected Result**: Firmware builds successfully.

**If Failed**: Check for syntax errors in device tree or missing SDK components.

## Phase 3: Basic Bring-Up (Day 2-3)

### Step 3.1: Flash and Boot

- [ ] Flash firmware to board:
  ```bash
  west flash
  ```
- [ ] Connect RTT viewer:
  ```bash
  JLinkRTTClient
  ```
  Or use serial terminal if UART logging configured:
  ```bash
  screen /dev/ttyACM0 115200
  ```
- [ ] Reset board and observe boot log

**Expected Boot Log**:
```
[BOOT] 23AB firmware start
[BOOT] board init ok
[TEST] Starting board self-test...
[TEST] led pass
[TEST] imu pass (chip_id=0x24)
[TEST] mic pass
[TEST] Board self-test PASSED
[BOOT] app init ok
```

**If Boot Fails**: Check power supply, flash operation success, and RTT/UART configuration.

### Step 3.2: LED Validation

**Test Objective**: Verify RGB LED can be controlled via PWM.

- [ ] Observe self-test LED initialization
- [ ] Check for "[TEST] led pass" message
- [ ] Manually test LED colors (if test mode available):
  - Red: Full brightness on R channel
  - Green: Full brightness on G channel
  - Blue: Full brightness on B channel
  - White: All channels at full brightness

**Expected Result**: LED lights up in expected colors.

**Troubleshooting**:
- **No light**: Check PWM pin assignments, LED polarity, current-limiting resistors
- **Wrong colors**: Check RGB channel mapping in device tree
- **Dim light**: Check PWM duty cycle settings, power supply voltage

### Step 3.3: IMU Validation

**Test Objective**: Verify I2C communication with BMI270 and read chip ID.

- [ ] Check for "[TEST] imu pass (chip_id=0x24)" message
- [ ] Verify chip ID is 0x24 (BMI270 identifier)

**Expected Result**: IMU chip ID reads correctly.

**Troubleshooting**:
- **"[TEST] imu fail"**: I2C communication failure
  - Check I2C SDA/SCL pin assignments
  - Verify I2C pull-up resistors (typically 4.7kΩ)
  - Check BMI270 power supply (3.3V)
  - Verify I2C address (0x68 or 0x69)
  - Use logic analyzer or oscilloscope to verify I2C signals
- **Wrong chip ID**: Wrong sensor or incorrect I2C address
- **Timeout**: Check I2C clock frequency (should be 400kHz for fast mode)

### Step 3.4: Microphone Validation

**Test Objective**: Verify PDM peripheral initialization.

- [ ] Check for "[TEST] mic pass" message
- [ ] Verify PDM driver initializes without error

**Expected Result**: Microphone driver initializes successfully.

**Troubleshooting**:
- **"[TEST] mic fail"**: PDM initialization failure
  - Check PDM CLK/DATA pin assignments
  - Verify microphone power supply
  - Check microphone model supports PDM interface
  - Verify PDM clock frequency (typically 1-3 MHz)
  - Use oscilloscope to verify PDM clock signal

## Phase 4: Functional Testing (Day 3-5)

### Step 4.1: Motion Detection

**Test Objective**: Verify gyroscope data acquisition and rotation detection.

- [ ] Enable motion service debug logging (if available)
- [ ] Physically rotate board around Z-axis
- [ ] Observe gyroscope readings in logs
- [ ] Verify rotation angle integration

**Expected Behavior**: Gyroscope reports angular velocity, rotation angle accumulates.

**Troubleshooting**:
- **No gyro data**: Check IMU initialization, verify gyroscope range/ODR configuration
- **Noisy data**: Add low-pass filtering, check for mechanical vibration
- **Wrong axis**: Verify IMU orientation on board, check axis mapping

### Step 4.2: Double Tap Detection

**Test Objective**: Verify BMI270 tap detection feature.

- [ ] Enable tap detection in BMI270 driver
- [ ] Physically tap board twice in quick succession
- [ ] Observe "[EVENT] double tap detected" log (if implemented)

**Expected Behavior**: Double tap events trigger state machine wake-up.

**Troubleshooting**:
- **No tap detection**: Configure BMI270 tap detection registers, adjust sensitivity
- **False positives**: Increase tap threshold, adjust timing windows
- **Use button fallback**: Enable fake motion service for testing without IMU

### Step 4.3: Audio Capture

**Test Objective**: Verify PDM microphone captures audio data.

- [ ] Trigger recording state (via tap or button)
- [ ] Speak or play audio near microphone
- [ ] Observe audio frame logs
- [ ] Verify 8kHz sample rate, 16-bit mono format

**Expected Behavior**: Audio frames captured every 50ms, RMS values vary with audio level.

**Troubleshooting**:
- **No audio data**: Check PDM configuration, verify microphone power
- **Constant values**: Microphone not working, check CLK/DATA signals
- **Distorted audio**: Check PDM clock frequency, verify gain settings
- **Use fake mode**: Enable `CONFIG_PDM_MIC_FAKE_MODE` for testing without hardware

### Step 4.4: RMS Light Feedback

**Test Objective**: Verify LED brightness responds to audio RMS.

- [ ] Start recording
- [ ] Vary audio volume (speak louder/softer)
- [ ] Observe LED brightness changes

**Expected Behavior**: LED brightness increases with louder audio, decreases with quieter audio.

**Troubleshooting**:
- **No brightness change**: Check RMS calculation, verify light service integration
- **Inverted response**: Check RMS-to-brightness mapping
- **Too sensitive/insensitive**: Adjust RMS scaling factors in `rms_service.c`

## Phase 5: Integration Testing (Day 5-7)

### Step 5.1: Full State Machine Flow

**Test Objective**: Verify complete interaction flow from idle to export.

- [ ] Start from idle state (LED off or breathing)
- [ ] Trigger double tap (or button press)
- [ ] Observe white flash (50ms)
- [ ] Rotate board ≥45° within 2 seconds
- [ ] Observe recording start
- [ ] Speak/play audio for 10 seconds
- [ ] Observe LED brightness following audio
- [ ] Observe finish fade-out (2 seconds)
- [ ] Check export logs for RMS sequence and audio summary

**Expected Log Sequence**:
```
[STATE] idle
[EVENT] double tap detected
[STATE] confirm_window
[LIGHT] flash white 50ms
[MOTION] angle=47.3 deg
[STATE] recording
[AUDIO] recording started
[RMS] 0.12 -> brightness=45
[RMS] 0.34 -> brightness=120
...
[AUDIO] recording stopped (10000ms, 160000 bytes)
[STATE] finishing
[LIGHT] fade out
[STATE] export
[EXPORT] RMS sequence: [0.12, 0.34, ...]
[EXPORT] Audio: 160000 bytes, 10000ms
[STATE] idle
```

**Troubleshooting**:
- **Stuck in state**: Check timeout logic, verify state transition conditions
- **Skipped states**: Check event detection, verify state machine logic
- **No export data**: Check export service initialization, verify buffer management

### Step 5.2: Stress Testing

- [ ] Run 10 consecutive recording cycles
- [ ] Verify no memory leaks or buffer overflows
- [ ] Check for consistent behavior across cycles
- [ ] Monitor current consumption during operation

### Step 5.3: Edge Cases

- [ ] Test rotation timeout (no rotation within 2 seconds)
- [ ] Test reverse rotation (should reject)
- [ ] Test insufficient rotation (<45°)
- [ ] Test silent recording (no audio input)
- [ ] Test maximum volume audio

## Phase 6: Optimization (Day 7+)

### Step 6.1: Parameter Tuning

- [ ] Adjust rotation threshold (currently 45°)
- [ ] Tune RMS smoothing factor (currently 0.7)
- [ ] Optimize LED brightness mapping
- [ ] Adjust fade-out timing

### Step 6.2: Performance Validation

- [ ] Measure current consumption in each state
- [ ] Verify CPU utilization is reasonable
- [ ] Check for timing jitter in 10ms main loop
- [ ] Profile critical code paths if needed

### Step 6.3: Documentation

- [ ] Document final pinmap configuration
- [ ] Record any hardware issues or workarounds
- [ ] Update README with board-specific notes
- [ ] Create test report with validation results

## Common Issues and Solutions

### Issue: J-Link Cannot Connect

**Symptoms**: J-Link reports "Cannot connect to target"

**Solutions**:
- Check debug probe USB connection
- Verify SWDIO/SWCLK/GND connections
- Check target power supply (3.3V)
- Try lower SWD speed (1000 kHz instead of 4000 kHz)
- Check for shorts on debug lines
- Verify nRF52840 is not in sleep mode (may need power cycle)

### Issue: Build Fails with "Unknown Board"

**Symptoms**: `west build` reports board not found

**Solutions**:
- Verify board files exist in `firmware/boards/arm/23ab_nrf52840/`
- Check `BOARD_ROOT` environment variable
- Ensure `Kconfig.board` and `Kconfig.defconfig` are present
- Try absolute path: `west build -b 23ab_nrf52840 /path/to/firmware`

### Issue: No RTT Output

**Symptoms**: RTT viewer shows no data

**Solutions**:
- Verify `CONFIG_LOG=y` in `prj.conf`
- Check RTT is enabled in Kconfig
- Try UART logging instead (configure UART pins in device tree)
- Ensure J-Link is connected and firmware is running
- Try `JLinkRTTLogger` instead of `JLinkRTTClient`

### Issue: LED Not Working

**Symptoms**: Self-test reports LED pass but no visible light

**Solutions**:
- Check LED polarity (common anode vs common cathode)
- Verify PWM duty cycle (may need inversion)
- Check current-limiting resistors (should be 100-330Ω)
- Measure PWM signals with oscilloscope
- Test with maximum brightness (255)
- Check power supply can provide sufficient current

### Issue: I2C Communication Fails

**Symptoms**: IMU chip ID read fails

**Solutions**:
- Verify I2C pull-up resistors (4.7kΩ typical)
- Check I2C address (try both 0x68 and 0x69)
- Reduce I2C clock frequency (try 100kHz standard mode)
- Check for I2C bus conflicts (other devices on same bus)
- Verify BMI270 power supply and ground
- Use logic analyzer to debug I2C transactions

### Issue: PDM Microphone Silent

**Symptoms**: Audio frames contain only zeros or constant values

**Solutions**:
- Verify microphone power supply (typically 3.3V)
- Check PDM clock frequency (1-3 MHz typical)
- Verify CLK/DATA pin assignments
- Check microphone orientation (some have specific mounting)
- Measure PDM signals with oscilloscope
- Try different PDM clock frequency
- Verify microphone model is PDM-compatible (not analog or I2S)

## Next Steps After Bring-Up

Once basic bring-up is complete and all self-tests pass:

1. **Characterization**: Measure and document actual performance metrics
2. **Calibration**: Tune thresholds and parameters for optimal user experience
3. **Reliability Testing**: Extended operation testing (hours/days)
4. **Power Optimization**: Implement sleep modes and power management
5. **BLE Integration**: Add wireless connectivity (future feature)
6. **Production Readiness**: Add manufacturing test modes, version reporting

## References

- [nRF52840 Product Specification](https://infocenter.nordicsemi.com/pdf/nRF52840_PS_v1.7.pdf)
- [BMI270 Datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmi270-ds000.pdf)
- [nRF Connect SDK Documentation](https://developer.nordicsemi.com/nRF_Connect_SDK/doc/latest/nrf/index.html)
- [Zephyr RTOS Documentation](https://docs.zephyrproject.org/)
- Firmware Design Spec: `docs/superpowers/specs/2026-03-17-23ab-device-firmware-mvp-design.md`
- Implementation Plan: `docs/superpowers/plans/2026-03-17-23ab-firmware-system-mvp-plan.md`

# 23AB Firmware

Smart bead firmware for Nordic nRF52840 using nRF Connect SDK (Zephyr RTOS).

## Hardware

- MCU: Nordic nRF52840
- Sensors: IMU (I2C/SPI), Microphone (PDM)
- Actuators: RGB LED (PWM)
- Connectivity: BLE

## Build

```bash
# From project root
west build -b nrf52840dk_nrf52840 firmware
```

## Flash

```bash
west flash
```

## Test

The firmware includes three unit test suites that can be run on the host (native_sim):

```bash
# Test RMS service
west build -b native_sim firmware/tests/unit/rms_service -t run

# Test motion service
west build -b native_sim firmware/tests/unit/motion_service -t run

# Test app state machine
west build -b native_sim firmware/tests/unit/app_state_machine -t run
```

Note: These tests validate the core algorithms and state machine logic without requiring hardware.

## Day 1 Board Bring-Up

### Hardware Requirements

Before running the self-test, ensure the following hardware is connected:

- **nRF52840 Development Kit** - Main MCU board
- **BMI270 IMU** - Connected via I2C (SDA/SCL pins as per board config)
- **PDM Microphone** - Connected to PDM CLK/DATA pins
- **RGB LED** - Connected to PWM-capable GPIO pins (R/G/B channels)
- **Debug Probe** - J-Link or compatible for flashing and RTT logging

### Board Validation Procedure

1. **Flash the firmware**:
   ```bash
   west build -b nrf52840dk_nrf52840 firmware
   west flash
   ```

2. **Connect RTT or UART console** to view logs:
   ```bash
   # Using J-Link RTT
   JLinkRTTClient

   # Or using UART (if configured)
   screen /dev/ttyACM0 115200
   ```

3. **Observe self-test output**:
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

### Expected Self-Test Results

The board self-test validates three critical hardware components:

| Component | Test | Pass Criteria |
|-----------|------|---------------|
| **LED** | PWM initialization | Driver initializes without error |
| **IMU** | I2C communication + chip ID | Reads chip ID 0x24 (BMI270) |
| **Microphone** | PDM initialization | Driver initializes without error |

### Troubleshooting

#### LED Test Fails
- **Symptom**: No "[TEST] led pass" message
- **Possible Causes**:
  - PWM peripheral not configured in device tree
  - GPIO pins not properly assigned
  - Hardware connection issue
- **Debug Steps**:
  1. Check device tree PWM configuration
  2. Verify LED connections to correct GPIO pins
  3. Test PWM output with oscilloscope

#### IMU Test Fails
- **Symptom**: "[TEST] imu fail" message
- **Possible Causes**:
  - I2C bus not configured or wrong pins
  - BMI270 not powered or not connected
  - Wrong I2C address (should be 0x68 or 0x69)
  - Incorrect chip (not BMI270)
- **Debug Steps**:
  1. Verify I2C bus configuration in device tree
  2. Check I2C pull-up resistors (typically 4.7kΩ)
  3. Use I2C scanner to detect device address
  4. Verify chip ID reads 0x24 (BMI270 identifier)
  5. Check power supply to IMU (typically 3.3V)

#### Microphone Test Fails
- **Symptom**: "[TEST] mic fail" message
- **Possible Causes**:
  - PDM peripheral not configured
  - Microphone not powered
  - CLK/DATA pins incorrect
- **Debug Steps**:
  1. Check device tree PDM configuration
  2. Verify microphone power supply
  3. Test PDM clock signal with oscilloscope
  4. Confirm microphone model supports PDM interface

#### Self-Test Passes But No Functionality
- The self-test only validates initialization, not full operation
- Check application state machine logs for runtime errors
- Verify sensor data is being read correctly
- Test LED color changes manually

### Fake Mode Testing

For development without hardware, enable fake mode in `prj.conf`:

```
CONFIG_PDM_MIC_FAKE_MODE=y
```

This allows testing the firmware logic without physical sensors. The self-test will pass with simulated hardware.

## Expected Boot Log

On successful initialization with all hardware present, the device should output:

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

If hardware is missing or misconfigured:

```
[BOOT] 23AB firmware start
[BOOT] board init ok
[TEST] Starting board self-test...
[TEST] led pass
[TEST] imu fail (cannot read chip_id)
[TEST] mic fail (init failed)
[TEST] Board self-test FAILED (see errors above)
[BOOT] Self-test failed, continuing for debug...
[BOOT] app init ok
```

The main loop runs at 10ms intervals, ticking the application state machine and light service.

## Architecture

- `src/main.c` - Application entry point and main loop
- `board/` - Board-specific configuration
- `drivers/` - Hardware driver abstractions
  - `drv_log` - Logging driver
  - `drv_led_pwm` - RGB LED PWM driver
  - `drv_bmi270` - IMU driver
  - `drv_pdm_mic` - PDM microphone driver (8 kHz, 16-bit mono)
- `app/` - Application state machine
- `services/` - Service modules
  - `light_service` - LED lighting modes and effects
  - `rms_service` - RMS calculation for audio feedback
  - `motion_service` - Motion detection and gesture recognition
  - `audio_service` - Audio recording with frame buffering

## Audio Service

The audio service provides audio recording capabilities with the following features:

- **Sample Rate**: 8 kHz
- **Format**: 16-bit mono PCM
- **Frame Size**: 400 samples (50 ms per frame)
- **Max Duration**: 10 seconds (200 frames)
- **Buffering**: Double-buffer for continuous capture

### Audio API

```c
bool audio_service_init(void);           // Initialize audio service
bool audio_start_recording(void);        // Start recording
void audio_stop_recording(void);         // Stop recording
bool audio_has_new_frame(void);          // Check if new frame available
bool audio_get_frame(int16_t **pcm, uint16_t *samples);  // Get frame data
bool audio_is_recording(void);           // Check recording state
uint32_t audio_get_duration_ms(void);    // Get recording duration
```

### Behavior

- Recording automatically stops after 10 seconds
- Frames are delivered every 50 ms during recording
- Double-buffering prevents data loss during frame processing
- Supports fake mode for testing without hardware (CONFIG_PDM_MIC_FAKE_MODE)

## PDM Microphone Driver

The PDM microphone driver provides low-level audio capture:

- **Interface**: Zephyr PDM API (hardware) or fake timer (testing)
- **Configuration**: 8 kHz, 16-bit mono, 400 samples per frame
- **Buffering**: Double-buffer (2 x 400 samples)

### Fake Mode

When `CONFIG_PDM_MIC_FAKE_MODE` is defined, the driver generates test patterns instead of capturing real audio. This allows testing the audio pipeline without hardware.

### Future Hardware Integration

The driver includes TODO comments for integrating real PDM hardware:
- Device tree binding for PDM peripheral
- PDM stream configuration
- Interrupt-driven buffer management

## Known Limitations and TODOs

### Hardware Integration
- **BMI270 I2C/SPI**: Currently uses fake implementation. Real I2C/SPI integration required when hardware is available.
- **PDM Microphone**: Fake mode enabled by default. Real PDM peripheral integration needed.
- **Pinmap**: Current board configuration uses placeholder pins. Update `firmware/boards/arm/23ab_nrf52840/23ab_nrf52840.dts` with actual hardware pinout.

### Firmware Features
- **BLE/GATT**: Not implemented in MVP. Audio data currently exported via RTT/UART logs only.
- **ADPCM Compression**: Not implemented. Audio stored as raw 16-bit PCM.
- **Power Management**: Basic implementation only. Production-level low-power optimization needed.
- **OTA/DFU**: Not implemented in MVP.

### Testing
- **Hardware Validation**: Self-test validates initialization only, not full sensor operation.
- **Integration Testing**: Limited to manual testing on hardware. Automated integration tests needed.

### Build System Notes
- This firmware requires nRF Connect SDK v2.x or later
- `west build` commands cannot be tested in the current environment (requires full SDK installation)
- Flash commands require J-Link or compatible debug probe

## File Structure

```
firmware/
├── CMakeLists.txt              # Main build configuration
├── prj.conf                    # Kconfig options
├── README.md                   # This file
├── boards/
│   └── arm/
│       └── 23ab_nrf52840/      # Custom board definition
├── src/
│   ├── main.c                  # Application entry point
│   ├── board/                  # Board configuration
│   │   ├── board_config.h
│   │   └── board_config.c
│   ├── drivers/                # Hardware drivers
│   │   ├── drv_log.{h,c}
│   │   ├── drv_led_pwm.{h,c}
│   │   ├── drv_bmi270.{h,c}
│   │   └── drv_pdm_mic.{h,c}
│   ├── services/               # Service layer
│   │   ├── light_service.{h,c}
│   │   ├── rms_service.{h,c}
│   │   ├── motion_service.{h,c}
│   │   ├── audio_service.{h,c}
│   │   └── export_service.{h,c}
│   └── app/                    # Application logic
│       ├── app_state_machine.{h,c}
│       └── board_self_test.{h,c}
└── tests/
    └── unit/                   # Host-side unit tests
        ├── rms_service/
        ├── motion_service/
        └── app_state_machine/
```

#!/usr/bin/env python3
"""Static documentation consistency checks for the 23AB_02 nRF54L15 board."""

from pathlib import Path
import sys


ROOT = Path(__file__).resolve().parents[3]
FIRMWARE_README = ROOT / "firmware/README.md"
PROJECT_STATUS = ROOT / "README_PROJECT_STATUS.md"
MODULES = ROOT / "README_MODULES.md"
HIL_README = ROOT / "firmware/tests/hil/README.md"


def fail(message: str) -> None:
    print(f"FAIL: {message}", file=sys.stderr)
    sys.exit(1)


def forbid(path: Path, needle: str, reason: str) -> None:
    text = path.read_text()
    if needle in text:
        fail(f"{path.relative_to(ROOT)} still contains {needle!r}: {reason}")


def require(path: Path, needle: str, reason: str) -> None:
    text = path.read_text()
    if needle not in text:
        fail(f"{path.relative_to(ROOT)} is missing {needle!r}: {reason}")


def main() -> None:
    if not HIL_README.exists():
        fail("firmware/tests/hil/README.md must exist to document real-device bring-up flow")

    require(FIRMWARE_README, "nRF54L15", "firmware README should describe the current board family")
    require(FIRMWARE_README, "RTT", "firmware README should document RTT-based bring-up")
    require(FIRMWARE_README, "BMI1720", "firmware README should describe the current IMU")

    forbid(FIRMWARE_README, "nrf52840dk_nrf52840", "bring-up instructions should not point at the old board")
    forbid(FIRMWARE_README, "BMI270", "the current hardware uses BMI1720")
    forbid(FIRMWARE_README, "0x24", "old BMI270 chip-id guidance should not remain in bring-up docs")
    forbid(FIRMWARE_README, "RGB LED (PWM)", "23AB_02 V2 uses a single-wire digital LED on P1.12")
    forbid(FIRMWARE_README, "Self-test failed, continuing for debug", "current firmware enters safe mode on self-test failure")
    forbid(FIRMWARE_README, "BLE/GATT: Not implemented in MVP", "BLE is now compiled into the main firmware")

    require(PROJECT_STATUS, "./build.sh --pristine", "status doc should point at the current build verification path")
    forbid(PROJECT_STATUS, "2.74%", "old build-size numbers should not remain after current build verification")
    forbid(PROJECT_STATUS, "6.45%", "old RAM numbers should not remain after current build verification")
    forbid(PROJECT_STATUS, "96%", "overall completion should not be overstated while hardware gaps remain")
    forbid(PROJECT_STATUS, "取消注释蓝牙配置", "BLE is already enabled in prj.conf")
    forbid(PROJECT_STATUS, "取消注释BLE代码", "main.c already builds BLE paths conditionally")
    forbid(PROJECT_STATUS, "取消注释BLE源文件", "CMakeLists already includes BLE sources when enabled")
    forbid(PROJECT_STATUS, "交付完成", "status doc should reflect remaining hardware-validation gaps")

    require(MODULES, "BLE 默认启用", "module doc should reflect current BLE configuration")
    require(MODULES, "寄存器映射和换算公式待 LP6248 数据手册确认", "module doc should state the fuel-gauge verification gap")
    forbid(MODULES, "代码完成，⏳ 待配置", "BLE should not be described as pending manual enablement")
    forbid(MODULES, "✅ 完全集成", "fuel gauge should not be described as fully validated")
    forbid(MODULES, "蓝牙（已注释）", "prj.conf no longer comments out BLE")

    print("PASS: 23AB docs match the current nRF54L15 board and bring-up reality")


if __name__ == "__main__":
    main()

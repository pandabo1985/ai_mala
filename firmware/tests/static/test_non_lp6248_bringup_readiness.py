#!/usr/bin/env python3
"""Static readiness checks for non-LP6248 real-device bring-up."""

from pathlib import Path
import sys


ROOT = Path(__file__).resolve().parents[3]


def fail(message: str) -> None:
    print(f"FAIL: {message}", file=sys.stderr)
    sys.exit(1)


def read(path: str) -> str:
    return (ROOT / path).read_text()


def require(path: str, needle: str, reason: str) -> None:
    text = read(path)
    if needle not in text:
        fail(f"{path} is missing {needle!r}: {reason}")


def forbid(path: str, needle: str, reason: str) -> None:
    text = read(path)
    if needle in text:
        fail(f"{path} still contains {needle!r}: {reason}")


def main() -> None:
    require(
        "firmware/Kconfig",
        "config BRINGUP_STRICT_BOOT",
        "bring-up must default to non-blocking boot with an opt-in strict mode",
    )
    require(
        "firmware/src/main.c",
        "CONFIG_BRINGUP_STRICT_BOOT",
        "main boot failure handling must be gated by the strict-mode Kconfig",
    )
    require(
        "firmware/src/main.c",
        "continuing for bring-up",
        "non-strict bring-up must log and continue after non-critical init failures",
    )

    self_test = read("firmware/src/app/board_self_test.c")
    for needle in [
        "led_init()",
        "imu_init()",
        "mic_init()",
        "nfc_init()",
        "charger_init()",
        "wireless_charger_init()",
    ]:
        if needle not in self_test:
            fail(f"board self-test must probe non-LP6248 module via {needle}")
    if "LP6248" not in self_test or "non-fatal" not in self_test:
        fail("LP6248 must remain a documented non-fatal probe in this readiness pass")

    active_paths = [
        "firmware/src/app/board_self_test.h",
        "firmware/src/services/motion_service.h",
        "firmware/tests/unit/motion_service/CMakeLists.txt",
        "firmware/tests/unit/motion_service/prj.conf",
        "firmware/tests/unit/motion_service/src/test_motion_service.c",
        "firmware/tests/unit/app_state_machine/CMakeLists.txt",
        "firmware/tests/unit/app_state_machine/prj.conf",
    ]
    stale_needles = [
        "BMI270",
        "drv_bmi270",
        "CONFIG_BMI270",
        "drv_led_pwm",
        "LED PWM",
    ]
    for path in active_paths:
        for needle in stale_needles:
            forbid(path, needle, "active bring-up code/tests must not reference old hardware")

    print("PASS: non-LP6248 modules meet static bring-up readiness rules")


if __name__ == "__main__":
    main()

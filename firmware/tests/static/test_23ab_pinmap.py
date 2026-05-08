#!/usr/bin/env python3
"""Static pin-map checks for the 23AB_02 nRF54L15 board."""

from pathlib import Path
import re
import sys


ROOT = Path(__file__).resolve().parents[3]
DTS = ROOT / "firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15_nrf54l15_cpuapp.dts"
DEFCONFIG = ROOT / "firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15_nrf54l15_cpuapp_defconfig"
BOARD_CONFIG = ROOT / "firmware/src/board/board_config.c"


def fail(message: str) -> None:
    print(f"FAIL: {message}", file=sys.stderr)
    sys.exit(1)


def block_named(text: str, label: str) -> str:
    match = re.search(rf"{re.escape(label)}\s*\{{(?P<body>.*?)\n\s*\}};", text, re.S)
    if not match:
        fail(f"missing DTS block: {label}")
    return match.group("body")


def main() -> None:
    dts = DTS.read_text()
    defconfig = DEFCONFIG.read_text()
    board_config = BOARD_CONFIG.read_text()

    led_block = block_named(dts, "rgb_led: led-strip")
    if "gpios = <&gpio1 12 GPIO_ACTIVE_HIGH>;" not in led_block:
        fail("LED DIN must be mapped to P1.12 as gpio1 pin 12")

    gpio1_block = block_named(dts, "&gpio1")
    if 'status = "okay";' not in gpio1_block:
        fail("gpio1 must be enabled because LED DIN is on P1.12")

    gpiote20_block = block_named(dts, "&gpiote20")
    if 'status = "okay";' not in gpiote20_block:
        fail("gpiote20 must be enabled because gpio1 uses it on nRF54L15")

    if "NRF_PSEL(UART_RX, 1, 12)" in dts or "NRF_PSEL(UART_TX, 1, 12)" in dts:
        fail("UART must not claim P1.12 because 23AB_02 uses it for LED DIN")

    if ".led_din_pin = 12" not in board_config or "P1.12" not in board_config:
        fail("board_config LED metadata must describe P1.12, not the old P0.xx placeholder")

    required_rtt_options = [
        "CONFIG_CONSOLE=y",
        "CONFIG_USE_SEGGER_RTT=y",
        "CONFIG_RTT_CONSOLE=y",
        "CONFIG_LOG_BACKEND_RTT=y",
    ]
    for option in required_rtt_options:
        if option not in defconfig:
            fail(f"missing RTT logging option in board defconfig: {option}")

    forbidden_uart_options = [
        "CONFIG_SERIAL=y",
        "CONFIG_UART_CONSOLE=y",
        "CONFIG_LOG_BACKEND_UART=y",
    ]
    for option in forbidden_uart_options:
        if option in defconfig:
            fail(f"board defconfig must not re-enable UART logging: {option}")

    if ".use_rtt_log = true" not in board_config:
        fail("board_config must advertise RTT logging after UART is removed")

    if "BUILD_ASSERT(IS_ENABLED(CONFIG_LOG_BACKEND_RTT)" not in board_config:
        fail("board_config must fail the build if RTT logging is not actually enabled")

    print("PASS: 23AB_02 nRF54L15 pin map matches reviewed LED constraints")


if __name__ == "__main__":
    main()

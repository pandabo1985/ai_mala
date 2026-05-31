#!/usr/bin/env python3
"""Validate the startup LED probe uses a timing-safe WS2812 bit-bang path."""

from pathlib import Path
import re
import sys


ROOT = Path(__file__).resolve().parents[3]
MAIN_C = ROOT / "firmware" / "src" / "main.c"


def fail(message: str) -> None:
    print(f"FAIL: {message}", file=sys.stderr)
    sys.exit(1)


def function_body(source: str, name: str) -> str:
    match = re.search(
        rf"static .*? {re.escape(name)}\([^\)]*\)\s*\{{(?P<body>.*?)\n\}}",
        source,
        re.S,
    )
    if not match:
        fail(f"main.c must define {name}()")
    return match.group("body")


def main() -> None:
    source = MAIN_C.read_text()

    wait_cycles = function_body(source, "led_probe_wait_cycles")
    if "SystemCoreClock" in wait_cycles:
        fail("led_probe_wait_cycles() must wait on precomputed cycles only")

    send_bit = function_body(source, "led_probe_send_bit")
    if "OUTSET" not in send_bit or "OUTCLR" not in send_bit:
        fail("led_probe_send_bit() must drive GPIO with direct OUTSET/OUTCLR writes")
    if "nrf_gpio_pin_port_decode" in send_bit:
        fail("led_probe_send_bit() must not decode GPIO ports per bit")

    send_byte = function_body(source, "led_probe_send_byte")
    if "nrf_gpio_pin_port_decode" in send_byte:
        fail("led_probe_send_byte() must not decode GPIO ports per byte")

    if "led_probe_t0h_cycles" not in source or "led_probe_t0l_cycles" not in source:
        fail("main.c must precompute WS2812 cycle counts")

    print("PASS: LED probe bit-bang path is timing-safe")


if __name__ == "__main__":
    main()

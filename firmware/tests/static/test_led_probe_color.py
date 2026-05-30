#!/usr/bin/env python3
"""Validate the bring-up LED probe emits green in GRB order."""

from pathlib import Path
import re
import sys


ROOT = Path(__file__).resolve().parents[3]
MAIN_C = ROOT / "firmware" / "src" / "main.c"


def fail(message: str) -> None:
    print(f"FAIL: {message}", file=sys.stderr)
    sys.exit(1)


def main() -> None:
    source = MAIN_C.read_text()
    match = re.search(
        r"static void led_probe_send_green\(uint32_t pin\)\s*\{(?P<body>.*?)\n\}",
        source,
        re.S,
    )
    if not match:
        fail("main.c must define led_probe_send_green() for the startup probe")

    calls = re.findall(r"led_probe_send_byte\(pin,\s*(\d+)U?\)", match.group("body"))
    if calls != ["255", "0", "0"]:
        fail("LED probe must send GRB green bytes: 255, 0, 0")

    if "led_probe_send_green(led_probe_pins[i]);" not in source:
        fail("led_probe_run() must call led_probe_send_green()")

    print("PASS: LED probe color is green")


if __name__ == "__main__":
    main()

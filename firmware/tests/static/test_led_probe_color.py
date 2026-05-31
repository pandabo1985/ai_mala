#!/usr/bin/env python3
"""Validate the bring-up LED probe emits an off frame in GRB order."""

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
        r"static void led_probe_send_off\([^\)]*\)\s*\{(?P<body>.*?)\n\}",
        source,
        re.S,
    )
    if not match:
        fail("main.c must define led_probe_send_off() for the startup probe")

    calls = re.findall(r"led_probe_send_byte\([^,]+,\s*(\d+)U?\)", match.group("body"))
    if calls != ["0", "0", "0"]:
        fail("LED probe must send an off GRB frame: 0, 0, 0")

    if "led_probe_send_off(&led_probe_targets[i]);" not in source:
        fail("led_probe_run() must call led_probe_send_off()")

    print("PASS: LED probe color is off")


if __name__ == "__main__":
    main()

# Repository Guidelines

## Project Structure & Module Organization

This repository contains ARCH BEAD / 23AB Zephyr firmware. Firmware lives in `firmware/`: `src/main.c` is the entry point, `src/board/` holds board metadata, `src/drivers/` wraps peripherals, `src/services/` contains runtime services, and `src/app/` contains application state logic. Custom board files are in `firmware/boards/arm/cb23_nrf54l15/`. Unit tests live under `firmware/tests/unit/<module>/`; static checks live in `firmware/tests/static/`. Project docs are in `docs/`, source PDFs in `sources/pdfs/`, and generated output in ignored `build/`.

## Build, Test, and Development Commands

- `./build.sh`: builds nRF54L15 firmware for `cb23_nrf54l15/nrf54l15/cpuapp`.
- `./build.sh --pristine`: clean rebuild after Kconfig, DTS, or board changes.
- `west build -b cb23_nrf54l15/nrf54l15/cpuapp firmware -v`: verbose build for debugging.
- `west flash`: flashes the latest build to connected hardware.
- `JLinkRTTViewer`: inspects RTT boot and runtime logs.
- `west build -b native_sim firmware/tests/unit/rms_service -t run`: runs a host simulator suite; swap in `motion_service` or `app_state_machine`.
- `python3 firmware/tests/static/test_23ab_pinmap.py`: validates nRF54L15 pin-map constraints.

## Coding Style & Naming Conventions

Use Zephyr C conventions with 4-space indentation, K&R braces, and concise comments for non-obvious hardware or state logic. Keep SPDX headers on C, header, CMake, Kconfig, DTS, and YAML files where applicable. Name files by module, for example `drv_fuel_gauge.c`, with public headers beside implementations. Prefer `snake_case` functions and module-prefixed APIs (`rms_`, `motion_`, `ble_`, `drv_`). Gate optional code with `CONFIG_*` symbols and keep device-specific values in DTS, defconfig, or `board_config`.

## Testing Guidelines

Use Zephyr ztest for unit tests. Place tests in `firmware/tests/unit/<module>/src/test_<module>.c` and name cases `test_<behavior>`. Add simulator tests for service and app logic that does not require hardware, and static Python checks for pin assignments, logging backends, or DTS regressions. Before submitting, run the affected unit suite, static pin-map check, and `./build.sh --pristine` when configuration or board files changed.

## Commit & Pull Request Guidelines

Recent history uses concise conventional-style commits such as `fix: correct cb23 LED pinmap and RTT logging` and scoped docs commits. Follow `type(scope): summary` when a scope helps; common types are `fix`, `docs`, `test`, and `firmware`. PRs should explain hardware or behavior impact, list verification commands, link related docs or issues, and include logs or screenshots for build, flash, RTT, or documentation changes.

## Security & Configuration Tips

Do not commit build artifacts, local worktrees, `.west/`, logs, or vendor toolchain paths. Keep Zephyr paths in your shell environment or `build.sh`, and document hardware assumptions in `docs/` when pin maps, power rails, or peripheral modes change.

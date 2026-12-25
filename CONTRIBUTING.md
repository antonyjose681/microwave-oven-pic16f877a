# Contributing to Microwave Oven Controller (PIC16F877A)

Thank you for your interest in contributing! Please follow these guidelines to keep the embedded firmware clean, deterministic, and portable across Microchip XC8 and the host verification harness.

## Coding Standards

- **Language:** Strict ISO C99 (`-std=c99`) compatible with Microchip XC8 (v2.30+) and host GCC/Clang.
- **Zero Warnings:** All host builds must compile cleanly under `-Wall -Wextra -Werror -Wpedantic`.
- **Hardware Safety:**
  - Never use unmasked writes to shared `PORTD` / `TRISD` registers (`RD4`–`RD7` = CLCD, `RD0`–`RD3` = Matrix Keypad).
  - Always use deterministic `__delay_us()` / `__delay_ms()` delays instead of empty busy-wait loops that `-O2` may eliminate.
  - Keep all ISR-shared variables `volatile` and access multi-step time updates through the `TMR2IE`-masked helpers in `src/app/main.c`.
  - Keep foreground screen handlers non-blocking whenever door-safety polling is active.

## Local Verification

Before opening a pull request, run the full host verification suite and interactive simulator build:

```bash
make clean
make test
make sim
```

If you have Microchip XC8 installed, also verify the target PIC16F877A Intel HEX build:

```bash
make hex
```

## Pull Request Workflow

1. Fork the repository and create a descriptive feature or bug-fix branch (`git checkout -b fix/my-change`).
2. Add or update unit tests in `tests/test_microwave.c` covering your change.
3. Update `CHANGELOG.md` and `docs/` when behavior or pin mappings change.
4. Submit a pull request referencing any related issue.

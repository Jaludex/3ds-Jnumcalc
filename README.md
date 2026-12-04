<div align="center">

# 3ds-Jnumcalc

**Scientific calculator, interactive Desmos-style grapher, and numerical methods suite for Nintendo 3DS.**

[![CI](https://github.com/Jaludex/3ds-Jnumcalc/actions/workflows/ci.yml/badge.svg)](https://github.com/Jaludex/3ds-Jnumcalc/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

[Español](README.es.md)

</div>

## Overview

`3ds-Jnumcalc` is a Nintendo 3DS homebrew application written in C++20 and `citro2d` designed to put university-level numerical methods into practice on dual-screen hardware:

- **Scientific calculator:** classic school-style calculator with touch keypad and expression history.
- **Interactive grapher:** Desmos-inspired 2D plotting on the top screen (`400x240`) with touch pan/zoom and live parameter sliders on the bottom screen (`320x240`).
- **Numerical methods:** root finding, interpolation, numerical integration, linear systems, and ODE solvers built on a portable, host-tested `double`-precision C++20 core.

## Requirements

- **Host unit tests (Linux):** CMake `>= 3.21` and a C++20 compiler (`g++` or `clang++`).
- **Nintendo 3DS build:** [devkitPro](https://devkitpro.org/) with `3ds-dev` (`devkitARM`, `libctru`, `citro2d`, `citro3d`, `3ds-pkg-config`, and `/opt/devkitpro/cmake/3DS.cmake`), with `DEVKITPRO` set in your environment.

## Building & Testing

### Host unit tests

```bash
cmake --preset host
cmake --build --preset host
ctest --preset host
```

If `libasan` and `libubsan` are installed, you can also run the sanitizer preset (`host-san`).

### Nintendo 3DS (`.3dsx`)

```bash
cmake --preset 3ds
cmake --build --preset 3ds
```

The output binary is generated at `build-3ds/3ds-Jnumcalc.3dsx`. Copy it to `/3ds/3ds-Jnumcalc/` on your SD card and launch it via the Homebrew Launcher (or run it in an emulator such as Azahar / Citra).

## Project Layout

- `src/core/` — Portable C++20 numeric engine (`double` precision, `-fno-exceptions -fno-rtti`, zero 3DS dependencies).
- `src/3ds/` — Nintendo 3DS frontend using `libctru` and `citro2d`.
- `tests/` — Host unit tests driven by CTest.

## License

Licensed under the [MIT License](LICENSE).

Built with [libctru](https://github.com/devkitPro/libctru), [citro2d](https://github.com/devkitPro/citro2d), and [citro3d](https://github.com/devkitPro/citro3d) (zlib license).

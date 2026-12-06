<div align="center">

# 3ds-J's Numeric Calculator

**Scientific calculator, interactive Desmos-style grapher, and numerical methods suite for Nintendo 3DS.**

[![CI](https://github.com/Jaludex/3ds-Jnumcalc/actions/workflows/ci.yml/badge.svg)](https://github.com/Jaludex/3ds-Jnumcalc/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

[Español](README.es.md)

</div>

## Overview

`3ds-Jnumcalc` is a Nintendo 3DS homebrew application written in C++20 and `citro2d` for scientific calculation, interactive graphing, and numerical methods on dual-screen hardware:

- **Scientific Calculator (`CALC`):** 7x5 touch keypad with `2nd` layer, `logb(base, x)`, `Ans`, `RAD/DEG` angle modes, scrollable history, and one-tap `S<=>D` exact fraction/decimal toggle.
- **Interactive Grapher (`GRAPH`):** Desmos-inspired 2D plotting on the top screen (`400x240`) with up to 4 simultaneous functions (`f1..f4`), live `a`/`b`/`c` sliders, touch/Circle Pad pan & zoom, discontinuity detection, and `Trace` cursor.
- **Numerical Methods Suite (`NUM`):**
  - **Roots:** Bisection, Fixed-Point, Newton-Raphson, Secant (iteration table + graph overlay).
  - **Interpolation & Curve Fitting:** Lagrange, Newton divided differences, natural cubic splines, and polynomial least squares (`R^2`, `RMSE`).
  - **Differentiation & Integration:** Trapezoidal, Simpson 1/3 & 3/8, Romberg, and Gauss-Legendre quadrature (shaded area + tangent overlay).
  - **Linear Systems (`2x2..5x5`):** Gaussian elimination with partial pivoting, LU (`PA = LU`), Jacobi, and Gauss-Seidel.
  - **ODEs (`y' = f(x, y)`):** Euler, Heun (RK2), and Runge-Kutta 4 (RK4) with trajectory plot and step table.
- **Help & Credits (`?`):** 6-page built-in reference covering controls, syntax, method parameters, and credits.

## Quick Controls

- **Bottom screen tabs:** `CALC`, `GRAPH`, `NUM`, `S<=>D` (`SELECT`), and `?` (Help & Credits).
- **Calculator:** `A` evaluate, `B` delete, `X` clear, `Y` `RAD/DEG`, `L/R` `2nd` layer, `D-Pad` cursor/history, `START` exit.
- **Grapher:** drag bottom pad or use `Circle Pad`/`D-Pad` to pan, `L/R` zoom, `X` reset view, `Y` toggle `Trace`, `A` cycle active function.
- **Numerics (`NUM`):** tap `Mod:...` to cycle `Roots -> Interp -> Calc -> LinAlg -> ODE`, hold `L` for fine `0.1` parameter steps, `A` solve/compute, `Y` toggle Graph vs Table/Info view.

## Requirements

- **Host unit tests (Linux):** CMake `>= 3.21` and a C++20 compiler (`g++` or `clang++`).
- **Nintendo 3DS (`.3dsx`):** [devkitPro](https://devkitpro.org/) with `3ds-dev` (`devkitARM`, `libctru`, `citro2d`, `citro3d`, `3ds-pkg-config`, and `/opt/devkitpro/cmake/3DS.cmake`), with `DEVKITPRO` set in your environment.
- **Optional `.cia` packaging:** `makerom` ([Project_CTR](https://github.com/jakcron/Project_CTR/releases)) and `bannertool` ([3ds-bannertool](https://github.com/carstene1ns/3ds-bannertool/releases)) available in `PATH` (e.g. `~/.local/bin`). If absent, CMake skips `.cia` and still builds `.3dsx`.

## Building & Testing

### Host unit tests

```bash
cmake --preset host
cmake --build --preset host
ctest --preset host
```

If `libasan` and `libubsan` are installed, you can also run the sanitizer preset (`host-san`).

### Nintendo 3DS (`.3dsx` and optional `.cia`)

```bash
cmake --preset 3ds
cmake --build --preset 3ds
```

Outputs are generated at `build-3ds/3ds-Jnumcalc.3dsx` (for Homebrew Launcher / Azahar) and `build-3ds/3ds-Jnumcalc.cia` (when `makerom` and `bannertool` are installed).

## Project Layout

- `src/core/` — Portable C++20 math & numerical methods engine (`eval`, `roots`, `interp`, `calculus`, `linalg`, `ode`).
- `src/app/` — Portable application state & layouts (`calculator`, `grapher`, `help`).
- `src/3ds/` — Nintendo 3DS dual-screen frontend using `libctru` and `citro2d`.
- `assets/` & `meta/` — Custom `48x48` icon, `256x128` banner, `22050 Hz` WAV audio, and `cia.rsf`.
- `tests/` — Host unit test suites driven by CTest (`8` suites).

## License

Licensed under the [MIT License](LICENSE).

Built with [libctru](https://github.com/devkitPro/libctru), [citro2d](https://github.com/devkitPro/citro2d), and [citro3d](https://github.com/devkitPro/citro3d) (zlib license).

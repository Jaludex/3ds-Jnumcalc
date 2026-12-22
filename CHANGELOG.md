# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [1.1.0] - 2026-12-22

### Added
- GeoGebra-style **3D Surface Grapher** (`3D`) powered by `citro3d` and a custom PICA200 vertex shader (`shaders/surface3d.v.pica`), supporting up to 2 simultaneous `z = f(x, y)` surfaces, live `a`/`b`/`c` sliders with two-tier LOD, height-gradient coloring, discontinuity triangle culling, `Both`/`Solid`/`Wire` render modes, coordinate axes, `z = 0` reference grid, bounding box, and `(x, y, z)` Trace probe.
- Bottom-screen 3D touch controls (`Drag: Orbit / Pan XY`, `Origin (0,0)` center button, and `x`/`y`/`a`/`b`/`c` quick-bar keypad) plus calibrated stereoscopic 3D depth support.
- Host unit test suite `tests/test_grapher3d.cpp` (`9` test suites total) and a 7-page built-in Help & Credits viewer.
- Self-hosted FBI QR code PNG auto-generated and embedded into GitHub Release notes (`.github/workflows/release.yml`).

### Changed
- Modularized `src/3ds/` frontend by screen (`ui_common`, `renderer3d`, `screen_*`), deduplicated UI helpers/scratch buffers, and injected `JNUMCALC_VERSION` from `CMakeLists.txt`.
- Extracted shared CIA toolchain installation script (`scripts/install-cia-tools.sh`) for both CI and Release workflows.

### Fixed
- Calibrated stereoscopic 3D focal plane, IOD scaling, and backdrop contrast to eliminate ghosting on physical Nintendo 3DS hardware.
- Built `bannertool` and `makerom` from source in CI containers for GLIBC compatibility and hardened the `devkitPro` `pkg-config` check.

## [1.0.0] - 2026-12-06

### Added
- Portable `double`-precision C++20 expression compiler and evaluator (`-fno-exceptions -fno-rtti`) supporting scientific functions, `logb(base, x)`, implicit multiplication, constants (`pi`, `e`), `Ans`, and degree/radian angle modes.
- Dual-screen **Scientific Calculator** mode (`CALC`) with 7x5 touch keypad, `2nd` function layer, scrollable history, cursor editor, and `S<=>D` exact fraction/decimal toggle.
- Desmos-inspired **Interactive Grapher** mode (`GRAPH`) supporting up to 4 simultaneous functions (`f1..f4`), live `a`/`b`/`c` parameter sliders, touch/Circle Pad pan & zoom, discontinuity detection, and `Trace` cursor.
- **Numerical Methods Suite** (`NUM`) with 5 interactive modules:
  - Root finding: Bisection, Fixed-Point, Newton-Raphson, and Secant (iteration table + graph overlay).
  - Interpolation & curve fitting: Lagrange, Newton divided differences, natural cubic splines, and polynomial least squares (`R^2`, `RMSE`).
  - Numerical differentiation & integration: Trapezoidal, Simpson 1/3, Simpson 3/8, Romberg, and Gauss-Legendre quadrature (area shading + tangent overlay).
  - Linear systems (`2x2..5x5`): Gaussian elimination with partial pivoting, LU (`PA = LU`), Jacobi, and Gauss-Seidel.
  - Ordinary differential equations (`y' = f(x, y)`): Euler, Heun (RK2), and Runge-Kutta 4 (RK4) with trajectory plotting and step table.
- Paginated **Help & Credits** viewer (`?`) covering controls, syntax, root-finding parameters, and project credits.
- Custom Nintendo 3DS icon, Home Menu banner/audio (`assets/`), `meta/cia.rsf`, `.cia` packaging alongside `.3dsx`, and automated CI/Release GitHub workflows.

[Unreleased]: https://github.com/Jaludex/3ds-Jnumcalc/compare/v1.1.0...develop
[1.1.0]: https://github.com/Jaludex/3ds-Jnumcalc/compare/v1.0.0...v1.1.0
[1.0.0]: https://github.com/Jaludex/3ds-Jnumcalc/releases/tag/v1.0.0

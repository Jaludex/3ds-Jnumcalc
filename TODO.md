# TODO

## Core Expression Engine
- [x] Tokenizer and shunting-yard parser (infix to RPN / flat bytecode for zero-allocation evaluation)
- [x] Built-in scientific functions (`sin`, `cos`, `tan`, `asin`, `acos`, `atan`, `ln`, `log10`, `exp`, `sqrt`, `abs`, `pow`, factorial) and constants (`pi`, `e`)
- [x] Named variables (`x`) and bound parameters (`a`, `b`, `c`, ...) for live graphing

## Scientific Calculator Mode
- [x] School-style touch keypad layout on bottom screen (`320x240`) with shift/2nd-function layer
- [x] Expression editor (cursor movement, delete, `Ans`, degree/radian toggle)
- [x] Scrollable calculation history on top screen (`400x240`)
- [x] Instructions / help screen explaining keypad functions, syntax (e.g., `logb(base, x)`), and controls

## Interactive Grapher Mode (Desmos-style)
- [x] Extract portable `src/app/` layer for 2D camera (world-to-screen transform), pan/zoom, and slider state with host unit tests
- [x] Adaptive curve sampling with discontinuity detection (vertical asymptotes / domain gaps)
- [x] Touch drag to pan, zoom controls (D-Pad / Circle Pad / touch buttons), and trace cursor (`x`, `f(x)`)
- [x] Parameter sliders (`a`, `b`, `c`) with min/max/step and real-time redraw at 60 FPS
- [x] Multiple simultaneous functions with color coding

## Numerical Methods Suite
- [x] Root finding: Bisection, Fixed-Point, Newton-Raphson, Secant (iteration table + error tolerance + graph overlay)
- [x] Interpolation & curve fitting: Lagrange, Newton divided differences, cubic splines, least squares
- [x] Numerical differentiation and integration: Trapezoidal, Simpson 1/3 & 3/8, Romberg, Gaussian quadrature
- [x] Linear systems: Gaussian elimination with partial pivoting, LU decomposition, Jacobi & Gauss-Seidel
- [x] Ordinary differential equations (ODEs): Euler, Heun, Runge-Kutta 4 (RK4) with trajectory plotting

## 3DS UI Cleanup & Prep
- [x] Split `src/3ds/main.cpp` by screen (`ui_common`, `screen_calc`, `screen_graph2d`, `screen_numerics`, `screen_help`) and group scattered `main()` statics into `AppState`
- [x] Deduplicate 3DS UI helpers: shared top tab bar (`draw_tab_bar` / `handle_tab_touch`), unified `commit_active_edit()` + `compile_fn_into`, single `draw_2d_axes_grid()`, and shared scratch buffers (`GraphSample` / `GraphState`) to cut duplicate static RAM
- [x] Inject `JNUMCALC_VERSION` from `CMakeLists.txt` into `src/app/help.hpp` (single version source of truth)
- [x] Verify refactored 3DS UI builds cleanly (0 warnings) and passes smoke tests across all screens in Azahar

## 3D Surface Grapher Mode (GeoGebra-style, Citro3D)
- [x] Portable 3D surface engine in `src/app/grapher3d.{hpp,cpp}` with host unit tests (`tests/test_grapher3d.cpp` under `host-san`): spherical orbit camera (`yaw`/`pitch`/zoom/pan/reset), domain box `[x_min, x_max] x [y_min, y_max]`, Z-clamping, and dirty-flagged surface state for up to 2 simultaneous `z = f(x, y)` surfaces with shared `a`, `b`, `c` sliders
- [x] Grid mesh generator with `u16` triangle/wireframe indices, finite-difference vertex normals, height-gradient color mapping, discontinuity/domain-gap triangle culling, and two-tier LOD (coarse grid while dragging sliders, full grid on release)
- [x] Coordinate axes (`X`/`Y`/`Z`), `z = 0` reference grid, bounding box geometry, and 3D point probe/trace (`(x, y, z)` + optional partial derivatives)
- [x] PICA200 vertex shader (`shaders/surface3d.v.pica`) with two-sided directional+ambient lighting, unlit line path, and shader depth-bias, wired into `CMakeLists.txt` via `ctr_add_shader_library` + embedded binary
- [x] Dedicated Citro3D renderer (`src/3ds/renderer3d.{hpp,cpp}`) with explicit `GPU_RB_DEPTH24_STENCIL8` top target, pre-allocated `linearAlloc` VBO/IBOs + `GSPGPU_FlushDataCache`, and clean Citro3D/Citro2D state handoff (`C2D_Flush` / `C2D_Prepare`) for top HUD and bottom touch UI
- [x] Bottom-screen 3D UI, keypad editor (`x`, `y`, `a`, `b`, `c` quick-bar), touch-drag orbit pad, Circle Pad / D-Pad / L-R camera controls, render-mode toggles (`Solid` / `Wire` / `Both`), and updated Help page (`src/app/help.hpp`)
- [x] Stereoscopic 3D support via `gfxSet3D(true)`, `osGet3DSliderState()`, and `Mtx_PerspStereoTilt` (within Old 3DS 6 MB VRAM budget)
- [ ] Verify 3D grapher on Azahar and real Nintendo 3DS hardware (done: 0-warning `host` 9/9 + `3ds` `.3dsx`/`.cia` + `surface3d.shbin` builds and interactive Azahar verification ok; pending: real Nintendo 3DS hardware test)

## Packaging & Release
- [x] Custom icon (`48x48` PNG) and 3DS banner/audio assets
- [x] Install/configure `makerom` and `bannertool` locally and in CI
- [x] Add optional `.cia` CMake target and `meta/cia.rsf` (with safe homebrew `UniqueId` in `0xF0000–0xFFFFF`)
- [x] Add `.github/workflows/release.yml` for versioned `.3dsx` and `.cia` GitHub Releases
- [ ] Extract shared CIA toolchain install script (`scripts/install-cia-tools.sh`) to deduplicate `.github/workflows/ci.yml` and `.github/workflows/release.yml`
- [ ] Auto-append FBI QR code section to GitHub Release notes in `.github/workflows/release.yml`

# TODO

## Core Expression Engine
- [x] Tokenizer and shunting-yard parser (infix to RPN / flat bytecode for zero-allocation evaluation)
- [x] Built-in scientific functions (`sin`, `cos`, `tan`, `asin`, `acos`, `atan`, `ln`, `log10`, `exp`, `sqrt`, `abs`, `pow`, factorial) and constants (`pi`, `e`)
- [x] Named variables (`x`) and bound parameters (`a`, `b`, `c`, ...) for live graphing

## Scientific Calculator Mode
- [x] School-style touch keypad layout on bottom screen (`320x240`) with shift/2nd-function layer
- [x] Expression editor (cursor movement, delete, `Ans`, degree/radian toggle)
- [x] Scrollable calculation history on top screen (`400x240`)
- [ ] Instructions / help screen explaining keypad functions, syntax (e.g., `logb(base, x)`), and controls

## Interactive Grapher Mode (Desmos-style)
- [x] Extract portable `src/app/` layer for 2D camera (world-to-screen transform), pan/zoom, and slider state with host unit tests
- [x] Adaptive curve sampling with discontinuity detection (vertical asymptotes / domain gaps)
- [x] Touch drag to pan, zoom controls (D-Pad / Circle Pad / touch buttons), and trace cursor (`x`, `f(x)`)
- [x] Parameter sliders (`a`, `b`, `c`) with min/max/step and real-time redraw at 60 FPS
- [x] Multiple simultaneous functions with color coding

## Numerical Methods Suite
- [ ] Root finding: Bisection, Fixed-Point, Newton-Raphson, Secant (iteration table + error tolerance + graph overlay)
- [ ] Interpolation & curve fitting: Lagrange, Newton divided differences, cubic splines, least squares
- [ ] Numerical differentiation and integration: Trapezoidal, Simpson 1/3 & 3/8, Romberg, Gaussian quadrature
- [ ] Linear systems: Gaussian elimination with partial pivoting, LU decomposition, Jacobi & Gauss-Seidel
- [ ] Ordinary differential equations (ODEs): Euler, Heun, Runge-Kutta 4 (RK4) with trajectory plotting

## Packaging & Release
- [ ] Custom icon (`48x48` PNG) and 3DS banner/audio assets
- [ ] Install/configure `makerom` and `bannertool` locally and in CI
- [ ] Add optional `.cia` CMake target and `meta/cia.rsf` (with safe homebrew `UniqueId` in `0xF0000–0xFFFFF`)
- [ ] Add `.github/workflows/release.yml` for versioned `.3dsx` and `.cia` GitHub Releases

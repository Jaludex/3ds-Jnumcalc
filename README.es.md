<div align="center">

# 3ds-Jnumcalc

**Calculadora científica, graficadora interactiva 2D/3D y suite de métodos numéricos para Nintendo 3DS.**

[![CI](https://github.com/Jaludex/3ds-Jnumcalc/actions/workflows/ci.yml/badge.svg)](https://github.com/Jaludex/3ds-Jnumcalc/actions/workflows/ci.yml)
[![Licencia: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

[English](README.md)

</div>

## Descripción

`3ds-Jnumcalc` es una aplicación homebrew para Nintendo 3DS escrita en C++20 con `citro2d` y `citro3d` para cálculo científico, graficación interactiva 2D/3D y métodos numéricos aprovechando las dos pantallas de la consola:

- **Calculadora científica (`CALC`):** teclado táctil 7×5 con capa `2nd`, `logb(base, x)`, `Ans`, modo `RAD/DEG`, historial desplazable y botón `S<=>D` para alternar entre fracción exacta y decimal.
- **Graficadora interactiva (`GRAPH`):** trazado 2D estilo Desmos en pantalla superior (`400x240`) con hasta 4 funciones simultáneas (`f1..f4`), sliders en vivo `a`/`b`/`c`, pan/zoom táctil o con Circle Pad, detección de discontinuidades y cursor `Trace`.
- **Graficadora 3D (`3D`):** superficies `z = f(x, y)` estilo GeoGebra con `citro3d` y shader PICA200 propio, hasta 2 superficies simultáneas, sliders `a`/`b`/`c` con LOD dinámico, modos `Both`/`Solid`/`Wire`, sonda `Trace` `(x, y, z)` y 3D estereoscópico calibrado.
- **Suite de métodos numéricos (`NUM`):**
  - **Raíces:** Bisección, Punto Fijo, Newton-Raphson y Secante (tabla de iteraciones + gráfica).
  - **Interpolación y ajuste:** Lagrange, diferencias divididas de Newton, splines cúbicos naturales y mínimos cuadrados polinomiales (`R^2`, `RMSE`).
  - **Derivación e integración:** Trapecio, Simpson 1/3 y 3/8, Romberg y cuadratura de Gauss-Legendre (área sombreada + recta tangente).
  - **Sistemas lineales (`2×2..5×5`):** Eliminación Gaussiana con pivoteo parcial, LU (`PA = LU`), Jacobi y Gauss-Seidel.
  - **EDOs (`y' = f(x, y)`):** Euler, Heun (RK2) y Runge-Kutta 4 (RK4) con gráfica de trayectoria y tabla de pasos.
- **Ayuda y Créditos (`?`):** guía integrada de 7 páginas con controles, sintaxis, gráficas 2D/3D, parámetros y créditos.

## Controles rápidos

- **Pestañas inferiores:** `CALC`, `GRAPH`, `3D`, `NUM`, `S<=>D` (`SELECT`) y `?` (Ayuda y Créditos).
- **Calculadora:** `A` evaluar, `B` borrar, `X` limpiar, `Y` `RAD/DEG`, `L/R` capa `2nd`, `D-Pad` cursor/historial, `START` salir.
- **Graficadora (`GRAPH`):** arrastra el pad inferior o usa `Circle Pad`/`D-Pad` para mover, `L/R` zoom, `X` restablecer vista, `Y` `Trace`, `A` cambiar función activa.
- **Graficadora 3D (`3D`):** alterna `Drag: Orbit / Pan XY`, toca `Origin (0,0)` para centrar, `Circle Pad`/`D-Pad` orbitar o mover, `L/R` zoom, `A` cambiar modo de render, `Y` `Trace`, `X` restablecer cámara, deslizador 3D para estereoscopía.
- **Métodos numéricos (`NUM`):** toca `Mod:...` para ciclar `Roots -> Interp -> Calc -> LinAlg -> ODE`, mantén `L` para paso fino de `0.1`, `A` resolver/calcular, `Y` alternar entre Gráfica y Tabla/Info.

## Requisitos

- **Tests en PC (Linux):** CMake `>= 3.21` y compilador C++20 (`g++` o `clang++`).
- **Nintendo 3DS (`.3dsx`):** [devkitPro](https://devkitpro.org/) con `3ds-dev` (`devkitARM`, `libctru`, `citro2d`, `citro3d`, `3ds-pkg-config` y `/opt/devkitpro/cmake/3DS.cmake`), con `DEVKITPRO` configurado en el entorno.
- **Empaquetado `.cia` opcional:** `makerom` ([Project_CTR](https://github.com/jakcron/Project_CTR/releases)) y `bannertool` ([3ds-bannertool](https://github.com/carstene1ns/3ds-bannertool/releases)) en `PATH` (p. ej. `~/.local/bin`). Si faltan, CMake omite `.cia` y compila `.3dsx` normalmente.

## Compilación y pruebas

### Tests unitarios en Linux

```bash
cmake --preset host
cmake --build --preset host
ctest --preset host
```

Si tienes `libasan` y `libubsan` instalados, también puedes ejecutar el preset con sanitizers (`host-san`).

### Nintendo 3DS (`.3dsx` y `.cia` opcional)

```bash
cmake --preset 3ds
cmake --build --preset 3ds
```

Los artefactos se generan en `build-3ds/3ds-Jnumcalc.3dsx` (para Homebrew Launcher / Azahar) y `build-3ds/3ds-Jnumcalc.cia` (cuando `makerom` y `bannertool` están instalados).

## Estructura del proyecto

- `src/core/` — Motor matemático y de métodos numéricos portable en C++20 (`eval`, `roots`, `interp`, `calculus`, `linalg`, `ode`).
- `src/app/` — Estado y layouts portables (`calculator`, `grapher`, `grapher3d`, `help`).
- `src/3ds/` — Interfaz dual-screen modular de Nintendo 3DS con `libctru`, `citro2d` y `citro3d`.
- `shaders/` — Shader de vértices PICA200 (`surface3d.v.pica`) para renderizado 3D en hardware.
- `assets/` y `meta/` — Ícono `48x48`, banner `256x128`, audio WAV `22050 Hz` y `cia.rsf`.
- `tests/` — Suites unitarias en host ejecutadas con CTest (`9` suites).

## Licencia

Distribuido bajo la [Licencia MIT](LICENSE).

Construido con [libctru](https://github.com/devkitPro/libctru), [citro2d](https://github.com/devkitPro/citro2d) y [citro3d](https://github.com/devkitPro/citro3d) (licencia zlib).

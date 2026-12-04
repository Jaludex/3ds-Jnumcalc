<div align="center">

# 3ds-Jnumcalc

**Calculadora científica, graficadora interactiva estilo Desmos y suite de métodos numéricos para Nintendo 3DS.**

[![CI](https://github.com/Jaludex/3ds-Jnumcalc/actions/workflows/ci.yml/badge.svg)](https://github.com/Jaludex/3ds-Jnumcalc/actions/workflows/ci.yml)
[![Licencia: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

[English](README.md)

</div>

## Descripción

`3ds-Jnumcalc` es una aplicación homebrew para Nintendo 3DS escrita en C++20 y `citro2d` pensada para poner en práctica métodos numéricos universitarios aprovechando las dos pantallas de la consola:

- **Calculadora científica:** calculadora estilo escolar con teclado táctil e historial de expresiones.
- **Graficadora interactiva:** trazado 2D inspirado en Desmos en la pantalla superior (`400x240`), con desplazamiento/zoom táctil y sliders de parámetros en tiempo real en la pantalla inferior (`320x240`).
- **Métodos numéricos:** búsqueda de raíces, interpolación, integración numérica, sistemas lineales y resolución de EDOs sobre un motor C++20 portable en `double`, verificable en PC.

## Requisitos

- **Tests en PC (Linux):** CMake `>= 3.21` y compilador C++20 (`g++` o `clang++`).
- **Compilación para Nintendo 3DS:** [devkitPro](https://devkitpro.org/) con `3ds-dev` (`devkitARM`, `libctru`, `citro2d`, `citro3d`, `3ds-pkg-config` y `/opt/devkitpro/cmake/3DS.cmake`), con la variable de entorno `DEVKITPRO` configurada.

## Compilación y pruebas

### Tests unitarios en Linux

```bash
cmake --preset host
cmake --build --preset host
ctest --preset host
```

Si tienes `libasan` y `libubsan` instalados, también puedes ejecutar el preset con sanitizers (`host-san`).

### Nintendo 3DS (`.3dsx`)

```bash
cmake --preset 3ds
cmake --build --preset 3ds
```

El binario se genera en `build-3ds/3ds-Jnumcalc.3dsx`. Cópialo a `/3ds/3ds-Jnumcalc/` en tu tarjeta SD y ejecútalo desde el Homebrew Launcher (o en un emulador como Azahar / Citra).

## Estructura del proyecto

- `src/core/` — Motor numérico portable en C++20 (precisión `double`, `-fno-exceptions -fno-rtti`, sin dependencias de 3DS).
- `src/3ds/` — Interfaz de Nintendo 3DS con `libctru` y `citro2d`.
- `tests/` — Tests unitarios en host ejecutados con CTest.

## Licencia

Distribuido bajo la [Licencia MIT](LICENSE).

Construido con [libctru](https://github.com/devkitPro/libctru), [citro2d](https://github.com/devkitPro/citro2d) y [citro3d](https://github.com/devkitPro/citro3d) (licencia zlib).

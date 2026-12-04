# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added
- Initial project scaffold with unified CMake build (`host` unit tests with ASan/UBSan and `3ds` `.3dsx` target via `citro2d`).
- Portable C++20 numeric core (`src/core/`) with explicit error handling (`-fno-exceptions -fno-rtti`) and initial CTest coverage.
- Minimal Nintendo 3DS dual-screen entrypoint (`src/3ds/main.cpp`).
- GitHub Actions CI workflow running host tests and Nintendo 3DS `.3dsx` builds.

[Unreleased]: https://github.com/Jaludex/3ds-Jnumcalc/commits/develop

# Changelog

> English · [简体中文](CHANGELOG.zh.md)

All notable changes to the `zhefeng7110.mwrap.mpaland_printf` wrapper package will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/). Wrapper versions follow the `mwrap` convention `<upstream-version>[.<rev>]` on top of upstream [`mpaland/printf`](https://github.com/mpaland/printf).

## [4.2.2.2] - 2026-12-09

### Added

- Mapped the 4 remaining numeric compile-time configuration macros from `upstream/printf/printf_config_template.h` to `[defines.<MACRO>]` in `mcpp.toml` (`scope = "private"`):
  - `PRINTF_NTOA_BUFFER_SIZE` (`integer`, default `32U`, `min = 1`)
  - `PRINTF_FTOA_BUFFER_SIZE` (`integer`, default `32U`, `min = 1`)
  - `PRINTF_DEFAULT_FLOAT_PRECISION` (`integer`, default `6U`, `min = 0`)
  - `PRINTF_MAX_FLOAT` (`string`, default `"1e9"`)
- Added `[package] mcpp = ">=2026.12.9.1"` in `mcpp.toml` and updated `.xlings.json` to `mcpp 2026.12.9.1`.
- Added [ADR 0003](docs/adr/0003-assignable-macro-defines.md) documenting the assignable macro mapping and documented both `[features]` and `defines` configuration options in `README*.md`.

## [4.2.2.1] - 2026-12-08

### Added

- Mapped the 5 boolean compile-time configuration macros from `upstream/printf/printf_config_template.h` to `[features]` in `mcpp.toml` (`default = []`):
  - `disable-float` (`PRINTF_DISABLE_SUPPORT_FLOAT`)
  - `disable-exponential` (`PRINTF_DISABLE_SUPPORT_EXPONENTIAL`)
  - `disable-long-long` (`PRINTF_DISABLE_SUPPORT_LONG_LONG`)
  - `disable-ptrdiff-t` (`PRINTF_DISABLE_SUPPORT_PTRDIFF_T`)
  - `disable-putchar` (`PRINTF_DISABLE_SUPPORT_PUTCHAR`)
- Guarded `mpaland::printf` and `mpaland::vprintf` with `#ifndef PRINTF_DISABLE_SUPPORT_PUTCHAR` in `include/mpaland/printf.hpp` and `src/mpaland_printf.cppm`.
- Updated `tests/c_smoke_test.c`, `tests/header_smoke_test.cpp`, and `tests/module_smoke_test.cpp` to support `disable-putchar` builds and verify `feature_flags` behavior.
- Added [ADR 0002](docs/adr/0002-boolean-macro-features.md) documenting the decision to map boolean configuration macros to `[features]` while deferring numeric macros until `mcpp` supports parameterized dependency options.

## [4.2.2] - 2026-12-07

### Added

- Initial `mwrap` release wrapping upstream `mpaland/printf` `v4.2.2` (`upstream/printf/`).
- Dual-mode wrapper supporting C (`<printf.h>`), C++ headers (`<mpaland/printf.hpp>`), and C++23 modules (`import zhefeng7110.mwrap.mpaland_printf;`).
- Smoke tests (`tests/c_smoke_test.c`, `tests/header_smoke_test.cpp`, `tests/module_smoke_test.cpp`), basic example (`examples/basic/`), project template (`templates/basic/`), and architecture documentation (`docs/`).

[4.2.2.2]: https://github.com/ZheFeng7110/mpaland_printf-m/compare/mwrap-4.2.2.1...mwrap-4.2.2.2
[4.2.2.1]: https://github.com/ZheFeng7110/mpaland_printf-m/compare/mwrap-4.2.2...mwrap-4.2.2.1
[4.2.2]: https://github.com/ZheFeng7110/mpaland_printf-m/releases/tag/mwrap-4.2.2

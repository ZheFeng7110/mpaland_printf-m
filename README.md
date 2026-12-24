# mpaland_printf-m

> Dual-mode C/C++ header and C++23 module wrapper for `mpaland/printf` (v4.2.2) under `mcpp`.

English · [简体中文](README.zh.md) · [繁體中文](README.zh.hant.md) · [Upstream](https://github.com/mpaland/printf) · [Releases](https://github.com/ZheFeng7110/mpaland_printf-m/releases) · [mcpp](https://github.com/mcpp-community/mcpp) · [Index](https://github.com/mcpplibs/mcpp-index)

[![Build and Tests](https://img.shields.io/github/actions/workflow/status/ZheFeng7110/mpaland_printf-m/build-and-tests.yml?branch=main&label=Build%20and%20Tests)](https://github.com/ZheFeng7110/mpaland_printf-m/actions/workflows/build-and-tests.yml)
[![License: Apache-2.0](https://img.shields.io/badge/wrapper-Apache--2.0-blue.svg)](LICENSE)
[![Upstream: MIT](https://img.shields.io/badge/upstream-MIT-green.svg)](upstream/printf/LICENSE)

This repository packages Marco Paland's tiny, thread-safe `printf` implementation (`v4.2.2`) for `mcpp`. It supports three consumption modes: C callers continue using upstream `<printf.h>` macro aliases, C++ header users include `<mpaland/printf.hpp>` (macros `#undef`'d, `mpaland::*` inline wrappers), and C++23 module users import `zhefeng7110.mwrap.mpaland_printf`.

## Modules

- `import zhefeng7110.mwrap.mpaland_printf;`: exports `mpaland::printf`, `mpaland::vprintf`, `mpaland::sprintf`, `mpaland::snprintf`, `mpaland::vsnprintf`, `mpaland::fctprintf`, and `mpaland::vfctprintf`.
- `import zhefeng7110.mwrap.mpaland_printf.macros;`: exports `inline constexpr` constants in `mpaland_printf::macros` for all 9 effective configuration macros.

> More architecture details -> [ADR-0001](docs/adr/0001-mwrap-architecture.md)

## Getting started

Create a new project from the default template:

```sh
mcpp new myapp --template zhefeng7110.mwrap.mpaland_printf@4.2.2.2
cd myapp
mcpp run
```

Or add the dependency to an existing `mcpp.toml`:

```toml
[dependencies]
zhefeng7110.mwrap.mpaland_printf = "4.2.2.2"
```

### C++23 Module

```cpp
import std;
import zhefeng7110.mwrap.mpaland_printf;

extern "C" void _putchar(char character) {
    std::putchar(character);
}

int main() {
    char buf[64]{};
    mpaland::snprintf(buf, sizeof(buf), "Hello %s!", "mpaland/printf");
    mpaland::printf("%s\n", buf);
    return 0;
}
```

### C++ Header (`<mpaland/printf.hpp>`)

```cpp
#include <mpaland/printf.hpp> // Always place #include before any import

import std;

extern "C" void _putchar(char character) {
    std::putchar(character);
}

int main() {
    mpaland::printf("Hello %d\n", 42);
    return 0;
}
```

> **Note:** When mixing `#include` and `import` in the same translation unit, place every `#include` before the first `import`. Also remember that `printf` / `vprintf` require a global `extern "C" void _putchar(char character)` definition in your application.

### C Compatibility (`<printf.h>`)

C translation units can `#include <printf.h>` directly and use the standard upstream macro API (`printf` -> `printf_`, etc.).

## Configuration

All 9 compile-time options from upstream `printf_config_template.h` are exposed uniformly via `mcpp` `[defines.<MACRO>]` with `scope = "private"` ([ADR-0003](docs/adr/0003-assignable-macro-defines.md), [ADR-0004](docs/adr/0004-presence-macros-to-defines.md); requires `mcpp >= 2026.12.20.1`):

- **Boolean disable switches** (`integer`, `default = false`, `min = 1`, `max = 1`; set to `1` to disable, or `false` to explicitly keep undefined/enabled):
  - `PRINTF_DISABLE_SUPPORT_FLOAT`
  - `PRINTF_DISABLE_SUPPORT_EXPONENTIAL`
  - `PRINTF_DISABLE_SUPPORT_LONG_LONG`
  - `PRINTF_DISABLE_SUPPORT_PTRDIFF_T`
  - `PRINTF_DISABLE_SUPPORT_PUTCHAR`
- **Numeric macros**:
  - `PRINTF_NTOA_BUFFER_SIZE` (`integer`, default `32U`, `min = 1`)
  - `PRINTF_FTOA_BUFFER_SIZE` (`integer`, default `32U`, `min = 1`)
  - `PRINTF_DEFAULT_FLOAT_PRECISION` (`integer`, default `6U`, `min = 0`)
  - `PRINTF_MAX_FLOAT` (`string`, default `"1e9"`)

```toml
[dependencies]
zhefeng7110.mwrap.mpaland_printf = { version = "<next-version>", defines = { PRINTF_DISABLE_SUPPORT_PUTCHAR = 1, PRINTF_DISABLE_SUPPORT_FLOAT = false, PRINTF_NTOA_BUFFER_SIZE = 64, PRINTF_DEFAULT_FLOAT_PRECISION = 2, PRINTF_MAX_FLOAT = "1e6" } }
```

Because all 9 macros use `scope = "private"`, read their effective values in C++23 via `zhefeng7110.mwrap.mpaland_printf.macros` rather than preprocessor `#ifdef` checks:

```cpp
import zhefeng7110.mwrap.mpaland_printf.macros;

namespace pm = mpaland_printf::macros;
static_assert(!pm::PRINTF_DISABLE_SUPPORT_FLOAT);
static_assert(pm::PRINTF_NTOA_BUFFER_SIZE == 64U);
```

> **Known Limitation (`PRINTF_DISABLE_SUPPORT_PUTCHAR = 1`):** Because `scope = "private"` does not propagate `-D` flags to consumer translation units (and upstream `<printf.h>` also unconditionally declares `printf_` / `vprintf_`), direct `#include <mpaland/printf.hpp>` C++ consumers still see `mpaland::printf` / `mpaland::vprintf` and C `#include <printf.h>` consumers still see `printf` / `vprintf`. Do not call them when `PRINTF_DISABLE_SUPPORT_PUTCHAR = 1` (linking fails on undefined `::vprintf_` for C++ header consumers, or `printf_` / `vprintf_` for C consumers). Use the C++23 module (`import zhefeng7110.mwrap.mpaland_printf;`) instead when disabling `_putchar`.

Inspect resolved macro values and origins with `mcpp why defines`.

## Build & Test

```sh
mcpp build
mcpp test
cd examples/basic && mcpp run
```

## License

- Wrapper code (`include/`, `src/`, `tests/`, `examples/`, `templates/`): [Apache-2.0](LICENSE) (see [NOTICE](NOTICE)).
- Upstream `mpaland/printf` (`upstream/printf/`): [MIT](upstream/printf/LICENSE).

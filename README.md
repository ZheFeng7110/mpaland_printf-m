# mpaland_printf-m

> Dual-mode C/C++ header and C++23 module wrapper for `mpaland/printf` (v4.2.2) under `mcpp`.

English · [简体中文](README.zh.md) · [繁體中文](README.zh.hant.md) · [Upstream](https://github.com/mpaland/printf) · [Releases](https://github.com/ZheFeng7110/mpaland_printf-m/releases) · [mcpp](https://github.com/mcpp-community/mcpp) · [Index](https://github.com/mcpplibs/mcpp-index)

[![Build and Tests](https://img.shields.io/github/actions/workflow/status/ZheFeng7110/mpaland_printf-m/build-and-tests.yml?branch=main&label=Build%20and%20Tests)](https://github.com/ZheFeng7110/mpaland_printf-m/actions/workflows/build-and-tests.yml)
[![License: Apache-2.0](https://img.shields.io/badge/wrapper-Apache--2.0-blue.svg)](LICENSE)
[![Upstream: MIT](https://img.shields.io/badge/upstream-MIT-green.svg)](upstream/printf/LICENSE)

This repository packages Marco Paland's tiny, thread-safe `printf` implementation (`v4.2.2`) for `mcpp`. It supports three consumption modes: C callers continue using upstream `<printf.h>` macro aliases, C++ header users include `<mpaland/printf.hpp>` (macros `#undef`'d, `mpaland::*` inline wrappers), and C++23 module users import `zhefeng7110.mwrap.mpaland_printf`.

## Modules

- `import zhefeng7110.mwrap.mpaland_printf;`: exports `mpaland::printf`, `mpaland::vprintf`, `mpaland::sprintf`, `mpaland::snprintf`, `mpaland::vsnprintf`, `mpaland::fctprintf`, and `mpaland::vfctprintf`.

> More architecture details -> [ADR-0001](docs/adr/0001-mwrap-architecture.md)

## Getting started

Create a new project from the default template:

```sh
mcpp new myapp --template zhefeng7110.mwrap.mpaland_printf@4.2.2.1
cd myapp
mcpp run
```

Or add the dependency to an existing `mcpp.toml`:

```toml
[dependencies]
zhefeng7110.mwrap.mpaland_printf = "4.2.2.1"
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

## Build & Test

```sh
mcpp build
mcpp test
cd examples/basic && mcpp run
```

## License

- Wrapper code (`include/`, `src/`, `tests/`, `examples/`, `templates/`): [Apache-2.0](LICENSE) (see [NOTICE](NOTICE)).
- Upstream `mpaland/printf` (`upstream/printf/`): [MIT](upstream/printf/LICENSE).

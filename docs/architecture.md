# Architecture

> Dual-mode C/C++ header and C++23 module wrapper for `mpaland/printf` (v4.2.2) under `mcpp`.
> [English](architecture.md) · [简体中文](architecture.zh.md) · [繁體中文](architecture.zh.hant.md)

For the detailed design rationale and `mwrap` compliance assessment, see [ADR-0001](adr/0001-mwrap-architecture.md).

## Goal

This repository packages Marco Paland's `mpaland/printf` (`v4.2.2`, MIT) as `zhefeng7110.mwrap.mpaland_printf` (`Apache-2.0` wrapper) for `mcpp`, supporting three consumption modes:

- **C callers**: `#include <printf.h>` with upstream macro aliases (`printf` -> `printf_`, etc.).
- **C++ header callers**: `#include <mpaland/printf.hpp>` with macros `#undef`'d and `inline` wrappers in `namespace mpaland`.
- **C++23 module callers**: `import zhefeng7110.mwrap.mpaland_printf;` exporting `mpaland::*`.

## Layout

```text
.
├── .gitattributes              # upstream/** -text (preserves upstream line endings & LICENSE bytes)
├── .xlings.json                # pins the project-env mcpp version
├── LICENSE                     # Apache-2.0 (wrapper)
├── NOTICE                      # wrapper attribution
├── mcpp.toml                   # package, build, dev-dependencies, mwrap metadata, runtime.deploy
├── include/mpaland/printf.hpp  # C++ header wrapper (undefs macros, defines mpaland::*)
├── src/mpaland_printf.cppm     # C++23 module unit (exports zhefeng7110.mwrap.mpaland_printf)
├── upstream/printf/            # vendored mpaland/printf @ v4.2.2 via git subtree --squash
├── tests/
│   ├── header_smoke_test.cpp   # mtest suite for <mpaland/printf.hpp> and macro hygiene
│   └── module_smoke_test.cpp   # mtest suite for zhefeng7110.mwrap.mpaland_printf
├── examples/basic/
│   ├── mcpp.toml               # standalone consumer via path = "../.."
│   └── src/main.cpp
├── templates/basic/            # default console app template
│   ├── template.toml
│   ├── mcpp.toml.in
│   ├── src/main.cpp.in
│   └── .gitignore
└── docs/
    ├── architecture*.md
    └── adr/0001-mwrap-architecture*.md
```

## Package & Build Configuration

`mcpp.toml` declares the package identity, explicit C/C++ build inputs, test dependency, `mwrap` metadata, and license deployment:

```toml
[package]
namespace   = "zhefeng7110.mwrap"
name        = "mpaland_printf"
version     = "4.2.2"
license     = "Apache-2.0"
platforms   = ["linux", "macos", "windows"]

[targets.mpaland_printf]
kind = "lib"

[build]
sources      = ["src/mpaland_printf.cppm", "upstream/printf/printf.c"]
include_dirs = ["include", "upstream/printf"]
c_standard   = "c99"

[dev-dependencies]
mcpplibs.mtest = "0.11.3"

[package.metadata.mwrap]
upstream-version = "4.2.2"
```

Key configuration points:

- **Explicit `sources`**: listing `src/mpaland_printf.cppm` and `upstream/printf/printf.c` prevents `upstream/printf/test/*.c` from being compiled into the library target.
- **Exported `include_dirs`**: `include` and `upstream/printf` are exported to downstream consumers so both `<mpaland/printf.hpp>` and `<printf.h>` resolve.
- **C standard**: `upstream/printf/printf.c` is compiled with `c_standard = "c99"`.
- **License deployment**: `[[runtime.deploy]]` copies `LICENSE`, `NOTICE`, `upstream/printf/README.md`, and `upstream/printf/LICENSE` into `licenses/mpaland_printf`.

## Dual-Mode Wrapper Design

### 1. Upstream Vendoring (`upstream/printf/`)

`upstream/printf/` is vendored from `https://github.com/mpaland/printf.git` tag `v4.2.2` via `git subtree add --prefix=upstream/printf --squash`. `.gitattributes` sets `upstream/** -text` so upstream source and `LICENSE` bytes are preserved verbatim without CRLF conversion.

### 2. C Compatibility (`<printf.h>`)

C translation units include `<printf.h>` directly and use the upstream macro API (`printf` -> `printf_`, `sprintf` -> `sprintf_`, `snprintf` -> `snprintf_`, `vsnprintf` -> `vsnprintf_`, `vprintf` -> `vprintf_`, plus `fctprintf` and `vfctprintf`).

### 3. C++ Header Wrapper (`include/mpaland/printf.hpp`)

Upstream `printf.h` defines global macros (`printf`, `sprintf`, `snprintf`, `vsnprintf`, `vprintf`) that collide with `<cstdio>` / `import std;` in C++ and cannot be exported from a C++23 module. `include/mpaland/printf.hpp`:

1. Includes `<printf.h>`.
2. Immediately `#undef`s `printf`, `sprintf`, `snprintf`, `vsnprintf`, and `vprintf`.
3. Defines 7 `inline` forwarding functions in `namespace mpaland`:
   `printf`, `vprintf`, `sprintf`, `snprintf`, `vsnprintf`, `fctprintf`, and `vfctprintf`.
   - Format-checking attributes (`ATTR_PRINTF` / `ATTR_VPRINTF`) are preserved on these wrappers, then `#undef`'d at the end of the header so no helper macros leak.
   - Because upstream `v4.2.2` has no `vsprintf_`, `mpaland::sprintf` forwards via `va_list` to `::vsnprintf_(buffer, static_cast<size_t>(-1), format, va)`, matching upstream `sprintf_` behavior.

### 4. C++23 Module (`src/mpaland_printf.cppm`)

`src/mpaland_printf.cppm` includes `<mpaland/printf.hpp>` in the **Global Module Fragment** (`module;`) and re-exports the `mpaland` API in `export module zhefeng7110.mwrap.mpaland_printf;`:

```cpp
module;
#include <mpaland/printf.hpp>

export module zhefeng7110.mwrap.mpaland_printf;

export namespace mpaland {
using mpaland::printf;
using mpaland::vprintf;
using mpaland::sprintf;
using mpaland::snprintf;
using mpaland::vsnprintf;
using mpaland::fctprintf;
using mpaland::vfctprintf;
} // namespace mpaland
```

Placing `#include <mpaland/printf.hpp>` in the GMF keeps the inline wrappers attached to the global module for ODR consistency when headers and modules are mixed.

### Consumer Contracts

- **Include before import**: When mixing `#include <mpaland/printf.hpp>` (or `<printf.h>`) and `import` in the same translation unit, place all `#include` directives before the first `import`.
- **`_putchar` linkage**: In the default build, `printf_` and `vprintf_` call `extern "C" void _putchar(char character)`. Consumers must provide a single global definition of `_putchar` in their binary.

## Tests, Example & Template

- **Smoke tests (`tests/`)**:
  - `tests/header_smoke_test.cpp` and `tests/module_smoke_test.cpp` use `mcpplibs.mtest` (`UTest`, no `main()`) and a `_putchar` capture buffer to test all 7 `mpaland::*` APIs.
  - `tests/header_smoke_test.cpp` also verifies via `#ifdef` that `printf`, `sprintf`, `snprintf`, `vsnprintf`, and `vprintf` are no longer defined as macros after `#include <mpaland/printf.hpp>`.
- **Example (`examples/basic/`)**:
  - Standalone mcpp package depending on `zhefeng7110.mwrap.mpaland_printf = { path = "../.." }`, verifying external manifest resolution, module import, and `_putchar` linkage.
- **Template (`templates/basic/`)**:
  - Marked `default = true` in `template.toml`. Renders `mcpp.toml.in` and `src/main.cpp.in` using `{{project.name}}`, `{{self.name}}`, and `{{self.version}}` into a runnable console application with a `_putchar` implementation.

## Verification

```bash
mcpp build
mcpp test
cd examples/basic && mcpp run
```

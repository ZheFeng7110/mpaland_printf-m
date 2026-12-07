# ADR 0001: Modular & Dual-Mode Wrapper Architecture for `mpaland/printf`

> [English](0001-mwrap-architecture.md) · [简体中文](0001-mwrap-architecture.zh.md)

- **Status**: Accepted
- **Date**: 2026-12-07
- **Target Upstream**: [`mpaland/printf`](https://github.com/mpaland/printf) @ tag `v4.2.2` (`2b2507fbfffe16103d5b97182787b037fbb58cc6`)
- **Reference Specification**: [`mcpp-index/docs/mwrap.md`](https://github.com/mcpplibs/mcpp-index/blob/main/docs/mwrap.md)

## 1. Context & Investigation Findings

This repository (`ZheFeng7110/mpaland_printf-m`, currently migrating from `ZheFeng7110/mpaland.printf-m`) is initialized from the `mcpplibs/mylib` template (`mcpp.toml` declares `mcpplibs.mylib 0.1.0` with `gtest = "1.15.2"`, `.xlings.json` pins `mcpp = "2026.12.7.2"`, and `src/mylib.cppm` / `tests/mylib_test.cpp` are placeholders).

A survey of the upstream repository, the `mwrap` specification, `mcpp`, and `mtest` established the following facts:

1. **Upstream `mpaland/printf` (`v4.2.2`)**:
   - The latest release tag on GitHub is **`v4.2.2`** (note the leading `v`).
   - There is no `compat.printf` package in `mcpplibs/mcpp-index`.
   - `printf.h` uses preprocessor macros to avoid collisions with standard C `<stdio.h>` functions while keeping C call-site ergonomics:
     - Macros: `#define printf printf_`, `#define sprintf sprintf_`, `#define snprintf snprintf_`, `#define vsnprintf vsnprintf_`, `#define vprintf vprintf_`.
     - Actual `extern "C"` symbols in `printf.h` / `printf.c` (7 formatting functions + 1 user hook):
       1. `printf_(const char* format, ...)`
       2. `vprintf_(const char* format, va_list va)`
       3. `sprintf_(char* buffer, const char* format, ...)`
       4. `snprintf_(char* buffer, size_t count, const char* format, ...)`
       5. `vsnprintf_(char* buffer, size_t count, const char* format, va_list va)`
       6. `fctprintf(void (*out)(char character, void* arg), void* arg, const char* format, ...)`
       7. `vfctprintf(void (*out)(char character, void* arg), void* arg, const char* format, va_list va)`
       8. `void _putchar(char character)` (declared in `printf.h`, called by `printf_` / `vprintf_` unless `PRINTF_DISABLE_SUPPORT_PUTCHAR` is defined, and expected to be defined by the consumer).
   - **Important upstream gap**: `mpaland/printf v4.2.2` provides **no** `vsprintf_` function. In `printf.c`, `sprintf_` is implemented directly via `_vsnprintf(_out_buffer, buffer, (size_t)-1, format, va)`, which is identical to `vsnprintf_(buffer, (size_t)-1, format, va)`.
   - The upstream repo also contains `test/` (Catch2 / `autotest.c` / `aliasing.c` / `no_putchar.c`) and `CMakeLists.txt` (`C99`, `-Wall -Wextra -pedantic` / `/W4`).

2. **`mwrap` Specification (`mwrap.md`, `mwrap-licensing.md`, `tests/check_mwrap_repo_identity.lua`)**:
   - `mwrap` splits packages into **official** (`mcpplibs.mwrap.<lib>`, hosted under `github.com/mcpplibs/<...>-m`) and **personal/third-party** (`<owner>.mwrap.<lib>`, descriptor `pkgs/mwrap/<owner>.<lib>.lua`).
   - `mwrap` normally preserves upstream global/namespace names unchanged via `export using`, uses `compat.<lib>` or vendors under `upstream/<lib>/`, aligns package versions to the upstream version (`4.2.2`, tag `mwrap-4.2.2`), uses `Apache-2.0` for wrapper code while preserving upstream `LICENSE` bytes (`upstream/** -text` in `.gitattributes`), and requires runnable `templates/<name>/`.

3. **Build & Test Toolchain (`mcpp` & `mcpplibs.mtest`)**:
   - `mcpp` exports `[build] include_dirs` (except `private_include_dirs`) to downstream consumers and defaults the lib-root module to `src/<last-segment-of-name>.cppm` (`src/mpaland_printf.cppm` for `name = "mpaland_printf"`).
   - `mcpplibs.mtest` (latest indexed version `0.11.3`) provides a macro-free, header-free C++23 module test framework (`import mcpplibs.mtest;`) with `UTest` / `expect(...)` and no `main()` required on `mcpp >= 2026.11.8.1`. Each `tests/**/*.cpp` compiles into an independent test executable.

## 2. Architectural Decisions

### Decision 1: Package & Module Identity (`zhefeng7110.mwrap.mpaland_printf`) and `mwrap` Compliance

- **Decision**: Declare `namespace = "zhefeng7110.mwrap"`, `name = "mpaland_printf"`, `version = "4.2.2"` in `mcpp.toml`, exporting the root module `zhefeng7110.mwrap.mpaland_printf` from `src/mpaland_printf.cppm`. The repository is hosted at `https://github.com/ZheFeng7110/mpaland_printf-m` (renamed from `mpaland.printf-m` to align slug and short name), and release tags follow `mwrap-4.2.2`.
- **Compliance Assessment against `mwrap.md`, `check_package_name.lua`, and `check_mwrap_repo_identity.lua`**:
  - **Hard lint rules — PASS (zero errors)**:
    - `zhefeng7110` is lowercase `[a-z0-9-]+` and does not squat the reserved `mcpplibs.mwrap` official namespace.
    - `name = "mpaland_printf"` is a single atomic segment (no `.` and no `-m` suffix; using `_` instead of `-` satisfies C++23 module identifier syntax, matching `mcpplibs.mwrap.godot_cpp` and `mcpplibs.mwrap.libjpeg_turbo`).
    - When indexed in `mcpp-index`, the descriptor path `pkgs/mwrap/zhefeng7110.mpaland_printf.lua` satisfies the mandatory `<owner>.<name>.lua` naming rule.
  - **Recommended hosting rules — PASS (zero warnings)**:
    - `owner` (`zhefeng7110`) matches the GitHub repository owner (`ZheFeng7110`, case-insensitive), and the repository slug `mpaland_printf-m` ends with `-m`. Both `repo` and `GLOBAL` download URLs pass `tests/check_mwrap_repo_identity.lua` with zero warnings.
- **Rationale**:
  - Compared to `mpaland.mwrap.printf` (which mismatches the maintainer's GitHub account `ZheFeng7110`) or `zhefeng7110.mwrap.mpaland.printf` (which either fails `check_package_name.lua` if `name` contains `.` or violates the `<owner>.mwrap` two-segment namespace shape), `zhefeng7110.mwrap.mpaland_printf` explicitly identifies both the wrapper maintainer (`zhefeng7110`) and the upstream origin (`mpaland`) while achieving 100% compliance with `mwrap` and `mcpp-index` lint checks.

### Decision 2: Upstream Vendoring via `git subtree add --squash` under `upstream/printf/`

- **Decision**: Integrate `https://github.com/mpaland/printf.git` tag `v4.2.2` into `upstream/printf/` using:
  ```bash
  git subtree add --prefix=upstream/printf --squash https://github.com/mpaland/printf.git v4.2.2
  ```
- **Comparison with `mwrap.md`**:
  - `mwrap.md` prefers `compat.<lib>` when available; since `compat.printf` does not exist in `mcpp-index`, vendoring under `upstream/printf/` is both compliant and necessary.
  - Rather than using an external tarball fetch script, `git subtree add --squash` preserves upstream tag/commit provenance directly in Git history as a single squashed commit and enables clean future upgrades via `git subtree pull --squash`.
  - Placing the subtree at `upstream/printf/` (rather than `upstream/` root) aligns with `mwrap-licensing.md` (`upstream/<lib>/`) and keeps room at `upstream/` for checksum/pin notes if needed.
- **Build & Licensing Safeguards**:
  - Add `upstream/** -text` to `.gitattributes` so upstream source and `LICENSE` bytes never undergo CRLF conversion.
  - Explicitly list `sources = ["src/mpaland_printf.cppm", "upstream/printf/printf.c"]` and `c_standard = "c99"` in `mcpp.toml` so upstream's `upstream/printf/test/*.c` files are never compiled into the library target.
  - Keep root `LICENSE` (`Apache-2.0`) and `NOTICE` (`mcpp-community` / wrapper contributors) for the wrapper layer, preserve `upstream/printf/LICENSE` (MIT) untouched, and declare both in `[[runtime.deploy]]` / `license_files`.

### Decision 3: Dual-Mode Wrapper (`include/mpaland/printf.hpp` + C Compatibility + `zhefeng7110.mwrap.mpaland_printf`)

- **Intentional Divergence from `mwrap.md`**:
  - `mwrap.md` normally prohibits relocating upstream entities into a new C++ namespace.
  - We intentionally diverge here because `mpaland/printf` defines global preprocessor macros (`#define printf printf_`, etc.). In C++, those macros collide with `<cstdio>` / `import std;` (`std::printf`) and cannot be exported from a C++23 module; meanwhile, exporting `printf_` directly forces awkward `_`-suffixed names on C++ callers.
- **Three-Tier Consumer Surface**:
  1. **C Consumers (`#include <printf.h>`)**:
     - `mcpp.toml` sets `include_dirs = ["include", "upstream/printf"]`.
     - C callers continue using upstream `printf.h` and its standard macro API (`printf` -> `printf_`, etc.) unchanged.
  2. **C++ Header Consumers (`#include <mpaland/printf.hpp>`)**:
     - `include/mpaland/printf.hpp` includes `<printf.h>`, immediately `#undef`s the 5 API macros (`printf`, `sprintf`, `snprintf`, `vsnprintf`, `vprintf`), and defines `inline` forwarding functions inside `namespace mpaland` (`mpaland::printf`, `mpaland::vprintf`, `mpaland::sprintf`, `mpaland::snprintf`, `mpaland::vsnprintf`, `mpaland::fctprintf`, `mpaland::vfctprintf`).
     - **Macro hygiene**: Preserve format-checking diagnostics by applying `ATTR_PRINTF` / `ATTR_VPRINTF` to the `mpaland::*` declarations before `#undef`-ing `ATTR_PRINTF` and `ATTR_VPRINTF` at the end of `printf.hpp` (or wrapping internal macros), so no upstream helper macros leak into C++ code.
  3. **C++23 Module Consumers (`import zhefeng7110.mwrap.mpaland_printf;`)**:
     - `src/mpaland_printf.cppm` includes `<mpaland/printf.hpp>` in the **Global Module Fragment (`module;`)** and re-exports the `mpaland` API in the module purview:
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
     - Placing `#include <mpaland/printf.hpp>` in the GMF (instead of defining the `inline` functions inside the module purview) attaches those entities to the global module, ensuring ODR consistency when a codebase mixes header and module usage.
     - Per `mwrap.md`, any translation unit that both `#include`s `mpaland/printf.hpp` (or `printf.h`) and `import`s `zhefeng7110.mwrap.mpaland_printf` **must** place all `#include` directives before the first `import`.
- **Variadic Forwarding & `sprintf` Solution**:
  - C-style variadic (`...`) functions cannot forward `...` directly to another `...` function. Therefore:
    - `mpaland::printf(fmt, ...)` forwards via `va_list` to `::vprintf_(fmt, va)`.
    - `mpaland::snprintf(buf, count, fmt, ...)` forwards via `va_list` to `::vsnprintf_(buf, count, fmt, va)`.
    - `mpaland::fctprintf(out, arg, fmt, ...)` forwards via `va_list` to `::vfctprintf(out, arg, fmt, va)` (or `using ::fctprintf;`, with `inline` wrapper preferred for uniform `"C++"` linkage and `namespace mpaland` consistency).
    - **`mpaland::sprintf(buf, fmt, ...)`**: Because upstream `v4.2.2` has no `vsprintf_`, `mpaland::sprintf` forwards via `va_list` to `::vsnprintf_(buf, static_cast<size_t>(-1), fmt, va)`. As verified in `upstream/printf/printf.c`, `sprintf_` itself calls `_vsnprintf(_out_buffer, buffer, (size_t)-1, format, va)`, making this 100% behaviorally identical to `sprintf_`.
    - `mpaland::vprintf`, `mpaland::vsnprintf`, and `mpaland::vfctprintf` directly forward to `::vprintf_`, `::vsnprintf_`, and `::vfctprintf`.
- **`_putchar` Linkage Contract**:
  - In the default build (`PRINTF_DISABLE_SUPPORT_PUTCHAR` not defined), `printf.c` compiles `printf_` and `vprintf_`, which call `extern "C" void _putchar(char)`.
  - Neither `mpaland/printf.hpp` nor `zhefeng7110.mwrap.mpaland_printf` defines `_putchar`: consumers (applications, examples, tests) must provide a single global `extern "C" void _putchar(char character)` implementation when linking the library.

### Decision 4: Smoke Testing with `mtest` (Header & Module Variants)

- **Decision**: Replace `gtest = "1.15.2"` in `mcpp.toml` `[dev-dependencies]` with `mcpplibs.mtest = "0.11.3"`, and provide two independent smoke test programs under `tests/`:
  1. `tests/header_smoke_test.cpp`: `#include <mpaland/printf.hpp>` (before `import`s) + `import std;` + `import mcpplibs.mtest;`.
  2. `tests/module_smoke_test.cpp`: `import std;` + `import mcpplibs.mtest;` + `import zhefeng7110.mwrap.mpaland_printf;`.
- **Coverage**:
  - Both suites use `mtest::UTest` cases (no `main()`) and a thread-local / global `extern "C" void _putchar(char)` capture buffer to smoke-test all **7** public APIs (`printf`, `vprintf`, `sprintf`, `snprintf`, `vsnprintf`, `fctprintf`, `vfctprintf`).
  - The header test additionally verifies that `printf`, `sprintf`, `snprintf`, `vsnprintf`, and `vprintf` are no longer defined as macros after `#include <mpaland/printf.hpp>` (e.g., via `#ifdef printf`).
- **Environment Note**:
  - `.xlings.json` specifies `mcpp = "2026.12.7.2"`, while the current environment has `2026.11.27.1` installed; `xlings install` should be run to match the project pin when executing `mcpp build` / `mcpp test`.

## 3. Consequences & Risks

- **Positive**:
  - Clean C++ ergonomics (`mpaland::printf`) with zero macro pollution for both header-only C++ users and C++23 module consumers.
  - Full backward compatibility for C users via `#include <printf.h>`.
  - Reproducible, auditable upstream `v4.2.2` vendoring via `git subtree add --squash`.
- **Risks & Mitigations**:
  - **`_putchar` unresolved symbol**: Any binary linking `printf.o` without defining `extern "C" void _putchar(char)` will fail to link. Mitigate by documenting the `_putchar` contract clearly in `README` and templates, and considering an optional `disable-putchar` feature (`PRINTF_DISABLE_SUPPORT_PUTCHAR`) in a future revision if needed.
  - **BMI / header mixing order**: Including `mpaland/printf.hpp` after `import zhefeng7110.mwrap.mpaland_printf;` fails on GCC. Mitigate by documenting include-before-import ordering in `README`.

## 4. Implementation Checklist (Next Steps)

1. Rename GitHub repository and `origin` remote to `ZheFeng7110/mpaland_printf-m`.
2. Run `git subtree add --prefix=upstream/printf --squash https://github.com/mpaland/printf.git v4.2.2`.
3. Update `.gitattributes` to add `upstream/** -text`.
4. Update `mcpp.toml` (`namespace = "zhefeng7110.mwrap"`, `name = "mpaland_printf"`, `version = "4.2.2"`, `sources`, `include_dirs`, `c_standard = "c99"`, `mcpplibs.mtest = "0.11.3"`, `[package.metadata.mwrap]`, `[[runtime.deploy]]`).
5. Implement `include/mpaland/printf.hpp` and `src/mpaland_printf.cppm` (removing placeholder `src/mylib.cppm`).
6. Implement `tests/header_smoke_test.cpp` and `tests/module_smoke_test.cpp` (removing placeholder `tests/mylib_test.cpp`).
7. Update `examples/basic/`, `templates/`, `NOTICE`, and `README.md` / `README.zh.md`, then verify with `mcpp build`, `mcpp test`, and `examples/basic`.

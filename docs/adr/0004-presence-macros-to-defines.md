# ADR 0004: Migrating Boolean Configuration Macros from `[features]` to `[defines.<MACRO>]`

> [English](0004-presence-macros-to-defines.md) · [简体中文](0004-presence-macros-to-defines.zh.md)

- **Status**: Accepted
- **Date**: 2026-12-24
- **Supersedes**: [ADR 0002](0002-boolean-macro-features.md)
- **Related ADR**: [ADR 0001](0001-mwrap-architecture.md), [ADR 0003](0003-assignable-macro-defines.md)
- **Reference**: [`upstream/printf/printf_config_template.h`](../../upstream/printf/printf_config_template.h), [`mwrap.md`](https://github.com/mcpplibs/mcpp-index/blob/main/docs/mwrap.md)
- **Upstream Toolchain Feature**: [`mcpp-community/mcpp#1096`](https://github.com/mcpp-community/mcpp/issues/1096#issuecomment-7887452275) (`mcpp >= 2026.12.20.1`, SPEC-004 §8.2)

## 1. Context

In [ADR 0002](0002-boolean-macro-features.md), the 5 boolean disable switches of upstream `mpaland/printf` (`v4.2.2`) were mapped to `[features]`:

- `disable-float` → `PRINTF_DISABLE_SUPPORT_FLOAT`
- `disable-exponential` → `PRINTF_DISABLE_SUPPORT_EXPONENTIAL`
- `disable-long-long` → `PRINTF_DISABLE_SUPPORT_LONG_LONG`
- `disable-ptrdiff-t` → `PRINTF_DISABLE_SUPPORT_PTRDIFF_T`
- `disable-putchar` → `PRINTF_DISABLE_SUPPORT_PUTCHAR`

At that time, `mcpp`'s `[defines.<MACRO>]` mechanism did not exist, and even after [ADR 0003](0003-assignable-macro-defines.md) adopted `[defines.<MACRO>]` (`mcpp >= 2026.12.9.1`) for the 4 numeric macros, assignable macros required a concrete value and could not represent an "undefined" state (passing `""` still emitted `-DMACRO=`, which satisfies `#ifdef`).

However, `[features]` is fundamentally the wrong model for `mpaland_printf`'s configuration macros:

- **`[features]` models an additive set (union)** across the dependency graph. Once any transitive dependent enables `disable-float` (or any other `disable-*` feature), it is silently merged into the single compiled `mpaland_printf` instance—the root cannot detect a conflict between "keep enabled" and "disable", nor can it override and withdraw a feature enabled by a transitive dependency.
- **`mpaland_printf`'s macro configurations are globally unique** for the single compiled library instance in a build graph. Each switch must have one consistent state (defined or undefined) across the graph, requiring **`defines`' arbitration mechanism** (`define-decision` / `define-conflict` with root-level decision authority).

Starting in **`mcpp 2026.12.20.1`** ([`mcpp#1096`](https://github.com/mcpp-community/mcpp/issues/1096#issuecomment-7887452275), SPEC-004 §8.2), `[defines.<MACRO>]` supports `default = false`, which adds "undefined" to the macro's value domain. A dependency edge may write `MACRO = false` to keep the macro undefined, and "undefined" participates in the exact same equality-merge and conflict-arbitration rules as every other value.

## 2. Decision

Remove the `[features]` table completely, migrate all 5 boolean configuration macros to `[defines.<MACRO>]` with **`scope = "private"`**, expose the effective values of **all 9 configuration macros** (both the 5 switches here and the 4 numeric macros from [ADR 0003](0003-assignable-macro-defines.md)) as `inline constexpr` variables via the `mwrap` macro-mapping module, and raise the minimum toolchain requirement to `mcpp >= 2026.12.20.1`.

### 2.1 `[defines.<MACRO>]` Mapping

In `mcpp.toml`, replace `[features]` with the following declarations and update `[package] mcpp = ">=2026.12.20.1"`:

```toml
[defines.PRINTF_DISABLE_SUPPORT_FLOAT]
type    = "integer"
default = false
min     = 1
max     = 1
scope   = "private"

[defines.PRINTF_DISABLE_SUPPORT_EXPONENTIAL]
type    = "integer"
default = false
min     = 1
max     = 1
scope   = "private"

[defines.PRINTF_DISABLE_SUPPORT_LONG_LONG]
type    = "integer"
default = false
min     = 1
max     = 1
scope   = "private"

[defines.PRINTF_DISABLE_SUPPORT_PTRDIFF_T]
type    = "integer"
default = false
min     = 1
max     = 1
scope   = "private"

[defines.PRINTF_DISABLE_SUPPORT_PUTCHAR]
type    = "integer"
default = false
min     = 1
max     = 1
scope   = "private"
```

Design notes:

- **Why `type = "integer"`, `min = 1`, `max = 1`, and `default = false`**:
  - Under SPEC-004 §8.2 (`mcpp >= 2026.12.20.1`), `type` must be `integer`, `string`, or `enum`, and dependency-edge values must be a TOML integer, string, or `false` (`true` is not accepted).
  - Setting `default = false` keeps each macro undefined by default (matching upstream `mpaland/printf` defaults where all features are enabled). When resolved to `false`, `mcpp` emits no `-D` flag and removes any existing `-D`/`/D` of the same name.
  - Because [`upstream/printf/printf.c`](../../upstream/printf/printf.c) checks all 5 macros with `#ifndef`, defining `-DPRINTF_DISABLE_SUPPORT_*=0` would still be treated by the C preprocessor as *defined* (disabled). Constraining `integer` to `min = 1, max = 1` prevents that footgun and enforces a strict two-state domain: `false` (undefined → enabled) vs `1` (defined → disabled). Any other value (such as `0` or `2`) is rejected with `define-value`.
- **Why `scope = "private"` (matching [ADR 0003](0003-assignable-macro-defines.md))**:
  - Keeping all 9 configuration macros `scope = "private"` prevents `-DPRINTF_*` command-line macros from leaking into consumer translation units, avoiding preprocessor pollution and unnecessary downstream BMI invalidation.
  - The `-D` flags apply strictly to `mpaland_printf`'s own compilation units (`upstream/printf/printf.c`, `src/mpaland_printf.cppm`, and the macro-mapping module `src/macros.cppm`).
- **Arbitration & Conflict Semantics**:
  - With equality as the only merge rule and `false` as a first-class value in the domain:
    - If one transitive dependency requests `PRINTF_DISABLE_SUPPORT_FLOAT = 1` and another requests `PRINTF_DISABLE_SUPPORT_FLOAT = false` with no root decision, the build fails deterministically with `define-conflict`.
    - If the root, a selected workspace member, or `[workspace.dependencies]` decides `PRINTF_DISABLE_SUPPORT_FLOAT = false` (or `1`), that decision overrides conflicting transitive requests with a `define/decision` note.
    - Two conflicting decisions fail with `define-decision`.

### 2.2 Exporting Resolved Macro Values via the `mwrap` Macro-Mapping Module

Because all 9 configuration macros are `scope = "private"`, downstream C++23 consumers that need to inspect the effective configuration read them as global `inline constexpr` variables rather than preprocessor macros.

Per [`mwrap.md`](https://github.com/mcpplibs/mcpp-index/blob/main/docs/mwrap.md) (*Public interfaces and macros*):
- The macro-mapping module is named `<root>.macros` (`zhefeng7110.mwrap.mpaland_printf.macros`, in `src/macros.cppm`; note the plural `macros` spelling in `mwrap.md`).
- The exported constants live in namespace `mpaland_printf::macros`, retaining the original upstream macro names.
- This applies uniformly to **both** the 5 boolean switches in this ADR and the 4 numeric macros from [ADR 0003](0003-assignable-macro-defines.md):

| Macro | Exported `inline constexpr` Constant | Type | Default |
|---|---|---|---|
| `PRINTF_DISABLE_SUPPORT_FLOAT` | `mpaland_printf::macros::PRINTF_DISABLE_SUPPORT_FLOAT` | `bool` | `false` |
| `PRINTF_DISABLE_SUPPORT_EXPONENTIAL` | `mpaland_printf::macros::PRINTF_DISABLE_SUPPORT_EXPONENTIAL` | `bool` | `false` |
| `PRINTF_DISABLE_SUPPORT_LONG_LONG` | `mpaland_printf::macros::PRINTF_DISABLE_SUPPORT_LONG_LONG` | `bool` | `false` |
| `PRINTF_DISABLE_SUPPORT_PTRDIFF_T` | `mpaland_printf::macros::PRINTF_DISABLE_SUPPORT_PTRDIFF_T` | `bool` | `false` |
| `PRINTF_DISABLE_SUPPORT_PUTCHAR` | `mpaland_printf::macros::PRINTF_DISABLE_SUPPORT_PUTCHAR` | `bool` | `false` |
| `PRINTF_NTOA_BUFFER_SIZE` | `mpaland_printf::macros::PRINTF_NTOA_BUFFER_SIZE` | `unsigned int` | `32U` |
| `PRINTF_FTOA_BUFFER_SIZE` | `mpaland_printf::macros::PRINTF_FTOA_BUFFER_SIZE` | `unsigned int` | `32U` |
| `PRINTF_DEFAULT_FLOAT_PRECISION` | `mpaland_printf::macros::PRINTF_DEFAULT_FLOAT_PRECISION` | `unsigned int` | `6U` |
| `PRINTF_MAX_FLOAT` | `mpaland_printf::macros::PRINTF_MAX_FLOAT` | `double` | `1e9` |

Implementation note for `src/macros.cppm`:
- Inside `src/macros.cppm`, each active macro must first be captured into an internal `constexpr` variable and then `#undef`'d before declaring the exported `inline constexpr` variable of the same name; otherwise the preprocessor expands the macro name on the left-hand side of the declaration.
- Because SPEC-004 §8.2 guarantees that non-`false` assignable macros are always passed as `-DNAME=text` to the package's own compilation units (including defaults), all 4 numeric macros from ADR 0003 are always defined when compiling `src/macros.cppm`.

```cpp
module;
// Capture private defines before #undef so exported names are not macro-expanded.
#ifdef PRINTF_DISABLE_SUPPORT_FLOAT
constexpr bool k_disable_support_float = true;
#undef PRINTF_DISABLE_SUPPORT_FLOAT
#else
constexpr bool k_disable_support_float = false;
#endif
// ... same pattern for the other 4 PRINTF_DISABLE_SUPPORT_* macros ...

constexpr unsigned int k_ntoa_buffer_size = PRINTF_NTOA_BUFFER_SIZE;
#undef PRINTF_NTOA_BUFFER_SIZE
constexpr unsigned int k_ftoa_buffer_size = PRINTF_FTOA_BUFFER_SIZE;
#undef PRINTF_FTOA_BUFFER_SIZE
constexpr unsigned int k_default_float_precision = PRINTF_DEFAULT_FLOAT_PRECISION;
#undef PRINTF_DEFAULT_FLOAT_PRECISION
constexpr double k_max_float = PRINTF_MAX_FLOAT;
#undef PRINTF_MAX_FLOAT

export module zhefeng7110.mwrap.mpaland_printf.macros;

export namespace mpaland_printf::macros {

inline constexpr bool PRINTF_DISABLE_SUPPORT_FLOAT       = k_disable_support_float;
// ...
inline constexpr unsigned int PRINTF_NTOA_BUFFER_SIZE        = k_ntoa_buffer_size;
inline constexpr unsigned int PRINTF_FTOA_BUFFER_SIZE        = k_ftoa_buffer_size;
inline constexpr unsigned int PRINTF_DEFAULT_FLOAT_PRECISION = k_default_float_precision;
inline constexpr double       PRINTF_MAX_FLOAT               = k_max_float;

} // namespace mpaland_printf::macros
```

### 2.3 Impact on Wrapper Guards and Tests

Because `scope = "private"` keeps `-D` flags out of consumer compilation units:

- **`src/mpaland_printf.cppm` (module consumers)**: compiled as part of `mpaland_printf` itself, so `#ifndef PRINTF_DISABLE_SUPPORT_PUTCHAR` continues to see the private define and omits exporting `mpaland::printf` / `mpaland::vprintf` when set to `1`.
- **`include/mpaland/printf.hpp` and `upstream/printf/printf.h` (C++ header & C consumers) — Known Limitation**: when included directly by a downstream translation unit, a `scope = "private"` macro is **not** visible to that consumer TU (and upstream `printf.h` also unconditionally declares `printf_` / `vprintf_` without `#ifndef PRINTF_DISABLE_SUPPORT_PUTCHAR`). The `#ifndef PRINTF_DISABLE_SUPPORT_PUTCHAR` guard still works when `printf.hpp` is included from `src/mpaland_printf.cppm`'s GMF, but against a `PRINTF_DISABLE_SUPPORT_PUTCHAR = 1` build, direct C++ header consumers must not call `mpaland::printf` / `mpaland::vprintf` (linking fails on undefined `::vprintf_`) and external C consumers must not call `printf` / `vprintf` (linking fails on undefined `printf_` / `vprintf_`). This is accepted as a **known limitation** rather than generating a config header; consumers using `PRINTF_DISABLE_SUPPORT_PUTCHAR = 1` are **recommended to use the C++23 module** (`import zhefeng7110.mwrap.mpaland_printf;`).
- **Smoke tests (`tests/`)**: [`tests/header_smoke_test.cpp`](../../tests/header_smoke_test.cpp#L118-L125), [`tests/module_smoke_test.cpp`](../../tests/module_smoke_test.cpp#L115-L122), and [`tests/c_smoke_test.c`](../../tests/c_smoke_test.c) currently check `#ifdef PRINTF_DISABLE_SUPPORT_*` directly; once switched to `scope = "private"`, C++ tests should inspect `mpaland_printf::macros::*` instead of preprocessor macros.

### 2.4 Consumer Usage

Downstream packages configure all 9 macros uniformly under `defines`:

```toml
[dependencies]
zhefeng7110.mwrap.mpaland_printf = { version = "<next-version>", defines = { PRINTF_DISABLE_SUPPORT_PUTCHAR = 1, PRINTF_DISABLE_SUPPORT_FLOAT = false, PRINTF_NTOA_BUFFER_SIZE = 64, PRINTF_DEFAULT_FLOAT_PRECISION = 2, PRINTF_MAX_FLOAT = "1e6" } }
```

And read effective values in C++23 via:

```cpp
import zhefeng7110.mwrap.mpaland_printf.macros;

namespace pm = mpaland_printf::macros;
static_assert(!pm::PRINTF_DISABLE_SUPPORT_FLOAT);
static_assert(pm::PRINTF_NTOA_BUFFER_SIZE == 64U);
```

Use `mcpp why defines` to inspect the resolved state (`false` when undefined, or the rendered value) and origin (`default`, `decision`, `request`) of every macro.

## 3. Consequences & Follow-up

- **Benefits**:
  - Replaces the mismatched additive `[features]` model with `defines`' globally unique arbitration model, eliminating silent transitive disabling and allowing root projects to explicitly keep macros undefined (`false`).
  - Unifies all 9 compile-time configuration macros from `printf_config_template.h` under `[defines.<MACRO>]` with `scope = "private"`, preventing `-D` macro leakage and consumer BMI invalidation.
  - Exposes all 9 effective configuration values cleanly to C++23 consumers as `inline constexpr` variables via `zhefeng7110.mwrap.mpaland_printf.macros` (`mwrap.md`).
- **Breaking Changes & Requirements**:
  - Minimum `mcpp` version moves from `>=2026.12.9.1` to **`>=2026.12.20.1`**.
  - Downstream consumers using `features = ["disable-*"]` or `--features mpaland_printf/disable-*` must migrate to `defines = { PRINTF_DISABLE_SUPPORT_* = 1 }` (and may explicitly pass `= false` to assert/lock the enabled state).
  - Downstream C++ consumers and internal tests can no longer rely on `#ifdef PRINTF_DISABLE_SUPPORT_*` propagating from `mpaland_printf`.
- **Known Limitations**:
  - Under `PRINTF_DISABLE_SUPPORT_PUTCHAR = 1`, direct `#include <mpaland/printf.hpp>` C++ consumers and `#include <printf.h>` C consumers do not see the `scope = "private"` macro (and upstream `printf.h` declares `printf_` / `vprintf_` unconditionally), so they must not call `mpaland::printf` / `mpaland::vprintf` (fails to link on undefined `::vprintf_`) or `printf` / `vprintf` (fails to link on undefined `printf_` / `vprintf_`). Use the C++23 module (`import zhefeng7110.mwrap.mpaland_printf;`) instead when disabling `_putchar`.
- **Implementation Checklist** (deferred beyond this ADR-only change):
  1. Bump `.xlings.json` and `[package] mcpp` in `mcpp.toml` to `2026.12.20.1` / `>=2026.12.20.1`.
  2. Remove `[features]` from `mcpp.toml` and add the 5 `[defines.PRINTF_DISABLE_SUPPORT_*]` tables (`scope = "private"`).
  3. Add `src/macros.cppm` exporting `zhefeng7110.mwrap.mpaland_printf.macros` with `inline constexpr` constants for all 9 macros (ADR 0003 + ADR 0004), and add it to `[build] sources`.
  4. Update `tests/header_smoke_test.cpp` and `tests/module_smoke_test.cpp` to read `mpaland_printf::macros::*`, and update `tests/c_smoke_test.c` for `scope = "private"`.
  5. Update configuration documentation in `README.md`, `README.zh.md`, and `README.zh.hant.md` (including the known `PRINTF_DISABLE_SUPPORT_PUTCHAR = 1` header limitation and module recommendation), and prepare release version / `CHANGELOG*.md`.
  6. Verify default build, disabled builds (`= 1`, including `PRINTF_DISABLE_SUPPORT_PUTCHAR = 1` without `_putchar`), explicit `= false` decision overrides, `define-conflict` refusal, exported `macros` constants, and `mcpp why defines` output.

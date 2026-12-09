# ADR 0003: Mapping Numeric Configuration Macros to `mcpp` `[defines.<MACRO>]`

> [English](0003-assignable-macro-defines.md) · [简体中文](0003-assignable-macro-defines.zh.md)

- **Status**: Accepted
- **Date**: 2026-12-09
- **Related ADR**: [ADR 0001](0001-mwrap-architecture.md), [ADR 0002](0002-boolean-macro-features.md)
- **Reference**: [`upstream/printf/printf_config_template.h`](../../upstream/printf/printf_config_template.h)
- **Upstream Toolchain Feature**: [`mcpp-community/mcpp#1066`](https://github.com/mcpp-community/mcpp/issues/1066) / [`mcpp-community/mcpp#1067`](https://github.com/mcpp-community/mcpp/pull/1067) (`mcpp >= 2026.12.9.1`, SPEC-004 §8.2)

## 1. Context

In [ADR 0002](0002-boolean-macro-features.md), the 5 boolean disable switches of upstream `mpaland/printf` (`v4.2.2`) were mapped to `[features]`, while the remaining 4 numeric value macros were deferred pending `mcpp#1066`:

- `PRINTF_NTOA_BUFFER_SIZE` (default `32U`)
- `PRINTF_FTOA_BUFFER_SIZE` (default `32U`)
- `PRINTF_DEFAULT_FLOAT_PRECISION` (default `6U`)
- `PRINTF_MAX_FLOAT` (default `1e9`)

Starting in `mcpp 2026.12.9.1` (SPEC-004 §8.2), libraries can declare assignable macros via `[defines.<MACRO>]` (`type` of `integer`, `string`, or `enum`, with `default`, optional `suffix`/`min`/`max`/`values`, and `scope` of `interface` or `private`). Downstream dependency edges assign values via `defines = { MACRO = value }`. Equality is the only merge; root, selected workspace members, and `[workspace.dependencies]` act as decisions, while transitive dependency edges act as requests, and conflicts are refused deterministically (`define-decision` / `define-conflict`).

## 2. Decision

### 2.1 `[defines.<MACRO>]` Mapping

Declare all 4 remaining numeric configuration macros in `mcpp.toml` and record `[package] mcpp = ">=2026.12.9.1"` per SPEC-004 §8.2:

```toml
[defines.PRINTF_NTOA_BUFFER_SIZE]
type    = "integer"
default = 32
suffix  = "U"
min     = 1
scope   = "private"

[defines.PRINTF_FTOA_BUFFER_SIZE]
type    = "integer"
default = 32
suffix  = "U"
min     = 1
scope   = "private"

[defines.PRINTF_DEFAULT_FLOAT_PRECISION]
type    = "integer"
default = 6
suffix  = "U"
min     = 0
scope   = "private"

[defines.PRINTF_MAX_FLOAT]
type    = "string"
default = "1e9"
scope   = "private"
```

Design notes:

- **Integer suffix & bounds**:
  - `PRINTF_NTOA_BUFFER_SIZE` and `PRINTF_FTOA_BUFFER_SIZE` use `suffix = "U"` to match upstream's `32U` and `min = 1` to prevent invalid zero-length C99 stack arrays (`char buf[PRINTF_*_BUFFER_SIZE]`). No artificial `max` is imposed so consumers can size buffers to their own stack budget.
  - `PRINTF_DEFAULT_FLOAT_PRECISION` uses `suffix = "U"` (matching `6U`) and `min = 0` (`0U` is valid in `upstream/printf/printf.c`).
- **Floating-point literal (`PRINTF_MAX_FLOAT`)**:
  - `mcpp`'s assignable macro types are `integer`, `string`, and `enum`. Because `PRINTF_MAX_FLOAT` is a C floating-point literal (`1e9`), it is declared with `type = "string"` and `default = "1e9"`. Per SPEC-004 §8.2, `string` values render verbatim as `-DPRINTF_MAX_FLOAT=1e9` and reject whitespace (`define-value`).
- **Private scope (`scope = "private"`)**:
  - None of these 4 macros are referenced in `upstream/printf/printf.h`, `include/mpaland/printf.hpp`, or `src/mpaland_printf.cppm`; they only affect `upstream/printf/printf.c`. Marking them `scope = "private"` keeps the `-D` flags scoped to `mpaland_printf`'s own compilation units without leaking into consumer command lines or invalidating consumer BMIs.
- **`PRINTF_INCLUDE_CONFIG_H` intentionally omitted**:
  - Upstream's `PRINTF_INCLUDE_CONFIG_H` / `printf_config.h` mechanism relies on consumer include paths flowing into the library's compilation unit, which violates `mcpp`'s package boundary (SPEC-004 §9 #6). All 9 functional macros from `printf_config_template.h` are now covered by `[features]` (5 boolean switches) and `[defines.<MACRO>]` (4 numeric values).

### 2.2 Consumer Usage

Downstream packages configure the library on the dependency edge:

```toml
[dependencies]
zhefeng7110.mwrap.mpaland_printf = { version = "4.2.2.1", features = ["disable-putchar"], defines = { PRINTF_NTOA_BUFFER_SIZE = 64, PRINTF_DEFAULT_FLOAT_PRECISION = 2, PRINTF_MAX_FLOAT = "1e6" } }
```

Resolved macro values and their origins (`default`, `decision`, `request`) can be inspected with `mcpp why defines`.

## 3. Consequences

- All 9 compile-time configuration macros of `mpaland/printf` `v4.2.2` are now natively supported without forking or patching upstream sources.
- Packages consuming `zhefeng7110.mwrap.mpaland_printf` with this change require `mcpp >= 2026.12.9.1`.

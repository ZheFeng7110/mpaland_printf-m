# ADR 0002: Mapping Boolean Configuration Macros to `mcpp` `[features]`

> [English](0002-boolean-macro-features.md) · [简体中文](0002-boolean-macro-features.zh.md)

- **Status**: Superseded by [ADR 0004](0004-presence-macros-to-defines.md)
- **Date**: 2026-12-08
- **Related ADR**: [ADR 0001](0001-mwrap-architecture.md), [ADR 0004](0004-presence-macros-to-defines.md)
- **Reference**: [`upstream/printf/printf_config_template.h`](../../upstream/printf/printf_config_template.h)
- **Upstream Toolchain Issue**: [`mcpp-community/mcpp#1066`](https://github.com/mcpp-community/mcpp/issues/1066)

> [!NOTE]
> This ADR has been superseded by [ADR 0004](0004-presence-macros-to-defines.md). Because `[features]` models an additive union while `mpaland_printf`'s configuration macros are globally unique, all 5 boolean macros are migrated to `[defines.<MACRO>]` with `default = false` (supported since `mcpp 2026.12.20.1`, [`mcpp#1096`](https://github.com/mcpp-community/mcpp/issues/1096#issuecomment-7887452275)). The original text is retained below for historical context.

## 1. Context

Upstream `mpaland/printf` (`v4.2.2`) provides two categories of compile-time configuration macros in [`upstream/printf/printf_config_template.h`](../../upstream/printf/printf_config_template.h), along with the `PRINTF_INCLUDE_CONFIG_H` / `printf_config.h` mechanism:

1. **Boolean disable switches (5 macros)**:
   - `PRINTF_DISABLE_SUPPORT_FLOAT`: disables floating-point conversions (`%f`, `%F`, `%e`, `%E`, `%g`, `%G`)
   - `PRINTF_DISABLE_SUPPORT_EXPONENTIAL`: disables exponential floating-point notation (`%e`, `%E`, `%g`, `%G`)
   - `PRINTF_DISABLE_SUPPORT_LONG_LONG`: disables `long long` conversions (`%lld`, `%llu`, `%llx`, etc.)
   - `PRINTF_DISABLE_SUPPORT_PTRDIFF_T`: disables `ptrdiff_t` conversion (`%t`)
   - `PRINTF_DISABLE_SUPPORT_PUTCHAR`: omits `printf()` and `vprintf()` so consumers using only `sprintf`/`snprintf`/`fctprintf` do not need to define `_putchar()`
2. **Numeric value macros (4 macros)**:
   - `PRINTF_NTOA_BUFFER_SIZE` (default `32U`)
   - `PRINTF_FTOA_BUFFER_SIZE` (default `32U`)
   - `PRINTF_DEFAULT_FLOAT_PRECISION` (default `6U`)
   - `PRINTF_MAX_FLOAT` (default `1e9`)

Under `mcpp`'s manifest specification (SPEC-004 `docs/specs/manifest-semantics.md` §9 #6 and `docs/06-features-and-capabilities.md`):
- Consumer `defines` and `include_dirs` are prohibited from flowing into external dependency compilation units, so downstream projects cannot pass `-D...` or `printf_config.h` into `mpaland_printf`.
- `mcpp`'s `[features]` follows a Cargo-style additive boolean model and does not yet support passing arbitrary numeric macro values from downstream consumers (tracked in [`mcpp-community/mcpp#1066`](https://github.com/mcpp-community/mcpp/issues/1066)).

## 2. Decision

Until `mcpp` supports parameterized dependency options with top-level conflict override, this wrapper will map **all 5 boolean configuration macros** to `mcpp.toml` `[features]`, while deferring numeric value macros.

### 2.1 `[features]` Mapping

Following SPEC-004 §5.1 kebab-case naming conventions for Cargo-inherited surfaces (`[features]`), `mcpp.toml` will declare the following features with `default = []` (preserving upstream defaults):

```toml
[features]
default             = []
disable-float       = { defines = ["PRINTF_DISABLE_SUPPORT_FLOAT"] }
disable-exponential = { defines = ["PRINTF_DISABLE_SUPPORT_EXPONENTIAL"] }
disable-long-long   = { defines = ["PRINTF_DISABLE_SUPPORT_LONG_LONG"] }
disable-ptrdiff-t   = { defines = ["PRINTF_DISABLE_SUPPORT_PTRDIFF_T"] }
disable-putchar     = { defines = ["PRINTF_DISABLE_SUPPORT_PUTCHAR"] }
```

Downstream consumers can enable them via:
- `mcpp.toml`: `zhefeng7110.mwrap.mpaland_printf = { version = "4.2.2", features = ["disable-putchar", "disable-float"] }`
- CLI: `mcpp build --features mpaland_printf/disable-putchar`

### 2.2 Deferral of Numeric Macros

- Ad-hoc discrete numeric presets (such as `ntoa-buf-64` or `max-float-1e12`) will not be added to `[features]`, avoiding feature-matrix bloat and macro redefinition conflicts across dependents.
- Until `mcpp#1066` is resolved, users requiring custom numeric values can use a local `path` dependency or fork and set `[build] defines` directly in the package's `mcpp.toml`.

### 2.3 Wrapper Guard for `PRINTF_DISABLE_SUPPORT_PUTCHAR`

In [`upstream/printf/printf.c`](../../upstream/printf/printf.c#L100), defining `PRINTF_DISABLE_SUPPORT_PUTCHAR` omits the definitions of `printf_` and `vprintf_` (while [`upstream/printf/printf.h`](../../upstream/printf/printf.h#L64) only notes this in comments).

Accordingly, when implementing `disable-putchar`, [`include/mpaland/printf.hpp`](../../include/mpaland/printf.hpp) and [`src/mpaland_printf.cppm`](../../src/mpaland_printf.cppm) **must** guard `mpaland::printf` and `mpaland::vprintf` with `#ifndef PRINTF_DISABLE_SUPPORT_PUTCHAR` so that enabling `disable-putchar` does not export or reference an undefined `::vprintf_` symbol.

## 3. Consequences & Follow-up

- **Benefits**:
  - Embedded and size-constrained consumers can disable float, exponential notation, `long long`, `ptrdiff_t`, and `_putchar` via standard `mcpp` features without modifying upstream sources.
  - Fulfills the `disable-putchar` follow-up noted in ADR 0001.
- **Additive Feature Semantics**:
  - Because `mcpp` `[features]` are additive across the dependency graph, if any transitive dependent enables a `disable-*` feature (e.g., `disable-float`), it applies to the shared `mpaland_printf` instance in that build graph.
- **Implementation Checklist**:
  1. Add `[features]` to `mcpp.toml`.
  2. Guard `mpaland::printf` and `mpaland::vprintf` with `#ifndef PRINTF_DISABLE_SUPPORT_PUTCHAR` in `include/mpaland/printf.hpp` and `src/mpaland_printf.cppm`.
  3. Add build/test verification for feature-gated builds (such as `disable-putchar` without `_putchar`).

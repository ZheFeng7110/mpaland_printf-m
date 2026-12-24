# ADR 0002：将 bool 型配置宏映射为 `mcpp` `[features]`

> [English](0002-boolean-macro-features.md) · [简体中文](0002-boolean-macro-features.zh.md)

- **状态**：已被 [ADR 0004](0004-presence-macros-to-defines.zh.md) 取代（Superseded）
- **日期**：2026-12-08
- **关联决策**：[ADR 0001](0001-mwrap-architecture.zh.md)、[ADR 0004](0004-presence-macros-to-defines.zh.md)
- **参考文件**：[`upstream/printf/printf_config_template.h`](../../upstream/printf/printf_config_template.h)
- **上游工具链议题**：[`mcpp-community/mcpp#1066`](https://github.com/mcpp-community/mcpp/issues/1066)

> [!NOTE]
> 本 ADR 已被 [ADR 0004](0004-presence-macros-to-defines.zh.md) 取代。由于 `[features]` 表示可加集合，而 `mpaland_printf` 的宏配置是全局唯一的，全部 5 个 bool 型宏将迁移为 `[defines.<MACRO>]` 并使用 `default = false` 保持未定义（`mcpp 2026.12.20.1` 支持，[`mcpp#1096`](https://github.com/mcpp-community/mcpp/issues/1096#issuecomment-7887452275)）。下文保留原始记录供历史追溯。

## 1. 背景

上游 `mpaland/printf`（`v4.2.2`）在 [`upstream/printf/printf_config_template.h`](../../upstream/printf/printf_config_template.h) 中提供了两类编译期宏配置，以及基于 `PRINTF_INCLUDE_CONFIG_H` / `printf_config.h` 的头文件配置机制：

1. **Bool 型开关宏（5 个）**：
   - `PRINTF_DISABLE_SUPPORT_FLOAT`：禁用浮点格式化（`%f`、`%F`、`%e`、`%E`、`%g`、`%G`）
   - `PRINTF_DISABLE_SUPPORT_EXPONENTIAL`：禁用指数浮点记法（`%e`、`%E`、`%g`、`%G`）
   - `PRINTF_DISABLE_SUPPORT_LONG_LONG`：禁用 `long long` 类型（`%lld`、`%llu`、`%llx` 等）
   - `PRINTF_DISABLE_SUPPORT_PTRDIFF_T`：禁用 `ptrdiff_t` 类型（`%t`）
   - `PRINTF_DISABLE_SUPPORT_PUTCHAR`：移除 `printf()` 与 `vprintf()` 实现，使仅使用 `sprintf`/`snprintf`/`fctprintf` 等函数的场景无需提供 `_putchar()`
2. **数值参数型宏（4 个）**：
   - `PRINTF_NTOA_BUFFER_SIZE`（默认 `32U`）
   - `PRINTF_FTOA_BUFFER_SIZE`（默认 `32U`）
   - `PRINTF_DEFAULT_FLOAT_PRECISION`（默认 `6U`）
   - `PRINTF_MAX_FLOAT`（默认 `1e9`）

在当前 `mcpp` 架构规范（SPEC-004 `docs/specs/manifest-semantics.md` §9 第 6 条与 `docs/06-features-and-capabilities.md`）下：
- 消费方的 `defines` 与 `include_dirs` **禁止**流入外部依赖包的编译单元，因此下游无法通过自身的 `[build] defines` 或 `printf_config.h` 来配置 `mpaland_printf`。
- `mcpp` 的 `[features]` 采用 Cargo 风格的可加性（additive）布尔门控模型，尚不支持下游向依赖包的宏传入任意数值（相关需求已提交至 [`mcpp-community/mcpp#1066`](https://github.com/mcpp-community/mcpp/issues/1066)）。

## 2. 决策

在 `mcpp` 正式支持“下游给依赖包的宏设置任意数值（及冲突覆写仲裁）”之前，本仓库先将 **5 个 bool 型配置宏**完整映射为 `mcpp.toml` 的 `[features]`，暂不为数值参数型宏引入离散档位特性。

### 2.1 `[features]` 映射方案

遵循 SPEC-004 §5.1 对 Cargo 继承面（`[features]`）的 kebab-case 命名规约，在 `mcpp.toml` 中声明如下特性，`default` 保持为空（与上游默认全部启用一致）：

```toml
[features]
default             = []
disable-float       = { defines = ["PRINTF_DISABLE_SUPPORT_FLOAT"] }
disable-exponential = { defines = ["PRINTF_DISABLE_SUPPORT_EXPONENTIAL"] }
disable-long-long   = { defines = ["PRINTF_DISABLE_SUPPORT_LONG_LONG"] }
disable-ptrdiff-t   = { defines = ["PRINTF_DISABLE_SUPPORT_PTRDIFF_T"] }
disable-putchar     = { defines = ["PRINTF_DISABLE_SUPPORT_PUTCHAR"] }
```

下游消费方可通过以下任一方式启用：
- 在 `mcpp.toml` 中配置：`zhefeng7110.mwrap.mpaland_printf = { version = "4.2.2", features = ["disable-putchar", "disable-float"] }`
- 在构建命令中指定：`mcpp build --features mpaland_printf/disable-putchar`

### 2.2 数值型宏的暂缓策略

- 不在 `[features]` 中预置 `ntoa-buf-64`、`max-float-1e12` 等离散数值档位，避免特性列表膨胀以及多依赖选择不同档位时的宏重定义冲突。
- 在 `mcpp#1066` 落地前，确有自定义数值宏需求的用户可通过本地 `path` 依赖或 Fork 方式，直接在包自身的 `[build] defines` 中设置对应宏值。

### 2.3 封装层对 `PRINTF_DISABLE_SUPPORT_PUTCHAR` 的条件裁剪

在 [`upstream/printf/printf.c`](../../upstream/printf/printf.c#L100) 中，定义 `PRINTF_DISABLE_SUPPORT_PUTCHAR` 会跳过 `printf_` 与 `vprintf_` 函数的编译实现（[`upstream/printf/printf.h`](../../upstream/printf/printf.h#L64) 仅保留了注释说明）。

因此，在落地 `disable-putchar` 特性时，[`include/mpaland/printf.hpp`](../../include/mpaland/printf.hpp) 与 [`src/mpaland_printf.cppm`](../../src/mpaland_printf.cppm) **必须**同步使用 `#ifndef PRINTF_DISABLE_SUPPORT_PUTCHAR` 对 `mpaland::printf` 和 `mpaland::vprintf` 做条件定义与条件导出，避免在启用 `disable-putchar` 时引用未定义的 `::vprintf_` 导致链接错误。

## 3. 影响与注意事项

- **正面收益**：
  - 嵌入式与精简构建场景下，用户无需修改上游源码即可通过标准 `mcpp` feature 裁剪浮点、指数记法、`long long`、`ptrdiff_t` 与 `_putchar` 依赖。
  - 为 ADR 0001 中预留的 `disable-putchar` 需求给出统一落地方案。
- **可加性特性语义提示**：
  - 由于 `mcpp` 的 `[features]` 是可加性并集模型，若同一依赖图中任意一个传递依赖开启了 `disable-*`（例如 `disable-float`），该宏会对整个图中的 `mpaland_printf` 实例生效。
- **后续实施清单**：
  1. 在 `mcpp.toml` 中添加上述 `[features]` 定义。
  2. 在 `include/mpaland/printf.hpp` 与 `src/mpaland_printf.cppm` 中为 `mpaland::printf`、`mpaland::vprintf` 增加 `#ifndef PRINTF_DISABLE_SUPPORT_PUTCHAR` 保护。
  3. 补充针对 `disable-putchar`（无 `_putchar` 实现）等特性的构建与测试验证。

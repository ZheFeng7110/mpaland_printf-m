# ADR 0003：将数值型配置宏映射为 `mcpp` `[defines.<MACRO>]`

> [English](0003-assignable-macro-defines.md) · [简体中文](0003-assignable-macro-defines.zh.md)

- **状态**：已采纳（Accepted）
- **日期**：2026-12-09
- **关联决策**：[ADR 0001](0001-mwrap-architecture.zh.md)、[ADR 0002](0002-boolean-macro-features.zh.md)
- **参考文件**：[`upstream/printf/printf_config_template.h`](../../upstream/printf/printf_config_template.h)
- **上游工具链特性**：[`mcpp-community/mcpp#1066`](https://github.com/mcpp-community/mcpp/issues/1066) / [`mcpp-community/mcpp#1067`](https://github.com/mcpp-community/mcpp/pull/1067)（`mcpp >= 2026.12.9.1`，SPEC-004 §8.2）

## 1. 背景

在 [ADR 0002](0002-boolean-macro-features.zh.md) 中，上游 `mpaland/printf`（`v4.2.2`）的 5 个 bool 型开关宏已映射为 `[features]`，而剩余的 4 个数值参数型宏因等待 `mcpp#1066` 落地而暂缓：

- `PRINTF_NTOA_BUFFER_SIZE`（默认 `32U`）
- `PRINTF_FTOA_BUFFER_SIZE`（默认 `32U`）
- `PRINTF_DEFAULT_FLOAT_PRECISION`（默认 `6U`）
- `PRINTF_MAX_FLOAT`（默认 `1e9`）

自 `mcpp 2026.12.9.1`（SPEC-004 §8.2）起，库可通过 `[defines.<MACRO>]` 声明可赋值宏（`type` 支持 `integer`/`string`/`enum`，`default` 必填，整数支持 `suffix`/`min`/`max`，枚举支持 `values`，`scope` 可选 `interface` 或 `private`）。消费方在依赖边通过 `defines = { MACRO = value }` 赋值；一次构建仅按相等值合并，根包、选中的工作空间成员及 `[workspace.dependencies]` 做出决定，其余传递依赖边为请求，冲突时直接拒绝（`define-decision` / `define-conflict`）。

## 2. 决策

### 2.1 `[defines.<MACRO>]` 映射方案

按 SPEC-004 §8.2，在 `mcpp.toml` 中声明剩余 4 个数值型配置宏，并在 `[package]` 中声明 `mcpp = ">=2026.12.9.1"`：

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

设计要点：

- **整数后缀与下界**：
  - `PRINTF_NTOA_BUFFER_SIZE` 与 `PRINTF_FTOA_BUFFER_SIZE` 设置 `suffix = "U"` 以与上游 `32U` 保持一致，并设置 `min = 1` 防止在 C99 中生成非法的零长度栈数组（`char buf[PRINTF_*_BUFFER_SIZE]`）；不人为限制 `max`，由消费方按自身栈预算决定。
  - `PRINTF_DEFAULT_FLOAT_PRECISION` 设置 `suffix = "U"`（对应 `6U`）与 `min = 0`（`0U` 在 `upstream/printf/printf.c` 中合法）。
- **浮点字面量（`PRINTF_MAX_FLOAT`）**：
  - `mcpp` 的可赋值宏类型仅包含 `integer`、`string`、`enum`。因 `PRINTF_MAX_FLOAT` 为 C 浮点字面量（`1e9`），采用 `type = "string"`、`default = "1e9"`。按 SPEC-004 §8.2，`string` 会原样渲染为 `-DPRINTF_MAX_FLOAT=1e9`，且自动拒绝含空白的非法值（`define-value`）。
- **私有作用域（`scope = "private"`）**：
  - 这 4 个宏仅在 `upstream/printf/printf.c` 中使用，`upstream/printf/printf.h`、`include/mpaland/printf.hpp` 与 `src/mpaland_printf.cppm` 均未引用它们。设为 `scope = "private"` 可避免将 `-D` 泄漏到下游消费方的编译命令中，也避免不必要的下游重编。
- **有意不暴露 `PRINTF_INCLUDE_CONFIG_H`**：
  - 上游的 `PRINTF_INCLUDE_CONFIG_H` / `printf_config.h` 依赖消费方的头文件目录流入库编译单元，违背 `mcpp` 包边界（SPEC-004 §9 第 6 条）。`printf_config_template.h` 中的全部 9 个功能配置宏现已通过 `[features]`（5 个）与 `[defines.<MACRO>]`（4 个）完整覆盖。

### 2.2 消费方用法

下游工程在依赖边按需设置：

```toml
[dependencies]
zhefeng7110.mwrap.mpaland_printf = { version = "4.2.2.2", features = ["disable-putchar"], defines = { PRINTF_NTOA_BUFFER_SIZE = 64, PRINTF_DEFAULT_FLOAT_PRECISION = 2, PRINTF_MAX_FLOAT = "1e6" } }
```

可通过 `mcpp why defines` 查看所有可赋值宏的最终解析值与来源（`default`、`decision`、`request`）。

## 3. 影响

- `mpaland/printf` `v4.2.2` 的全部 9 个编译期配置宏均已原生适配，无需修改或 Fork 上游源码。
- 使用本适配后的包要求 `mcpp >= 2026.12.9.1`。

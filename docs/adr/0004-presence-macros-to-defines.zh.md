# ADR 0004：将 bool 型配置宏从 `[features]` 迁移为 `[defines.<MACRO>]`

> [English](0004-presence-macros-to-defines.md) · [简体中文](0004-presence-macros-to-defines.zh.md)

- **状态**：已采纳（Accepted）
- **日期**：2026-12-24
- **取代**：[ADR 0002](0002-boolean-macro-features.zh.md)
- **关联决策**：[ADR 0001](0001-mwrap-architecture.zh.md)、[ADR 0003](0003-assignable-macro-defines.zh.md)
- **参考文件**：[`upstream/printf/printf_config_template.h`](../../upstream/printf/printf_config_template.h)、[`mwrap.md`](https://github.com/mcpplibs/mcpp-index/blob/main/docs/mwrap.md)
- **上游工具链特性**：[`mcpp-community/mcpp#1096`](https://github.com/mcpp-community/mcpp/issues/1096#issuecomment-7887452275)（`mcpp >= 2026.12.20.1`，SPEC-004 §8.2）

## 1. 背景

在 [ADR 0002](0002-boolean-macro-features.zh.md) 中，上游 `mpaland/printf`（`v4.2.2`）的 5 个 bool 型开关宏被映射为了 `[features]`：

- `disable-float` → `PRINTF_DISABLE_SUPPORT_FLOAT`
- `disable-exponential` → `PRINTF_DISABLE_SUPPORT_EXPONENTIAL`
- `disable-long-long` → `PRINTF_DISABLE_SUPPORT_LONG_LONG`
- `disable-ptrdiff-t` → `PRINTF_DISABLE_SUPPORT_PTRDIFF_T`
- `disable-putchar` → `PRINTF_DISABLE_SUPPORT_PUTCHAR`

当时 `mcpp` 尚未提供 `[defines.<MACRO>]`；即使在 [ADR 0003](0003-assignable-macro-defines.zh.md) 引入 `[defines.<MACRO>]`（`mcpp >= 2026.12.9.1`）适配 4 个数值型宏时，可赋值宏仍要求写出具体值，无法表达“保持未定义（undef）”的状态（即便设为 `""`，实际发出的仍是 `-DMACRO=`，在 C/C++ 预处理器中 `#ifdef` 依然为真）。

但从语义上讲，`[features]` 并不适合 `mpaland_printf` 的这些配置宏：

- **`[features]` 表示的是可加的集合（additive union）**：只要依赖图中任意一个传递依赖开启了 `disable-float` 等特性，它就会静默并入全局唯一的 `mpaland_printf` 实例中——既无法表达“保持启用”与“禁用”之间的冲突检测，也无法由根包裁决并撤回子依赖开启的禁用开关。
- **`mpaland_printf` 的这些宏配置是全局唯一的**：在同一次构建图中，库只会被编译一次，每个开关宏都必须拥有唯一确定的状态（已定义或未定义），因此需要用到 **`defines` 的仲裁机制**（`define-decision` / `define-conflict` 以及根包的决定权）。

自 **`mcpp 2026.12.20.1`**（[`mcpp#1096`](https://github.com/mcpp-community/mcpp/issues/1096#issuecomment-7887452275)，SPEC-004 §8.2）起，`[defines.<MACRO>]` 已支持 `default = false`，将“未定义”纳入宏的取值域；依赖边可写出 `MACRO = false` 保持该宏未定义，并与其它取值一样参与相等合并与冲突仲裁。

## 2. 决策

移除全部 `[features]`，将现有的 5 个 bool 型配置宏全部迁移为 **`scope = "private"`** 的 `[defines.<MACRO>]`；下游如需读取配置值，统一通过 `mwrap` 规范的宏映射模块将**全部 9 个配置宏**（本文的 5 个开关宏与 [ADR 0003](0003-assignable-macro-defines.zh.md) 的 4 个数值型宏）导出为公开的 `inline constexpr` 变量；同时将最低工具链版本要求提升至 `mcpp >= 2026.12.20.1`。

### 2.1 `[defines.<MACRO>]` 映射方案

在 `mcpp.toml` 中移除 `[features]`，替换为以下声明，并将 `[package] mcpp` 更新为 `">=2026.12.20.1"`：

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

设计要点：

- **为何采用 `type = "integer"`、`min = 1`、`max = 1` 与 `default = false`**：
  - 按 SPEC-004 §8.2（`mcpp >= 2026.12.20.1`），`type` 闭集仍为 `integer`、`string`、`enum`，依赖边上的值只接受 TOML 整数、字符串或 `false`（不接受 `true`）。
  - `default = false` 使宏默认保持未定义（与上游 `mpaland/printf` 默认全部启用一致）。解析为 `false` 时，引擎不发射 `-D`，并会移除同名的已有 `-D`/`/D`。
  - 由于 [`upstream/printf/printf.c`](../../upstream/printf/printf.c) 均通过 `#ifndef` 判断这 5 个宏，若发射 `-DPRINTF_DISABLE_SUPPORT_*=0`，预处理器仍会将其视为**已定义**（即禁用）。通过 `min = 1`、`max = 1` 可将该宏收敛为严格的两态：`false`（未定义 → 启用）与 `1`（已定义 → 禁用），传入 `0` 或 `2` 等值会直接报 `define-value`。
- **为何采用 `scope = "private"`（与 [ADR 0003](0003-assignable-macro-defines.zh.md) 一致）**：
  - 将全部 9 个配置宏保持为 `scope = "private"`，可避免 `-DPRINTF_*` 命令行宏泄漏到下游消费方的编译单元，防止预处理器污染与不必要的下游 BMI 失效/重编。
  - 这些 `-D` 仅作用于 `mpaland_printf` 自身的编译单元（`upstream/printf/printf.c`、`src/mpaland_printf.cppm` 以及宏映射模块 `src/macros.cppm`）。
- **仲裁与冲突语义**：
  - 在“相等是唯一合并、`false` 作为一等取值参与合并”的规则下：
    - 若两个传递依赖分别请求 `PRINTF_DISABLE_SUPPORT_FLOAT = 1` 与 `false` 且根未决定，构建会确定性地报 `define-conflict` 并拒绝。
    - 若根包、选中的工作空间成员或 `[workspace.dependencies]` 决定为 `false`（或 `1`），可覆写冲突的传递请求，并产生 `define/decision` note。
    - 若两处决定取值不一致，报 `define-decision`。

### 2.2 通过 `mwrap` 宏映射模块导出 `inline constexpr` 常量

由于全部 9 个配置宏均为 `scope = "private"`，下游 C++23 消费方若想读取这些宏的最终生效值，应通过全局 `inline constexpr` 变量而非预处理器宏获取。

按 [`mwrap.md`](https://github.com/mcpplibs/mcpp-index/blob/main/docs/mwrap.md)（*Public interfaces and macros*）规约：
- 宏映射模块命名为 `<root>.macros`（即 `zhefeng7110.mwrap.mpaland_printf.macros`，位于 `src/macros.cppm`；注：规范中拼写为复数 `macros`）。
- 导出常量位于命名空间 `mpaland_printf::macros` 下，保留上游宏原名。
- 此方式统一覆盖本文的 5 个开关宏与 [ADR 0003](0003-assignable-macro-defines.zh.md) 的 4 个数值型宏：

| 宏名 | 导出的 `inline constexpr` 常量 | 类型 | 默认值 |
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

`src/macros.cppm` 实现要点：
- 在 `src/macros.cppm` 中必须先将各宏的值捕获到内部 `constexpr` 变量，再 `#undef` 同名宏，最后声明导出的同名 `inline constexpr` 变量；否则预处理器会展开左侧变量名导致编译错误。
- 按 SPEC-004 §8.2，非 `false` 的可赋值宏（含默认值）始终会以 `-DNAME=text` 传入本包自身编译单元，因此 ADR 0003 的 4 个数值型宏在编译 `src/macros.cppm` 时必然已定义。

```cpp
module;
// 先捕获私有宏的值并 #undef，避免导出变量名被预处理器展开。
#ifdef PRINTF_DISABLE_SUPPORT_FLOAT
constexpr bool k_disable_support_float = true;
#undef PRINTF_DISABLE_SUPPORT_FLOAT
#else
constexpr bool k_disable_support_float = false;
#endif
// ... 其余 4 个 PRINTF_DISABLE_SUPPORT_* 宏同理 ...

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

### 2.3 对封装层条件裁剪与测试的影响

由于 `scope = "private"` 不会将 `-D` 传播给消费方编译单元：

- **`src/mpaland_printf.cppm`（模块消费方）**：作为 `mpaland_printf` 包自身的编译单元，仍能看到 `PRINTF_DISABLE_SUPPORT_PUTCHAR`，因此 `#ifndef PRINTF_DISABLE_SUPPORT_PUTCHAR` 可正常在设为 `1` 时取消导出 `mpaland::printf` / `mpaland::vprintf`。
- **`include/mpaland/printf.hpp` 与 `upstream/printf/printf.h`（C++ 头文件与 C 消费方）——已知限制**：当下游翻译单元直接 `#include` 时看不到 `scope = "private"` 的宏定义（且上游 `printf.h` 本身也无条件声明 `printf_` / `vprintf_`，未加 `#ifndef PRINTF_DISABLE_SUPPORT_PUTCHAR` 保护）。`printf.hpp` 仅在 `src/mpaland_printf.cppm` 的 GMF 中包含时可见；因此在 `PRINTF_DISABLE_SUPPORT_PUTCHAR = 1` 的构建中，直接包含 `<mpaland/printf.hpp>` 的 C++ 消费方不能调用 `mpaland::printf` / `mpaland::vprintf`（链接报缺少 `::vprintf_`），直接包含 `<printf.h>` 的外部 C 消费方也不能调用 `printf` / `vprintf`（链接报缺少 `printf_` / `vprintf_`）。此项作为**已知限制**接受，不再为头文件侧单独生成配置头；在启用 `PRINTF_DISABLE_SUPPORT_PUTCHAR = 1` 时**推荐用户改用 C++23 模块**（`import zhefeng7110.mwrap.mpaland_printf;`）。
- **冒烟测试（`tests/`）**：[`tests/header_smoke_test.cpp`](../../tests/header_smoke_test.cpp#L118-L125)、[`tests/module_smoke_test.cpp`](../../tests/module_smoke_test.cpp#L115-L122) 与 [`tests/c_smoke_test.c`](../../tests/c_smoke_test.c) 当前直接通过 `#ifdef PRINTF_DISABLE_SUPPORT_*` 检查；改为 `scope = "private"` 后，C++ 测试应改为读取 `mpaland_printf::macros::*`。

### 2.4 消费方用法

下游工程通过统一的 `defines` 表配置全部 9 个宏：

```toml
[dependencies]
zhefeng7110.mwrap.mpaland_printf = { version = "<next-version>", defines = { PRINTF_DISABLE_SUPPORT_PUTCHAR = 1, PRINTF_DISABLE_SUPPORT_FLOAT = false, PRINTF_NTOA_BUFFER_SIZE = 64, PRINTF_DEFAULT_FLOAT_PRECISION = 2, PRINTF_MAX_FLOAT = "1e6" } }
```

在 C++23 代码中通过如下方式读取最终生效值：

```cpp
import zhefeng7110.mwrap.mpaland_printf.macros;

namespace pm = mpaland_printf::macros;
static_assert(!pm::PRINTF_DISABLE_SUPPORT_FLOAT);
static_assert(pm::PRINTF_NTOA_BUFFER_SIZE == 64U);
```

可通过 `mcpp why defines` 查看每个宏的最终解析值（未定义打印为 `false`）与来源（`default`、`decision`、`request`）。

## 3. 影响与后续清单

- **正面收益**：
  - 将语义不匹配的 `[features]` 可加集合模型替换为 `defines` 的全局唯一仲裁模型，消除传递依赖静默禁用功能的隐患，并允许根包显式“保持未定义（`false`）”。
  - `printf_config_template.h` 的全部 9 个编译期配置宏统一收敛到 `scope = "private"` 的 `[defines.<MACRO>]`，彻底移除 `[features]`，避免 `-D` 宏污染下游编译单元与导致不必要的 BMI 失效。
  - 通过符合 `mwrap.md` 规范的 `zhefeng7110.mwrap.mpaland_printf.macros` 模块以 `inline constexpr` 变量干净地向 C++23 下游导出全部 9 个配置值。
- **破坏性变更与版本要求**：
  - 最低 `mcpp` 版本从 `>=2026.12.9.1` 提升为 **`>=2026.12.20.1`**。
  - 原先使用 `features = ["disable-*"]` 或 `--features mpaland_printf/disable-*` 的下游消费方需迁移至 `defines = { PRINTF_DISABLE_SUPPORT_* = 1 }`（需要锁定启用时可显式写 `= false`）。
  - 下游 C++ 消费方及测试不再能依赖 `mpaland_printf` 向外传播 `#ifdef PRINTF_DISABLE_SUPPORT_*` 宏。
- **已知限制**：
  - 在 `PRINTF_DISABLE_SUPPORT_PUTCHAR = 1` 的构建中，直接 `#include <mpaland/printf.hpp>` 的 C++ 消费方与直接 `#include <printf.h>` 的 C 消费方都无法看到该 `scope = "private"` 宏（且上游 `printf.h` 无条件声明 `printf_` / `vprintf_`），因此不得调用 `mpaland::printf` / `mpaland::vprintf`（链接报缺少 `::vprintf_`）或 `printf` / `vprintf`（链接报缺少 `printf_` / `vprintf_`）；推荐在此场景下改用 C++23 模块（`import zhefeng7110.mwrap.mpaland_printf;`）。
- **后续实施清单**（本次仅更新 ADR 文档，实际代码与配置修改留待后续提交完成）：
  1. 将 `.xlings.json` 与 `mcpp.toml` 的 `[package] mcpp` 更新为 `2026.12.20.1` / `>=2026.12.20.1`。
  2. 移除 `mcpp.toml` 中的 `[features]`，添加上述 5 个 `scope = "private"` 的 `[defines.PRINTF_DISABLE_SUPPORT_*]` 声明。
  3. 新增 `src/macros.cppm` 导出 `zhefeng7110.mwrap.mpaland_printf.macros`（覆盖 ADR 0003 与 ADR 0004 的全部 9 个宏的 `inline constexpr` 常量），并加入 `[build] sources`。
  4. 更新 `tests/header_smoke_test.cpp` 与 `tests/module_smoke_test.cpp` 改读 `mpaland_printf::macros::*`，并同步调整 `tests/c_smoke_test.c` 以适配 `scope = "private"`。
  5. 同步更新 `README.md`、`README.zh.md`、`README.zh.hant.md` 配置说明（注明 `PRINTF_DISABLE_SUPPORT_PUTCHAR = 1` 下的头文件已知限制并推荐使用模块），并在发版时更新版本号与 `CHANGELOG*.md`。
  6. 验证默认构建、禁用构建（`= 1`，含无 `_putchar` 的 `PRINTF_DISABLE_SUPPORT_PUTCHAR = 1`）、显式 `= false` 裁决覆盖、`define-conflict` 冲突拒绝、`macros` 导出常量值以及 `mcpp why defines` 输出。

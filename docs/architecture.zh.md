# 架构文档

> `mpaland/printf` (v4.2.2) 在 `mcpp` 下的 C/C++ 头文件与 C++23 模块双模式封装。
> [English](architecture.md) · [简体中文](architecture.zh.md) · [繁體中文](architecture.zh.hant.md)

详细的设计决策与 `mwrap` 规范合规性评估请参阅 [ADR-0001](adr/0001-mwrap-architecture.zh.md)。

## 目标

本仓库将 Marco Paland 的 `mpaland/printf`（`v4.2.2`，MIT）以 `zhefeng7110.mwrap.mpaland_printf`（`Apache-2.0` 封装层）的形式接入 `mcpp`，支持三种使用方式：

- **C 调用方**：直接 `#include <printf.h>`，沿用上游宏别名（`printf` -> `printf_` 等）。
- **C++ 头文件调用方**：`#include <mpaland/printf.hpp>`，自动 `#undef` 宏并在 `namespace mpaland` 中提供 `inline` 封装函数。
- **C++23 模块调用方**：`import zhefeng7110.mwrap.mpaland_printf;`，导出 `mpaland::*`。

## 目录结构

```text
.
├── .gitattributes              # upstream/** -text（保留上游换行符与 LICENSE 原始字节）
├── .xlings.json                # 锁定项目环境使用的 mcpp 版本
├── LICENSE                     # Apache-2.0（封装层）
├── NOTICE                      # 封装层署名声明
├── mcpp.toml                   # 包信息、构建配置、测试依赖、mwrap 元数据、runtime.deploy
├── include/mpaland/printf.hpp  # C++ 头文件封装（取消宏定义，定义 mpaland::*）
├── src/mpaland_printf.cppm     # C++23 模块单元（导出 zhefeng7110.mwrap.mpaland_printf）
├── upstream/printf/            # 通过 git subtree --squash 引入的 mpaland/printf @ v4.2.2
├── tests/
│   ├── header_smoke_test.cpp   # <mpaland/printf.hpp> 与宏卫生性的 mtest 冒烟测试
│   └── module_smoke_test.cpp   # zhefeng7110.mwrap.mpaland_printf 的 mtest 冒烟测试
├── examples/basic/
│   ├── mcpp.toml               # 通过 path = "../.." 引用根包的独立示例包
│   └── src/main.cpp
├── templates/basic/            # 默认控制台应用模板
│   ├── template.toml
│   ├── mcpp.toml.in
│   ├── src/main.cpp.in
│   └── .gitignore
└── docs/
    ├── architecture*.md
    └── adr/0001-mwrap-architecture*.md
```

## 包与构建配置

`mcpp.toml` 声明了包身份、显式构建源文件、测试依赖、`mwrap` 元数据与许可证部署规则：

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

关键配置说明：

- **显式 `sources`**：只列出 `src/mpaland_printf.cppm` 与 `upstream/printf/printf.c`，避免 `upstream/printf/test/*.c` 被编入库目标。
- **导出 `include_dirs`**：向消费方导出 `include` 与 `upstream/printf`，确保 `<mpaland/printf.hpp>` 和 `<printf.h>` 均可被解析。
- **C 标准**：`upstream/printf/printf.c` 使用 `c_standard = "c99"` 编译。
- **许可证部署**：`[[runtime.deploy]]` 将 `LICENSE`、`NOTICE`、`upstream/printf/README.md` 和 `upstream/printf/LICENSE` 部署到 `licenses/mpaland_printf`。

## 双模式封装设计

### 1. 上游源码引入（`upstream/printf/`）

`upstream/printf/` 通过 `git subtree add --prefix=upstream/printf --squash` 从 `https://github.com/mpaland/printf.git` 的 `v4.2.2` 标签引入。`.gitattributes` 配置了 `upstream/** -text`，保证上游源码和 `LICENSE` 字节不被转换为 CRLF。

### 2. C 兼容接口（`<printf.h>`）

C 翻译单元可直接 `#include <printf.h>`，使用上游标准的宏 API（`printf` -> `printf_`、`sprintf` -> `sprintf_`、`snprintf` -> `snprintf_`、`vsnprintf` -> `vsnprintf_`、`vprintf` -> `vprintf_`，以及 `fctprintf` 和 `vfctprintf`）。

### 3. C++ 头文件封装（`include/mpaland/printf.hpp`）

上游 `printf.h` 定义的全局宏（`printf`、`sprintf`、`snprintf`、`vsnprintf`、`vprintf`）会在 C++ 中与 `<cstdio>` / `import std;` 冲突，且无法从 C++23 模块导出。`include/mpaland/printf.hpp` 的处理方式为：

1. 包含 `<printf.h>`。
2. 紧接着 `#undef` 掉 `printf`、`sprintf`、`snprintf`、`vsnprintf`、`vprintf`。
3. 在 `namespace mpaland` 中定义 7 个 `inline` 转发函数：
   `printf`、`vprintf`、`sprintf`、`snprintf`、`vsnprintf`、`fctprintf`、`vfctprintf`。
   - 这些封装函数保留了 `ATTR_PRINTF` / `ATTR_VPRINTF` 格式串检查属性，并在头文件末尾 `#undef` 掉这两个宏，避免辅助宏泄漏。
   - 由于上游 `v4.2.2` 没有提供 `vsprintf_`，`mpaland::sprintf` 通过 `va_list` 转发至 `::vsnprintf_(buffer, static_cast<size_t>(-1), format, va)`，与上游 `sprintf_` 的实现行为完全一致。

### 4. C++23 模块（`src/mpaland_printf.cppm`）

`src/mpaland_printf.cppm` 在**全局模块片段（Global Module Fragment, `module;`）**中包含 `<mpaland/printf.hpp>`，并在 `export module zhefeng7110.mwrap.mpaland_printf;` 中重新导出 `mpaland` 命名空间下的 API：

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

将 `#include <mpaland/printf.hpp>` 放在 GMF 中，可使这些 `inline` 函数归属于全局模块，保证头文件与模块混用时的 ODR 一致性。

### 使用方约定

- **先 `#include` 后 `import`**：在同一翻译单元中同时使用 `#include <mpaland/printf.hpp>`（或 `<printf.h>`）和 `import` 时，所有 `#include` 必须放在第一个 `import` 之前。
- **`_putchar` 链接契约**：在默认构建下，`printf_` 与 `vprintf_` 会调用 `extern "C" void _putchar(char character)`，消费方必须在最终二进制中提供唯一的全局实现。

## 测试、示例与模板

- **冒烟测试（`tests/`）**：
  - `tests/header_smoke_test.cpp` 与 `tests/module_smoke_test.cpp` 使用 `mcpplibs.mtest`（`UTest`，无需 `main()`）和 `_putchar` 捕获缓冲区，覆盖全部 7 个 `mpaland::*` API。
  - `tests/header_smoke_test.cpp` 还通过 `#ifdef` 验证 `#include <mpaland/printf.hpp>` 后 `printf`、`sprintf`、`snprintf`、`vsnprintf`、`vprintf` 宏已被清除。
- **示例（`examples/basic/`）**：
  - 通过 `zhefeng7110.mwrap.mpaland_printf = { path = "../.." }` 引用根包的独立 mcpp 包，用于从外部验证清单解析、模块导入及 `_putchar` 链接。
- **模板（`templates/basic/`）**：
  - `template.toml` 中标记为 `default = true`。使用 `{{project.name}}`、`{{self.name}}`、`{{self.version}}` 渲染 `mcpp.toml.in` 和 `src/main.cpp.in`，生成带有 `_putchar` 实现的可运行控制台程序。

## 验证命令

```bash
mcpp build
mcpp test
cd examples/basic && mcpp run
```

# mpaland_printf-m

> 为 `mpaland/printf`（v4.2.2）提供 C/C++ 头文件与 C++23 模块双模式封装的 `mcpp` 包。

[English](README.md) · 简体中文 · [繁體中文](README.zh.hant.md) · [Upstream](https://github.com/mpaland/printf) · [Releases](https://github.com/ZheFeng7110/mpaland_printf-m/releases) · [mcpp](https://github.com/mcpp-community/mcpp) · [Index](https://github.com/mcpplibs/mcpp-index)

[![Build and Tests](https://img.shields.io/github/actions/workflow/status/ZheFeng7110/mpaland_printf-m/build-and-tests.yml?branch=main&label=Build%20and%20Tests)](https://github.com/ZheFeng7110/mpaland_printf-m/actions/workflows/build-and-tests.yml)
[![License: Apache-2.0](https://img.shields.io/badge/wrapper-Apache--2.0-blue.svg)](LICENSE)
[![Upstream: MIT](https://img.shields.io/badge/upstream-MIT-green.svg)](upstream/printf/LICENSE)

本仓库将 Marco Paland 的轻量、线程安全 `printf` 实现（`v4.2.2`）封装为 `mcpp` 包，支持三种使用方式：C 语言用户继续使用上游 `<printf.h>` 宏接口；C++ 头文件用户包含 `<mpaland/printf.hpp>`（自动 `#undef` 宏并通过 `mpaland::*` 命名空间内联函数调用）；C++23 模块用户直接 `import zhefeng7110.mwrap.mpaland_printf;`。

## Modules

- `import zhefeng7110.mwrap.mpaland_printf;`：导出 `mpaland::printf`、`mpaland::vprintf`、`mpaland::sprintf`、`mpaland::snprintf`、`mpaland::vsnprintf`、`mpaland::fctprintf` 与 `mpaland::vfctprintf`。

> 更多架构决策细节 -> [ADR-0001](docs/adr/0001-mwrap-architecture.zh.md)

## 快速开始

使用默认模板创建新工程：

```sh
mcpp new myapp --template zhefeng7110.mwrap.mpaland_printf@4.2.2.1
cd myapp
mcpp run
```

或在已有工程的 `mcpp.toml` 中添加依赖：

```toml
[dependencies]
zhefeng7110.mwrap.mpaland_printf = "4.2.2.1"
```

### C++23 模块用法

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

### C++ 头文件用法（`<mpaland/printf.hpp>`）

```cpp
#include <mpaland/printf.hpp> // 必须置于所有 import 之前

import std;

extern "C" void _putchar(char character) {
    std::putchar(character);
}

int main() {
    mpaland::printf("Hello %d\n", 42);
    return 0;
}
```

> **注意**：在同一翻译单元混用 `#include` 与 `import` 时，所有 `#include` 必须放在首个 `import` 之前。另外，默认构建下链接本库需要在全局作用域提供 `extern "C" void _putchar(char character)` 实现。

### C 语言兼容（`<printf.h>`）

C 代码可直接 `#include <printf.h>`，沿用上游原有的宏 API（`printf` 展开为 `printf_` 等）。

## 构建与测试

```sh
mcpp build
mcpp test
cd examples/basic && mcpp run
```

## 许可证

- 封装层代码（`include/`、`src/`、`tests/`、`examples/`、`templates/`）：[Apache-2.0](LICENSE)（详见 [NOTICE](NOTICE)）。
- 上游 `mpaland/printf`（`upstream/printf/`）：[MIT](upstream/printf/LICENSE)。

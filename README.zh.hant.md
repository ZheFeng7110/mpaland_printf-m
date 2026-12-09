# mpaland_printf-m

> 為 `mpaland/printf`（v4.2.2）提供 C/C++ 標頭檔與 C++23 模組雙模式封裝的 `mcpp` 套件。

[English](README.md) · [简体中文](README.zh.md) · 繁體中文 · [Upstream](https://github.com/mpaland/printf) · [Releases](https://github.com/ZheFeng7110/mpaland_printf-m/releases) · [mcpp](https://github.com/mcpp-community/mcpp) · [Index](https://github.com/mcpplibs/mcpp-index)

[![Build and Tests](https://img.shields.io/github/actions/workflow/status/ZheFeng7110/mpaland_printf-m/build-and-tests.yml?branch=main&label=Build%20and%20Tests)](https://github.com/ZheFeng7110/mpaland_printf-m/actions/workflows/build-and-tests.yml)
[![License: Apache-2.0](https://img.shields.io/badge/wrapper-Apache--2.0-blue.svg)](LICENSE)
[![Upstream: MIT](https://img.shields.io/badge/upstream-MIT-green.svg)](upstream/printf/LICENSE)

本倉庫將 Marco Paland 的輕量、執行緒安全 `printf` 實作（`v4.2.2`）封裝為 `mcpp` 套件，支援三種使用方式：C 語言使用者繼續使用上游 `<printf.h>` 巨集介面；C++ 標頭檔使用者引入 `<mpaland/printf.hpp>`（自動 `#undef` 巨集並透過 `mpaland::*` 命名空間內聯函式呼叫）；C++23 模組使用者直接 `import zhefeng7110.mwrap.mpaland_printf;`。

## Modules

- `import zhefeng7110.mwrap.mpaland_printf;`：匯出 `mpaland::printf`、`mpaland::vprintf`、`mpaland::sprintf`、`mpaland::snprintf`、`mpaland::vsnprintf`、`mpaland::fctprintf` 與 `mpaland::vfctprintf`。

> 更多架構決策細節 -> [ADR-0001](docs/adr/0001-mwrap-architecture.zh.md)

## 快速開始

使用預設範本建立新專案：

```sh
mcpp new myapp --template zhefeng7110.mwrap.mpaland_printf@4.2.2.2
cd myapp
mcpp run
```

或在既有專案的 `mcpp.toml` 中加入依賴：

```toml
[dependencies]
zhefeng7110.mwrap.mpaland_printf = "4.2.2.2"
```

### C++23 模組用法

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

### C++ 標頭檔用法（`<mpaland/printf.hpp>`）

```cpp
#include <mpaland/printf.hpp> // 必須置於所有 import 之前

import std;

extern "C" void _putchar(char character) {
    std::putchar(character);
}

int main() {
    mpaland::printf("Hello %d\n", 42);
    return 0;
}
```

> **注意**：在同一轉譯單元混用 `#include` 與 `import` 時，所有 `#include` 必須放在首個 `import` 之前。另外，預設建置下連結本函式庫需要在全域作用域提供 `extern "C" void _putchar(char character)` 實作。

### C 語言相容（`<printf.h>`）

C 程式碼可直接 `#include <printf.h>`，沿用上游原有的巨集 API（`printf` 展開為 `printf_` 等）。

## 設定項目

上游 `printf_config_template.h` 中的全部編譯期設定均已透過 `mcpp` 的 `[features]`（[ADR-0002](docs/adr/0002-boolean-macro-features.zh.md)）與 `[defines.<MACRO>]`（[ADR-0003](docs/adr/0003-assignable-macro-defines.zh.md)，需要 `mcpp >= 2026.12.9.1`）提供：

- **布林特性**（`default = []`）：`disable-float`、`disable-exponential`、`disable-long-long`、`disable-ptrdiff-t`、`disable-putchar`。
- **可賦值巨集**（`scope = "private"`）：
  - `PRINTF_NTOA_BUFFER_SIZE`（`integer`，預設 `32U`，`min = 1`）
  - `PRINTF_FTOA_BUFFER_SIZE`（`integer`，預設 `32U`，`min = 1`）
  - `PRINTF_DEFAULT_FLOAT_PRECISION`（`integer`，預設 `6U`，`min = 0`）
  - `PRINTF_MAX_FLOAT`（`string`，預設 `"1e9"`）

```toml
[dependencies]
zhefeng7110.mwrap.mpaland_printf = { version = "4.2.2.2", features = ["disable-putchar"], defines = { PRINTF_NTOA_BUFFER_SIZE = 64, PRINTF_DEFAULT_FLOAT_PRECISION = 2, PRINTF_MAX_FLOAT = "1e6" } }
```

可透過 `mcpp why defines` 檢視巨集的最終解析值與來源。

## 建置與測試

```sh
mcpp build
mcpp test
cd examples/basic && mcpp run
```

## 授權條款

- 封裝層程式碼（`include/`、`src/`、`tests/`、`examples/`、`templates/`）：[Apache-2.0](LICENSE)（詳見 [NOTICE](NOTICE)）。
- 上游 `mpaland/printf`（`upstream/printf/`）：[MIT](upstream/printf/LICENSE)。

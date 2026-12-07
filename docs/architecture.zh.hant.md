# 架構文件

> `mpaland/printf` (v4.2.2) 在 `mcpp` 下的 C/C++ 標頭檔與 C++23 模組雙模式封裝。
> [English](architecture.md) · [简体中文](architecture.zh.md) · [繁體中文](architecture.zh.hant.md)

詳細的設計決策與 `mwrap` 規範合規性評估請參閱 [ADR-0001](adr/0001-mwrap-architecture.zh.md)。

## 目標

本倉庫將 Marco Paland 的 `mpaland/printf`（`v4.2.2`，MIT）以 `zhefeng7110.mwrap.mpaland_printf`（`Apache-2.0` 封裝層）的形式接入 `mcpp`，支援三種使用方式：

- **C 呼叫端**：直接 `#include <printf.h>`，沿用上游巨集別名（`printf` -> `printf_` 等）。
- **C++ 標頭檔呼叫端**：`#include <mpaland/printf.hpp>`，自動 `#undef` 巨集並在 `namespace mpaland` 中提供 `inline` 封裝函式。
- **C++23 模組呼叫端**：`import zhefeng7110.mwrap.mpaland_printf;`，匯出 `mpaland::*`。

## 目錄結構

```text
.
├── .gitattributes              # upstream/** -text（保留上游換行符號與 LICENSE 原始位元組）
├── .xlings.json                # 鎖定專案環境使用的 mcpp 版本
├── LICENSE                     # Apache-2.0（封裝層）
├── NOTICE                      # 封裝層署名聲明
├── mcpp.toml                   # 套件資訊、建置組態、測試相依、mwrap 中繼資料、runtime.deploy
├── include/mpaland/printf.hpp  # C++ 標頭檔封裝（取消巨集定義，定義 mpaland::*）
├── src/mpaland_printf.cppm     # C++23 模組單元（匯出 zhefeng7110.mwrap.mpaland_printf）
├── upstream/printf/            # 透過 git subtree --squash 引入的 mpaland/printf @ v4.2.2
├── tests/
│   ├── header_smoke_test.cpp   # <mpaland/printf.hpp> 與巨集衛生性的 mtest 冒煙測試
│   └── module_smoke_test.cpp   # zhefeng7110.mwrap.mpaland_printf 的 mtest 冒煙測試
├── examples/basic/
│   ├── mcpp.toml               # 透過 path = "../.." 引用根套件的獨立範例套件
│   └── src/main.cpp
├── templates/basic/            # 預設主控台應用範本
│   ├── template.toml
│   ├── mcpp.toml.in
│   ├── src/main.cpp.in
│   └── .gitignore
└── docs/
    ├── architecture*.md
    └── adr/0001-mwrap-architecture*.md
```

## 套件與建置組態

`mcpp.toml` 宣告了套件身分、明確建置原始檔、測試相依、`mwrap` 中繼資料與授權條款部署規則：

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

關鍵組態說明：

- **明確 `sources`**：只列出 `src/mpaland_printf.cppm` 與 `upstream/printf/printf.c`，避免 `upstream/printf/test/*.c` 被編入函式庫目標。
- **匯出 `include_dirs`**：向使用方匯出 `include` 與 `upstream/printf`，確保 `<mpaland/printf.hpp>` 與 `<printf.h>` 皆可被解析。
- **C 標準**：`upstream/printf/printf.c` 使用 `c_standard = "c99"` 編譯。
- **授權部署**：`[[runtime.deploy]]` 將 `LICENSE`、`NOTICE`、`upstream/printf/README.md` 與 `upstream/printf/LICENSE` 部署至 `licenses/mpaland_printf`。

## 雙模式封裝設計

### 1. 上游原始碼引入（`upstream/printf/`）

`upstream/printf/` 透過 `git subtree add --prefix=upstream/printf --squash` 從 `https://github.com/mpaland/printf.git` 的 `v4.2.2` 標籤引入。`.gitattributes` 設定了 `upstream/** -text`，確保上游原始碼與 `LICENSE` 位元組不被轉換為 CRLF。

### 2. C 相容介面（`<printf.h>`）

C 編譯單元可直接 `#include <printf.h>`，使用上游標準的巨集 API（`printf` -> `printf_`、`sprintf` -> `sprintf_`、`snprintf` -> `snprintf_`、`vsnprintf` -> `vsnprintf_`、`vprintf` -> `vprintf_`，以及 `fctprintf` 與 `vfctprintf`）。

### 3. C++ 標頭檔封裝（`include/mpaland/printf.hpp`）

上游 `printf.h` 定義的全域巨集（`printf`、`sprintf`、`snprintf`、`vsnprintf`、`vprintf`）會在 C++ 中與 `<cstdio>` / `import std;` 衝突，且無法從 C++23 模組匯出。`include/mpaland/printf.hpp` 的處理方式為：

1. 引入 `<printf.h>`。
2. 緊接著 `#undef` 掉 `printf`、`sprintf`、`snprintf`、`vsnprintf`、`vprintf`。
3. 在 `namespace mpaland` 中定義 7 個 `inline` 轉發函式：
   `printf`、`vprintf`、`sprintf`、`snprintf`、`vsnprintf`、`fctprintf`、`vfctprintf`。
   - 這些封裝函式保留了 `ATTR_PRINTF` / `ATTR_VPRINTF` 格式字串檢查屬性，並在標頭檔結尾 `#undef` 掉這兩個巨集，避免輔助巨集洩漏。
   - 由於上游 `v4.2.2` 沒有提供 `vsprintf_`，`mpaland::sprintf` 透過 `va_list` 轉發至 `::vsnprintf_(buffer, static_cast<size_t>(-1), format, va)`，與上游 `sprintf_` 的實作行為完全一致。

### 4. C++23 模組（`src/mpaland_printf.cppm`）

`src/mpaland_printf.cppm` 在**全域模組片段（Global Module Fragment, `module;`）**中引入 `<mpaland/printf.hpp>`，並在 `export module zhefeng7110.mwrap.mpaland_printf;` 中重新匯出 `mpaland` 命名空間下的 API：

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

將 `#include <mpaland/printf.hpp>` 放在 GMF 中，可使這些 `inline` 函式歸屬於全域模組，確保標頭檔與模組混用時的 ODR 一致性。

### 使用方約定

- **先 `#include` 後 `import`**：在同一編譯單元中同時使用 `#include <mpaland/printf.hpp>`（或 `<printf.h>`）與 `import` 時，所有 `#include` 必須放在第一個 `import` 之前。
- **`_putchar` 連結契約**：在預設建置下，`printf_` 與 `vprintf_` 會呼叫 `extern "C" void _putchar(char character)`，使用方必須在最終執行檔中提供唯一的全域實作。

## 測試、範例與範本

- **冒煙測試（`tests/`）**：
  - `tests/header_smoke_test.cpp` 與 `tests/module_smoke_test.cpp` 使用 `mcpplibs.mtest`（`UTest`，無需 `main()`）與 `_putchar` 擷取緩衝區，覆蓋全部 7 個 `mpaland::*` API。
  - `tests/header_smoke_test.cpp` 亦透過 `#ifdef` 驗證 `#include <mpaland/printf.hpp>` 後 `printf`、`sprintf`、`snprintf`、`vsnprintf`、`vprintf` 巨集已被清除。
- **範例（`examples/basic/`）**：
  - 透過 `zhefeng7110.mwrap.mpaland_printf = { path = "../.." }` 引用根套件的獨立 mcpp 套件，用於從外部驗證清單解析、模組匯入及 `_putchar` 連結。
- **範本（`templates/basic/`）**：
  - `template.toml` 中標記為 `default = true`。使用 `{{project.name}}`、`{{self.name}}`、`{{self.version}}` 算繪 `mcpp.toml.in` 與 `src/main.cpp.in`，產生帶有 `_putchar` 實作的可執行主控台程式。

## 驗證指令

```bash
mcpp build
mcpp test
cd examples/basic && mcpp run
```

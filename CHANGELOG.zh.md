# 更新日志

> [English](CHANGELOG.md) · 简体中文

本文件记录 `zhefeng7110.mwrap.mpaland_printf` 封装包的所有重要变更。

格式参考 [Keep a Changelog](https://keepachangelog.com/zh-CN/1.1.0/)。封装包版本号遵循 `mwrap` 规范 `<upstream-version>[.<rev>]`，基于上游 [`mpaland/printf`](https://github.com/mpaland/printf)。

## [4.2.2.2] - 2026-12-09

### 新增

- 在 `mcpp.toml` 中将 `upstream/printf/printf_config_template.h` 剩余的 4 个数值型编译期配置宏映射为可赋值宏 `[defines.<MACRO>]`（`scope = "private"`）：
  - `PRINTF_NTOA_BUFFER_SIZE`（`integer`，默认 `32U`，`min = 1`）
  - `PRINTF_FTOA_BUFFER_SIZE`（`integer`，默认 `32U`，`min = 1`）
  - `PRINTF_DEFAULT_FLOAT_PRECISION`（`integer`，默认 `6U`，`min = 0`）
  - `PRINTF_MAX_FLOAT`（`string`，默认 `"1e9"`）
- 在 `mcpp.toml` 中添加 `[package] mcpp = ">=2026.12.9.1"` 版本下界，并将 `.xlings.json` 升级至 `mcpp 2026.12.9.1`。
- 新增 [ADR 0003](docs/adr/0003-assignable-macro-defines.zh.md) 记录可赋值宏适配决策，并在 `README*.md` 中补充 `[features]` 与 `defines` 的配置说明。

## [4.2.2.1] - 2026-12-08

### 新增

- 在 `mcpp.toml` 中将 `upstream/printf/printf_config_template.h` 的 5 个 bool 型编译期配置宏映射为 `[features]`（`default = []`）：
  - `disable-float`（`PRINTF_DISABLE_SUPPORT_FLOAT`）
  - `disable-exponential`（`PRINTF_DISABLE_SUPPORT_EXPONENTIAL`）
  - `disable-long-long`（`PRINTF_DISABLE_SUPPORT_LONG_LONG`）
  - `disable-ptrdiff-t`（`PRINTF_DISABLE_SUPPORT_PTRDIFF_T`）
  - `disable-putchar`（`PRINTF_DISABLE_SUPPORT_PUTCHAR`）
- 在 `include/mpaland/printf.hpp` 与 `src/mpaland_printf.cppm` 中为 `mpaland::printf` 与 `mpaland::vprintf` 增加 `#ifndef PRINTF_DISABLE_SUPPORT_PUTCHAR` 条件保护。
- 更新 `tests/c_smoke_test.c`、`tests/header_smoke_test.cpp` 与 `tests/module_smoke_test.cpp`，支持 `disable-putchar` 构建并新增 `feature_flags` 用例验证特性行为。
- 新增 [ADR 0002](docs/adr/0002-boolean-macro-features.zh.md)，记录将 bool 型宏映射为 `[features]` 并暂缓数值型宏的架构决策。

## [4.2.2] - 2026-12-07

### 新增

- 首个 `mwrap` 正式版本，封装上游 `mpaland/printf` `v4.2.2`（`upstream/printf/`）。
- 提供 C（`<printf.h>`）、C++ 头文件（`<mpaland/printf.hpp>`）与 C++23 模块（`import zhefeng7110.mwrap.mpaland_printf;`）双模式封装。
- 配套冒烟测试（`tests/c_smoke_test.c`、`tests/header_smoke_test.cpp`、`tests/module_smoke_test.cpp`）、基础示例（`examples/basic/`）、工程模板（`templates/basic/`）及架构文档（`docs/`）。

[4.2.2.2]: https://github.com/ZheFeng7110/mpaland_printf-m/compare/mwrap-4.2.2.1...mwrap-4.2.2.2
[4.2.2.1]: https://github.com/ZheFeng7110/mpaland_printf-m/compare/mwrap-4.2.2...mwrap-4.2.2.1
[4.2.2]: https://github.com/ZheFeng7110/mpaland_printf-m/releases/tag/mwrap-4.2.2

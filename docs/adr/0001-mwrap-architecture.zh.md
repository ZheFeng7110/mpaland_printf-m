# ADR 0001：`mpaland/printf` 模块化与双模式封装架构决策

> [English](0001-mwrap-architecture.md) · [简体中文](0001-mwrap-architecture.zh.md)

- **状态**：已采纳（Accepted）
- **日期**：2026-12-07
- **目标上游**：[`mpaland/printf`](https://github.com/mpaland/printf) @ tag `v4.2.2`（`2b2507fbfffe16103d5b97182787b037fbb58cc6`）
- **参考规范**：[`mcpp-index/docs/zh/mwrap.md`](https://github.com/mcpplibs/mcpp-index/blob/main/docs/zh/mwrap.md)（[英文版](https://github.com/mcpplibs/mcpp-index/blob/main/docs/mwrap.md)）

## 1. 背景与现状调查

本仓库（`ZheFeng7110/mpaland_printf-m`，由 `ZheFeng7110/mpaland.printf-m` 迁移更名）目前处于 `mcpplibs/mylib` 模板初始状态（`mcpp.toml` 仍声明 `mcpplibs.mylib 0.1.0` 与 `gtest = "1.15.2"`，`.xlings.json` 锁定 `mcpp = "2026.12.7.2"`，源码与测试为占位文件 `src/mylib.cppm` 和 `tests/mylib_test.cpp`）。

结合上游源码、`mwrap` 规范、`mcpp` 构建机制与 `mtest` 测试框架的实际调研，得出以下关键事实：

1. **上游 `mpaland/printf`（`v4.2.2`）实际情况**：
   - GitHub 上游最新 tag 为 **`v4.2.2`**（注意版本号带前缀 `v`）。
   - `mcpplibs/mcpp-index` 中当前**不存在** `compat.printf` 包。
   - `printf.h` 为避免与标准 C `<stdio.h>` 符号冲突同时保留标准调用写法，使用了宏别名机制：
     - 宏定义：`#define printf printf_`、`#define sprintf sprintf_`、`#define snprintf snprintf_`、`#define vsnprintf vsnprintf_`、`#define vprintf vprintf_`。
     - `printf.h` / `printf.c` 实际导出的 `extern "C"` 函数（共 7 个格式化函数 + 1 个用户回调钩子）：
       1. `printf_(const char* format, ...)`
       2. `vprintf_(const char* format, va_list va)`
       3. `sprintf_(char* buffer, const char* format, ...)`
       4. `snprintf_(char* buffer, size_t count, const char* format, ...)`
       5. `vsnprintf_(char* buffer, size_t count, const char* format, va_list va)`
       6. `fctprintf(void (*out)(char character, void* arg), void* arg, const char* format, ...)`
       7. `vfctprintf(void (*out)(char character, void* arg), void* arg, const char* format, va_list va)`
       8. `void _putchar(char character)`（在 `printf.h` 中声明；只要未定义 `PRINTF_DISABLE_SUPPORT_PUTCHAR`，`printf_` / `vprintf_` 就会调用它，且需由消费方提供定义）。
   - **上游关键缺口**：`mpaland/printf v4.2.2` **没有提供 `vsprintf_` 函数**。在 `printf.c` 内部，`sprintf_` 直接通过 `_vsnprintf(_out_buffer, buffer, (size_t)-1, format, va)` 实现，与 `vsnprintf_(buffer, (size_t)-1, format, va)` 完全等价。
   - 上游仓库内同时包含 `test/`（Catch2、`autotest.c`、`aliasing.c`、`no_putchar.c`）及 `CMakeLists.txt`（要求 `C99`，开启 `-Wall -Wextra -pedantic` / `/W4`）。

2. **`mwrap` 规范调查（`mwrap.md`、`mwrap-licensing.md`、`tests/check_mwrap_repo_identity.lua`）**：
   - `mwrap` 将封装分为**官方封装**（`mcpplibs.mwrap.<lib>`，托管于 `github.com/mcpplibs/<...>-m`）与**个人/第三方封装**（`<owner>.mwrap.<lib>`，索引描述符为 `pkgs/mwrap/<owner>.<lib>.lua`）。
   - 常规 `mwrap` 规范要求通过 `export using` 原样保留上游全局/命名空间符号，优先依赖 `compat.<lib>` 或 vendor 到 `upstream/<lib>/`，包版本与上游对齐（`4.2.2`，tag 为 `mwrap-4.2.2`），封装代码采用 `Apache-2.0` 并原字节保留上游 `LICENSE`（`.gitattributes` 配置 `upstream/** -text`），且每个 `-m` 包需提供可运行的 `templates/<name>/`。

3. **构建与测试工具链（`mcpp` 与 `mcpplibs.mtest`）**：
   - `mcpp` 会将 `[build] include_dirs`（除 `private_include_dirs` 外）传递给下游消费方，且默认库根模块路径为 `src/<包名最后一段>.cppm`（对应 `name = "mpaland_printf"` 即 `src/mpaland_printf.cppm`）。
   - `mcpplibs.mtest`（索引最新版本 `0.11.3`）提供无宏、无头文件的 C++23 模块测试库（`import mcpplibs.mtest;`），在 `mcpp >= 2026.11.8.1` 下可直接声明 `UTest` 用例而无需手写 `main()`；`tests/**/*.cpp` 中每个文件编译为一个独立测试可执行程序。

## 2. 架构决策

### 决策 1：包与模块命名（`zhefeng7110.mwrap.mpaland_printf`）及 `mwrap` 合规性结论

- **决策**：在 `mcpp.toml` 中声明 `namespace = "zhefeng7110.mwrap"`、`name = "mpaland_printf"`、`version = "4.2.2"`，由 `src/mpaland_printf.cppm` 导出根模块 `zhefeng7110.mwrap.mpaland_printf`；GitHub 仓库托管于 `https://github.com/ZheFeng7110/mpaland_printf-m`（同步由 `mpaland.printf-m` 更名为 `mpaland_printf-m`），发布 tag 采用 `mwrap-4.2.2`。
- **对照 `mwrap.md`、`check_package_name.lua` 与 `check_mwrap_repo_identity.lua` 的合规性评估**：
  - **硬性检查（PASS，零 Error）**：
    - `zhefeng7110` 为小写 `[a-z0-9-]+`，未占用官方保留前缀 `mcpplibs.mwrap`。
    - `name = "mpaland_printf"` 为单个原子段（不含 `.` 与 `-m` 后缀；使用下划线 `_` 替代 `-` 符合 C++23 模块标识符语法，对齐 `mcpplibs.mwrap.godot_cpp` 与 `mcpplibs.mwrap.libjpeg_turbo`）。
    - 提交到 `mcpp-index` 时，描述符路径 `pkgs/mwrap/zhefeng7110.mpaland_printf.lua` 满足个人前缀文件名的硬性要求。
  - **推荐性检查（PASS，零 Warning）**：
    - `owner`（`zhefeng7110`）与 GitHub 仓库所属账号（`ZheFeng7110`，忽略大小写）完全匹配，仓库 slug `mpaland_printf-m` 以 `-m` 结尾，且 `repo` 与 `GLOBAL` 下载地址均满足 `tests/check_mwrap_repo_identity.lua` 推荐布局。
- **决策依据**：
  - 相较于 `mpaland.mwrap.printf`（与实际维护者账号 `ZheFeng7110` 不一致）或四段式 `zhefeng7110.mwrap.mpaland.printf`（把 `.` 放入 `name` 会被 `check_package_name.lua` 直接拒绝，放入 `namespace` 则不符合 `<owner>.mwrap` 两段式规范），`zhefeng7110.mwrap.mpaland_printf` 同时明确了封装维护者（`zhefeng7110`）与上游来源（`mpaland`），并完全通过 `mwrap` 与 `mcpp-index` 的全部校验规则。

### 决策 2：通过 `git subtree add --squash` 将上游集成至 `upstream/printf/`

- **决策**：使用以下命令将 `https://github.com/mpaland/printf.git` 的 `v4.2.2` tag 集成至 `upstream/printf/`：
  ```bash
  git subtree add --prefix=upstream/printf --squash https://github.com/mpaland/printf.git v4.2.2
  ```
- **与 `mwrap.md` 的差异与对齐**：
  - 因 `mcpp-index` 无 `compat.printf`，采用仓库内 vendor 方式符合规范。
  - 相较于外部脚本下载解压 tarball，`git subtree add --squash` 能在 Git 历史中以单次压缩提交保留完整上游版本溯源，并支持后续通过 `git subtree pull --squash` 平滑升级。
  - 选择 `upstream/printf/` 子目录（而非直接放在 `upstream/` 根目录）完全对齐 `mwrap-licensing.md` 的 `upstream/<lib>/` 布局，并为 `upstream/` 根目录预留校验/说明文件空间。
- **构建与许可保障**：
  - 在 `.gitattributes` 中增加 `upstream/** -text`，防止 Git 自动换行转换破坏上游源码与 `LICENSE` 字节校验。
  - 在 `mcpp.toml` 中显式指定 `sources = ["src/mpaland_printf.cppm", "upstream/printf/printf.c"]` 与 `c_standard = "c99"`，避免将 `upstream/printf/test/*.c` 误编译进库目标。
  - 仓库顶层 `LICENSE`（`Apache-2.0`）与 `NOTICE`（标明 `mcpp-community` / 封装贡献者）覆盖封装层；`upstream/printf/LICENSE`（MIT）保持原样，并通过 `[[runtime.deploy]]` / `license_files` 一并部署。

### 决策 3：双模式封装层（`include/mpaland/printf.hpp` + C 兼容 + `zhefeng7110.mwrap.mpaland_printf`）

- **对 `mwrap.md` 的显式偏离**：
  - 常规 `mwrap.md` 不允许把上游实体重新放进新的 C++ namespace。
  - 本库主动做出不同设计，原因在于上游 `printf.h` 使用了 `#define printf printf_` 等全局宏：这些宏会污染 C++ 的 `<cstdio>` / `import std;`（例如破坏 `std::printf`），且预处理宏无法由 C++23 模块导出；而若直接导出 `printf_`，C++ 用户被迫使用带下划线的非标准接口名。
- **三层消费形态**：
  1. **C 语言用户（`#include <printf.h>`）**：
     - `mcpp.toml` 配置 `include_dirs = ["include", "upstream/printf"]`。
     - C 代码继续直接包含上游 `printf.h`，沿用原有的宏 API（`printf` 展开为 `printf_` 等），零破坏。
  2. **C++ 头文件用户（`#include <mpaland/printf.hpp>`）**：
     - `include/mpaland/printf.hpp` 内部包含 `<printf.h>`，随后 `#undef` 全部 5 个宏 API（`printf`、`sprintf`、`snprintf`、`vsnprintf`、`vprintf`），并在 `namespace mpaland` 中定义同名 `inline` 转发函数（`mpaland::printf`、`mpaland::vprintf`、`mpaland::sprintf`、`mpaland::snprintf`、`mpaland::vsnprintf`、`mpaland::fctprintf`、`mpaland::vfctprintf`）。
     - **宏卫生处理**：在 `mpaland::*` 声明上沿用 `ATTR_PRINTF` / `ATTR_VPRINTF` 以保留编译期 `-Wformat` 格式串检查，随后视需要 `#undef ATTR_PRINTF` 与 `#undef ATTR_VPRINTF`，避免辅助宏泄漏到 C++ 调用方。
  3. **C++23 模块用户（`import zhefeng7110.mwrap.mpaland_printf;`）**：
     - `src/mpaland_printf.cppm` 在**全局模块片段（`module;`）**中 `#include <mpaland/printf.hpp>`，并在模块作用域内重新导出 `mpaland` 命名空间中的函数：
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
     - 将 `#include <mpaland/printf.hpp>` 放在 GMF（而非在模块 purview 内重新定义 `inline` 函数）可使实体归属于全局模块，从而保证头文件与模块混用时的 ODR 一致性。
     - 遵循 `mwrap.md` 约束：同一翻译单元同时使用 `#include` 与 `import zhefeng7110.mwrap.mpaland_printf;` 时，所有 `#include` **必须**置于首个 `import` 之前（GCC 会拒绝在已声明同实体的模块 `import` 之后再 `#include` 对应头文件）。
- **可变参数转发与上游缺失 `vsprintf_` 的解决方案**：
  - C++ 中带 `...` 的函数无法直接把变参转发给另一个 `...` 函数，因此各封装函数采用 `va_list` 转发：
    - `mpaland::printf(fmt, ...)` -> 通过 `va_start` / `va_end` 转发至 `::vprintf_(fmt, va)`。
    - `mpaland::snprintf(buf, count, fmt, ...)` -> 通过 `va_start` / `va_end` 转发至 `::vsnprintf_(buf, count, fmt, va)`。
    - `mpaland::fctprintf(out, arg, fmt, ...)` -> 转发至 `::vfctprintf(out, arg, fmt, va)`（或使用 `using ::fctprintf;`，采用 `inline` 转发可使 `mpaland` 内全部 API 保持统一的 `"C++"` 链接类型）。
    - **`mpaland::sprintf(buf, fmt, ...)`**：由于上游 `v4.2.2` 未提供 `vsprintf_`，`mpaland::sprintf` 通过 `va_list` 转发至 `::vsnprintf_(buf, static_cast<size_t>(-1), fmt, va)`。经核实 `upstream/printf/printf.c`，`sprintf_` 内部正是调用 `_vsnprintf(_out_buffer, buffer, (size_t)-1, format, va)`，二者执行路径完全一致。
    - `mpaland::vprintf`、`mpaland::vsnprintf`、`mpaland::vfctprintf` 直接转发至 `::vprintf_`、`::vsnprintf_`、`::vfctprintf`。
- **`_putchar` 链接契约**：
  - 默认构建（未定义 `PRINTF_DISABLE_SUPPORT_PUTCHAR`）下，`printf.c` 会编译 `printf_` 与 `vprintf_`，并依赖全局 `extern "C" void _putchar(char)`。
  - `mpaland/printf.hpp` 与 `zhefeng7110.mwrap.mpaland_printf` 均**不**内置 `_putchar` 定义，保持上游由应用方/测试方自行实现（UART、stdout 或内存缓冲）的契约。任何链接默认构建的下游程序或测试都必须在全局作用域提供 `extern "C" void _putchar(char character)`。

### 决策 4：基于 `mtest` 的头文件版与模块版 Smoke 测试

- **决策**：将 `mcpp.toml` 中 `[dev-dependencies]` 的 `gtest = "1.15.2"` 替换为 `mcpplibs.mtest = "0.11.3"`，并在 `tests/` 下维护两套独立测试程序：
  1. `tests/header_smoke_test.cpp`：`#include <mpaland/printf.hpp>`（置于 `import` 之前）+ `import std;` + `import mcpplibs.mtest;`。
  2. `tests/module_smoke_test.cpp`：`import std;` + `import mcpplibs.mtest;` + `import zhefeng7110.mwrap.mpaland_printf;`。
- **测试范围**：
  - 两份测试均使用 `mtest::UTest` 用例（无需手写 `main()`），配合全局 `extern "C" void _putchar(char)` 捕获缓冲，对全部 **7 个**公开 API（`printf`、`vprintf`、`sprintf`、`snprintf`、`vsnprintf`、`fctprintf`、`vfctprintf`）逐一执行 smoke 验证。
  - 头文件测试额外校验 `#include <mpaland/printf.hpp>` 之后 `printf`、`sprintf`、`snprintf`、`vsnprintf`、`vprintf` 宏已被正确 `#undef`。
- **工具链版本提示**：
  - `.xlings.json` 声明 `mcpp = "2026.12.7.2"`，当前环境已安装 `2026.11.27.1`；后续执行构建与测试前建议先运行 `xlings install` 对齐版本。

## 3. 影响与风险

- **正面收益**：
  - 为 C++ 头文件和 C++23 模块用户同时提供干净的 `mpaland::printf` 接口，彻底消除全局宏污染。
  - 为 C 用户完整保留上游 `printf.h` 宏接口。
  - 基于 `git subtree add --squash` 的上游集成清晰可追溯、易于升级。
- **潜在风险与缓解措施**：
  - **`_putchar` 未定义链接错误**：只要链接了默认编译的 `printf.o`，即便只调用 `snprintf` 也需提供 `_putchar`。缓解：在 `README` 与模板中写明 `_putchar` 契约，必要时后续可增加 `disable-putchar` feature（对应 `PRINTF_DISABLE_SUPPORT_PUTCHAR`）。
  - **头文件与模块包含顺序**：在模块 `import` 之后再 `#include` 头文件会被 GCC 拒绝。缓解：在 `README` 中按 `mwrap.md` 明确说明 `#include` 必须位于 `import` 之前。

## 4. 后续实施清单

1. 将 GitHub 仓库与本地 `origin` 远程更名为 `ZheFeng7110/mpaland_printf-m`。
2. 执行 `git subtree add --prefix=upstream/printf --squash https://github.com/mpaland/printf.git v4.2.2`。
3. 在 `.gitattributes` 中增加 `upstream/** -text`。
4. 更新 `mcpp.toml`（配置 `namespace = "zhefeng7110.mwrap"`、`name = "mpaland_printf"`、`version = "4.2.2"`、`sources`、`include_dirs`、`c_standard = "c99"`、`mcpplibs.mtest = "0.11.3"`、`[package.metadata.mwrap]`、`[[runtime.deploy]]`）。
5. 实现 `include/mpaland/printf.hpp` 与 `src/mpaland_printf.cppm`（移除占位文件 `src/mylib.cppm`）。
6. 实现 `tests/header_smoke_test.cpp` 与 `tests/module_smoke_test.cpp`（移除占位文件 `tests/mylib_test.cpp`）。
7. 更新 `examples/basic/`、`templates/`、`NOTICE` 及 `README.md` / `README.zh.md`，并运行 `mcpp build`、`mcpp test` 与示例程序验证。

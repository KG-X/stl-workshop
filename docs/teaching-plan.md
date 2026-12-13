# STL 容器工坊 · 教学计划

> **最后更新** 2026-12-13
> **性质**：活文档——随课程推进持续勾选进度、追加决策记录。
> **读者**：学员本人 + 辅助 AI。本文由 `README.md` 与 `AGENTS.md` 引用。
> **配套**：String 设计与 D13–D22 决策见 [string-design.md](string-design.md)；通用工程原则见 [engineering-notes.md](engineering-notes.md)。

---

## 1. 项目目标

1. **从 0 到 1 手写 STL 风格容器**（String → Vector → …），吃透背后的内存模型、值语义与设计取舍；
2. **同步学会现代 C++ 工程化**：CMake（多配置 / 跨平台 / Presets）、Git、VSCode 调试、标准化测试（Catch2 + CTest）、CI、AI 协作规范。

## 2. 环境基线（2026-10-27 首验；2026-12-13 更新）

| 端      | 组件           | 版本 / 状态                                                                  |
| ------- | -------------- | ---------------------------------------------------------------------------- |
| Windows | IDE            | VSCode（主）+ Visual Studio Community 2019（备胎）                           |
| Windows | 编译器         | MSVC v142，工具集 14.29.30133（完整 C++17；x64 支持 ASan）                   |
| Windows | CMake          | 4.3.2（`D:\cmake-4.3.2-windows-x86_64`），默认生成器 `Visual Studio 16 2019` |
| Windows | Git            | 2.56.1                                                                       |
| WSL2    | 发行版         | Ubuntu 22.04                                                                 |
| WSL2    | 编译/构建/调试 | g++ 11.4.0、gdb 12.1、GNU Make 4.3、ninja 1.10.1                             |
| WSL2    | CMake          | 3.22.1（Ubuntu 22.04 apt 上限；本计划够用，见下）                            |
| CI      | GitHub Actions | ubuntu-22.04（g++ 11）、windows-2022（VS2022 + Ninja）                       |

**说明**

- Ubuntu 22.04 官方 apt 源的 cmake 上限就是 3.22.1。本计划采用 CMakePresets **version 3** 规范（要求 CMake ≥ 3.21），双端通吃；将来确需新特性时，再经 Kitware 官方 apt 源升级，现阶段不做。
- 源码单副本放 `E:\Code\STL`（WSL 视角 `/mnt/e/Code/STL`）；CMake 工程根为 `stl/`，**所有 cmake/ctest 命令在 `stl/` 下执行**，双端 build 目录（`stl/build/<preset>`）彼此独立、互不污染。
- GitHub Actions：ubuntu-22.04 + windows-2022；Windows runner 无 VS2019 镜像，CI 用 VS2022 的 cl + Ninja（`win-msvc-ninja*`），本机仍用 VS2019 生成器。

## 3. 目录结构（第 1 课起，持续演进）

```
E:\Code\STL\                  ← 仓库根 = 课程容器
├── .git\
├── .gitignore  .gitattributes     ← git 治理（全库政策，留根）
├── .vscode\                # 调试与构建配置（需指路 stl/）
├── .clang-format  .editorconfig   # 全库风格政策，留根
├── .github\workflows\             # CI（ci.yml）与 tag 发布（release.yml）
├── LICENSE  THIRD_PARTY_NOTICES.md # MIT 与第三方声明
├── AGENTS.md  README.md          # 课程级说明与导航，留根
├── docs\
│   ├── teaching-plan.md          # 课程目标/进度/决策记录（附录 A）
│   ├── string-design.md          # String 契约、设计与 D13–D22
│   └── engineering-notes.md      # 通用工程原则与实践
└── stl\                     ← ★ 完整独立的 CMake 工程（可整体搬走）
    ├── CMakeLists.txt      # 唯一构建脚本：project(stl) + 库 + tests + examples
    ├── CMakePresets.json   # 双端统一入口
    ├── README.md           # 库门面（当前状态/构建/契约入口）
    ├── include\stl\        # 对外头文件（version.hpp.in、string.hpp …）
    ├── src\                # 私有实现（string.cpp）
    ├── third_party\catch2\ # vendored Catch2 v3.16.1（构建源码，BSL-1.0）
    ├── examples\           # 库的消费者（每容器一个演示）
    └── tests\              # Catch2 测试；共享样本/诊断在 support/
```

## 4. 课程路线图（内嵌进度）

> 更新规则：每完成一课/里程碑，勾选并在末尾注日期。

### 阶段 A：工程从 0 到 1

- [x] 第 0 课 · 双端环境验证（2026-10-27）
- [x] 第 1 课 · 工程骨架：git init、目录、CMakeLists、CMakePresets、.gitignore / .gitattributes、hello world 双端构建；彩蛋：cl.exe 与 g++ 手工编译各一次（2026-10-27 双端验收通过）
- [x] 第 2 课 · 调试闭环：Windows cppvsdbg + WSL gdb 各实战一次，抓教师埋的 bug（2026-10-29 双端验收通过）
- [x] 第 3 课 · AI 规范落地：.clang-format、.editorconfig、AGENTS.md、README.md、提交规范（2026-10-29 验收通过；风格含 Stroustrup 大括号）

### 阶段 B：实现 String（M1 → M8，每里程碑走 §5 SOP）

| #   | 主题               | 核心概念                                                                                                                     | 完成           |
| --- | ------------------ | ---------------------------------------------------------------------------------------------------------------------------- | -------------- |
| M1  | 数据成员与生命周期 | char* + size + capacity、类不变量、构造/析构、RAII                                                                           | [x] 2026-10-29 |
| M2  | 拷贝语义           | 深拷贝、自赋值安全、强异常保证（容量策略感知的赋值；因容量策略弃用 copy-and-swap）；ASan 亲见浅拷贝 double-free              | [x] 2026-11-14 |
| M3  | 移动语义           | 移动构造/赋值、noexcept、被移后状态（空串，capacity 不保证）、std::move 真相                                                 | [x] 2026-11-20 |
| M4  | 容量管理           | reserve、2 倍扩容、均摊 O(1)、shrink_to_fit、push_back(char) 增长入口、容量上限溢出防护                                      | [x] 2026-11-23 |
| M5  | 访问与修改         | operator[] vs at()、append / +=、自引用别名、内嵌 '\0' 语义、强异常保证                                                      | [x] 2026-12-01 |
| M6  | 运算符与 I/O       | compare、六个非成员关系运算符、按值 operator+、非成员 << / >>（无 friend、无 width/fill、输入强目标保证）                    | [x] 2026-12-02 |
| M7  | 迭代器             | raw pointer iterator/const_iterator、begin/end/cbegin/cend、rbegin/rend、data/front/back、pop_back、range-for/算法、失效规则 | [x] 2026-12-03 |
| M8  | 进阶（选）         | SSO、异常安全等级、与 std::string 全面对照；带长度构造、内嵌 `'\0'`、`operator""_s`、erase/insert                            | [x] 2026-12-09 |

> **M7 契约（2026-12-03 记）**：`iterator = char*`，`const_iterator = const char*`；`end == data() + size()`，不含结尾 `'\0'`；`rbegin/rend` 使用 `std::reverse_iterator`；`front/back/pop_back` 的前置条件是 `!empty()`，`data()` 空串仍有效；任何改变 size/capacity 的操作使迭代器/指针/引用失效。

> **M6 范围裁剪（2026-12-02 记）**：比较与 I/O 全部非成员、不用 friend；`operator<<` 只写字节，不实现 width/fill；`operator>>` 不实现 width，无 token 时目标不变（强于 std），读取失败不回滚流；`operator+` 按值接收左操作数并在成功路径返回局部对象。

> **M8 交付物（2026-12-09）**：SSO、带长度/填充构造、字面量 `_s`、`erase`、`insert`（含自引用与长度感知原语）已完成；契约、实现取舍与 D13–D22 见 [string-design.md](string-design.md)。四套 preset + ASan 全绿；子阶段 4（总结、代码/测试结构复查、注释与文档收尾）已完成，M8 已勾选。

### 阶段 C：测试工程化与 String 测试重构

| #    | 主题                | 核心内容                                                                                                                                                                                                       | 完成           |
| ---- | ------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------- |
| C1-1 | 测试环境配置        | Catch2 v3.16.1 构建源码 vendored 到 `stl/third_party/catch2/`；CMake `add_subdirectory` + `Catch2::Catch2WithMain` + `catch_discover_tests(PRE_TEST)`；四套 preset 冒烟；保留 BSL-1.0 LICENSE 与 `VENDORED.md` | [x] 2026-12-10 |
| C1-2 | Catch2 学习         | 参考旧 `test_string.cpp`，学员手写 6–8 个代表性 `TEST_CASE`（`SECTION`/`REQUIRE`/`CHECK`/`CHECK_THROWS_AS`/`GENERATE`）；AI 只 review，不代写                                                                  | [x] 2026-12-11 |
| C2-0 | 重构准备            | 共享样本层 `string_samples.hpp`、`StringMaker`、字节 helper；构造 pilot；旧测试覆盖清单                                                                                                                        | [x] 2026-12-11 |
| C2-1 | String 测试全量重构 | 构造/拷贝/移动/swap → 容量/SSO/push_back/pop_back → 访问/append/compare/operator+/IO → 迭代器/literals/erase/insert；数据驱动契约测试 + 场景/白盒分层；新旧双跑                                                | [x] 2026-12-11 |
| C2-2 | 收尾                | 删除 `mini_test` / 旧 `test_string` / C1 学习测试；`test_string_catch2` 收口为 `test_string`；测试契约并入 `docs/string-design.md` 测试部分；`stl/README.md` 写测试指令与原则                                  | [x] 2026-12-11 |
| C3-1 | 远程仓库            | GitHub public + MIT；`LICENSE`/`THIRD_PARTY_NOTICES`；推送 main + `backup/manual-tests-baseline` 与 tag；分支保护                                                                                              | [x] 2026-12-13 |
| C3-2 | CI/CD               | GitHub Actions：Linux/Windows/ASan；tag 触发 Release 源码包                                                                                                                                                    | [x] 2026-12-13 |

> **C1 分工（2026-12-10 定）**：环境配置由学员操作、AI 逐步引导；C1 测试代码全部由学员手写，AI 只 review。C2 分工在 C2 启动时再定。
>
> **迁移原则（已完成）**：迁移期间增量双跑，旧 `mini_test` 与新 Catch2 同时全绿后再删除旧框架；旧测试函数逐项有对应新测试，不允许静默丢覆盖。C2-2 已删除旧框架。
>
> **Catch2 机制**：CTest 粒度为 `TEST_CASE`；`SECTION`/`GENERATE` 不单独成 CTest 条目；`catch_discover_tests` 用 `PRE_TEST`。
>
> **文档落点**：测试契约进 `docs/string-design.md` 的测试部分（C10 为主，C11/C13 链接）；全工程测试指令与原则进 `stl/README.md`。
>
> **C2-1 内部按“构造/拷贝/移动/swap → 容量/SSO → 访问/append/compare/IO → 迭代器/literals/erase/insert”的顺序实现并逐段验证**；C2-2 收尾。C3 的仓库名/署名/Release 版本在 C3 启动时讨论。

> **C3 完成（2026-12-13）**：`v0.1.0` 已发布（[Release](https://github.com/KG-X/stl-workshop/releases/tag/v0.1.0)）；源码包 SHA256 与 tag 重建一致，解压后 Linux 构建 + 79 测试全绿。

#### C3 分课大纲（2026-12-12 定）

> C3 拆成 10 课（L0–L9），每课按 §5 SOP：教师讲概念 → 学员操作/回答 → review → 学员确认 → 才落盘/提交。
> 配置文件（preset / workflow）须经学员批准后才写入，不提前代写；本表随进度勾选。
> 已定参数：仓库 `stl-workshop`（public）、MIT（2026 KG-X）、SSH + 网页建库、main 走 PR + 必需检查、Release 前重跑全矩阵；D27 记录 preset 命名规则。

| 课次 | 主题                 | 核心内容 / 产出                                                                                     | 验收                             | 里程碑 | 完成           |
| ---- | -------------------- | --------------------------------------------------------------------------------------------------- | -------------------------------- | ------ | -------------- |
| L0   | 远程仓库概念         | local/remote、`origin`、tracking branch、轻量 vs 附注 tag、公开仓库边界                             | 口答 3 道概念题                  | C3-1   | [x] 2026-12-12 |
| L1   | LICENSE 与第三方声明 | MIT、Catch2 BSL-1.0、`THIRD_PARTY_NOTICES`；确认版权署名                                            | 文件定稿                         | C3-1   | [x] 2026-12-12 |
| L2   | SSH + 建库 + 首推    | 加公钥、网页建空仓库、`remote add`、push main/备份分支/tag；SSH 走 443                              | `ssh -T` 成功；远端三样齐全      | C3-1   | [x] 2026-12-13 |
| L3   | 分支与 tag 保护      | Rulesets、bypass；main 基线保护（PR/禁删除/禁 force push）；required checks 留到 L7                 | 直接 push main 被拒；PR 才能合并 | C3-1   | [x] 2026-12-13 |
| L4   | CI preset 设计       | 生成器/单多配置；`win-msvc-ninja`/`win-msvc-ninja-asan`；Linux 两套改名 `linux-gcc*` 并显式钉编译器 | `cmake --list-presets` 正确      | C3-2   | [x] 2026-12-13 |
| L5   | `ci.yml` 逐段        | 触发、权限、并发、matrix、MSVC 环境、ASan                                                           | YAML 校验通过                    | C3-2   | [x] 2026-12-13 |
| L6   | `release.yml` 逐段   | `workflow_call`、tag/版本校验、`git archive`、`gh release`、幂等                                    | 本地 dry-run 通过                | C3-2   | [x] 2026-12-13 |
| L7   | 首次 CI 与排错       | 4 个 job 日志；ASan `/RTC1`、Ninja 缺失等                                                           | 4 个 check 全绿                  | C3-2   | [x] 2026-12-13 |
| L8   | 文档同步             | 勾选 C3-1、D27/D28、engineering-notes、README badge；C3-2 待 Release 后补勾 | 文档一致                         | C3-2   | [x] 2026-12-13 |
| L9   | `v0.1.0` Release     | tag、verify→release、下载资产并解压构建 | 3 个资产可用                     | C3-2   | [x] 2026-12-13 |

> L0–L3 对应 C3-1；L4–L9 对应 C3-2；L8 收尾文档，L9 完成端到端 Release。

### 阶段 D：Vector 与后续容器

- Vector（placement new、显式析构、reallocate 移动而非拷贝、异常安全）→ List / 简易 HashTable / allocator。
- 测试应用：Catch2 `TEMPLATE_TEST_CASE` / fixture / 异常测试；CI 作为双端 + ASan 门禁。

## 5. 每课固定节奏（SOP）

1. 教师：本课目标 + 前置概念 + 2~3 道设计思考题；
2. 学员：口答思考题，教师纠偏；
3. 学员：按接口骨架实现（教师只给声明与注释，不给实现体）；
4. 学员：编译 + 跑测试，回报结果；
5. 教师：review，按 🔴错误 / 🟡建议 / 🔵风格 三级给意见；
6. 学员：修复 → commit（`feat:` / `test:` / `docs:` / `chore:`）。

## 6. 协作约定（师生 + 人机）

- 人机协作红线、AI 可做的事项与授权规则以 [AGENTS.md](../AGENTS.md) 为准，本文不复制。
- 教学节奏按 §5 SOP；学员可对具体任务宣布“这个你来改”，授权仅对当次任务有效。
- 纯模板性、手抄易错的配置文件（`.clang-format`、`.vscode/`、`AGENTS.md` 骨架等）经学员批准可由 AI 直接生成。

---

## 附录 A · 决策记录（ADR-lite）

| #   | 议题           | 结论                                                                                                                                                                                                                                                                                  | 一句话理由                                                                      |
| --- | -------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------- |
| D1  | 工具链         | Windows=MSVC（VS2019），Linux=WSL2 gcc；不引入 MSYS2                                                                                                                                                                                                                                  | 双生态恰好覆盖多配置/单配置两种构建范式，正是学习目标                           |
| D2  | C++ 标准       | C++17 起步                                                                                                                                                                                                                                                                            | 聚焦容器本质；M6 后视需要评估升 C++20                                           |
| D3  | 目录布局       | `include/stl` + `src` + `tests` + `examples` + `third_party` + `docs`（Pitchfork 精神）                                                                                                                                                                                               | 公开/私有以 include 划界；生态与 AI 最熟悉的形态                                |
| D4  | 测试路线       | 先手写微型断言框架，阶段末期可选引入 doctest                                                                                                                                                                                                                                          | 先懂原理，再上工程工具                                                          |
| D5  | 调试           | VSCode 为唯一主界面（Windows 用 cppvsdbg，WSL 用 Remote-WSL + gdb）；VS2019 作重型备胎                                                                                                                                                                                                | 一套键位心智，双端通吃                                                          |
| D6  | 换行/编码      | 仓库统一 LF + UTF-8（.gitattributes + .editorconfig 把关）                                                                                                                                                                                                                            | 跨平台双端构建的卫生前提                                                        |
| D7  | 构建入口       | CMakePresets.json（version 3）：`win-msvc` / `linux-gcc` 双 preset（D27 改名）                                                                                                                                                                                                        | 两端同一命令：`cmake --preset <名>`                                             |
| D8  | 命名           | 文件/目录名用 ASCII，内容可中文                                                                                                                                                                                                                                                       | 工具链与 AI 兼容性最佳（本文档即此规则首例）                                    |
| D9  | 仓库分层       | 仓库根 = 课程容器（git 治理 + docs）；`stl/` = 完整独立 CMake 工程（库与 tests/examples 同住）                                                                                                                                                                                        | 兑现"独立成活"承诺；贴近 fmt/spdlog 式库仓库形态                                |
| D10 | 代码风格       | clang-format：Google 基线 + 4 空格 + 100 列 + 指针贴类型 + Stroustrup 大括号（函数体换行、控制语句同行、else/catch 另起）                                                                                                                                                             | 学员拍板；风格交工具执行，人只审阅                                              |
| D11 | 头文件后缀     | 全库统一 `.hpp`（不用 `.h`）                                                                                                                                                                                                                                                          | 明确"C++ 专用头"信号；避免 version.hpp / string.h 混用；与平台 C 头天然区分     |
| D12 | 编码策略       | 内部统一 UTF-8；库/测试字符串字面量用 ASCII，中文只进注释；应用文案用 `u8` + 边界转换（控制台 `SetConsoleOutputCP`、Qt `/utf-8`、Win32 资源文件）                                                                                                                                     | 规避 MSVC C4819 与控制台乱码；库不产出人类文案                                  |
| D23 | 阶段 C 路线    | 阶段 C = C1 测试环境/Catch2 学习 + C2 String 测试重构 + C3 远程仓库与 CI/CD；C1 2 课；C2 数据驱动 + 场景/白盒分层；增量双跑                                                                                                                                                           | 先把测试基建做稳，再让 Vector 直接受益                                          |
| D24 | 测试框架与依赖 | Catch2 v3.16.1 构建源码 vendored 到 `stl/third_party/catch2/`（保留 `CMake/`、`src/`、`extras/`，裁剪上游 `tests/`、`docs/`；不用 FetchContent/amalgamated）；`add_subdirectory` + `Catch2::Catch2WithMain` + `catch_discover_tests(PRE_TEST)`；保留 BSL-1.0 LICENSE 与 `VENDORED.md` | 双端离线可复现；许可证合规；CTest 按 `TEST_CASE` 粒度                           |
| D25 | 远程与 CI/CD   | GitHub public + MIT；CI 覆盖 Linux/Windows/ASan；tag 触发 Release 源码包；C3 启动时再定仓库名/署名/版本                                                                                                                                                                               | 完成从本地到远程的工程闭环                                                      |
| D26 | 库版本策略     | CMake `project(stl VERSION ...)` 唯一来源；`configure_file` 生成 `version.hpp`；文档只保留最后更新日期；发布 tag `vX.Y.Z`，`0.x` 允许 minor 破坏性变更                                                                                                                                | 消除多处手写版本；C3 打包/CI 直接消费 CMake 版本                                |
| D27 | preset 命名    | 规则 `<os>-<compiler>[-<generator>][-asan]`；`linux-ninja`→`linux-gcc`、`linux-asan`→`linux-gcc-asan`；Linux 显式 `CMAKE_CXX_COMPILER=g++`，Windows Ninja 显式 `cl`；CI Windows 用 `win-msvc-ninja*`                                                                                  | 编译器作主轴；生成器仅在 Windows 双生成器时入名消歧；显式编译器避免环境默认漂移 |
| D28 | 文档信息架构   | 完整 D1–D28 决策表放在文末附录 A；正文不设决策章节；决策 ID 稳定 | 正文只保留目标、环境、目录、进度与协作；决策按需查阅 |

> **String 设计决策 D13–D22** 已移至 [string-design.md](string-design.md) 的 ADR 附录；本表保留课程、工具链与工程约定 D1–D12，以及阶段 C/D 路线 D23–D28，避免教学计划与设计文档两处维护。

> **D4 更新（2026-12-10）**：手写 mini_test 阶段已完成；阶段 C 按 D23/D24 引入 Catch2 v3.16.1，不再采用 doctest 路线。D4 保留为历史决策。

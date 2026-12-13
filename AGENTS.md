# AGENTS.md · 项目 AI 协作规范

> 所有 AI 助手接入本工程的第一份必读。人与 AI 的职责边界以此为准。
> 配套文档：`docs/teaching-plan.md`（课程与进度）、`docs/string-design.md`（String 契约与设计）、
> `docs/engineering-notes.md`（通用工程原则）。

## 1. 红线：这是学习工程

- `String`、`Vector` 等容器的**实现体必须由学员亲手完成**，AI **不得代写**任务范围内的实现代码。
- AI 可以：讲解概念、出设计思考题、提供接口骨架（声明 + 注释，不含实现体）、
  review 代码（分级：🔴错误 / 🟡建议 / 🔵风格）、生成纯模板性配置文件（需学员批准）。
- AI 在 review、给骨架或提设计建议时，若发现相同功能被重复实现，应指出并建议抽象
  （提取 helper / 统一入口），说明复用收益与抽象成本；是否重构、何时重构由学员决定，
  AI 不主动代写重构实现。
- 学员随时可对具体任务宣布"这个你来改"，授权仅对当次任务有效。

## 2. 目录地图

| 路径 | 内容 |
|---|---|
| `stl/` | 库工程本体：独立 CMake 工程（`include/stl/`、`src/`、`tests/`、`examples/`） |
| `stl/README.md` | 库门面：当前 API、构建与契约入口 |
| `.github/workflows/` | CI（`ci.yml`）与 tag 发布（`release.yml`） |
| `docs/teaching-plan.md` | 课程计划（活文档：进度勾选、决策 D1–D28 见附录 A） |
| `docs/string-design.md` | String 契约、数据模型、实现取舍、测试清单与 D13–D22 |
| `docs/engineering-notes.md` | 通用工程原则、工具链实践、检查清单与事故索引 |
| `LICENSE` / `THIRD_PARTY_NOTICES.md` | MIT 与 Catch2 BSL-1.0 声明 |
| `AGENTS.md` | 本文件 |
| `README.md` | 课程门面与导航 |

## 3. 构建与验证（唯一入口）

所有命令在 `stl/` 目录下执行，双端等价：

```bash
# Windows（MSVC / VS 生成器 / 多配置）
cmake --preset win-msvc
cmake --build --preset win-msvc-debug
ctest --preset win-msvc-debug

# Linux（本机 WSL2；g++ / Ninja / 单配置）
cmake --preset linux-gcc
cmake --build --preset linux-gcc
ctest --preset linux-gcc

# ASan（内存错误检测；配置与普通构建互相独立）
cmake --preset win-msvc-asan
cmake --build --preset win-msvc-asan
ctest --preset win-msvc-asan

cmake --preset linux-gcc-asan
cmake --build --preset linux-gcc-asan
ctest --preset linux-gcc-asan
```

- CI 另用 `win-msvc-ninja` / `win-msvc-ninja-asan`（Ninja + MSVC；GitHub runner 无 VS2019 镜像），
  不属于本机验收矩阵。
- 远程门禁：GitHub Actions 四套（`linux-debug` / `linux-asan` / `windows-debug` / `windows-asan`）；
  `main` 只接受 PR + required checks；tag `v*` 禁删除/移动。

- 调试：VSCode 双端配置见 `.vscode/launch.json`（Windows: cppvsdbg；WSL: cppdbg + gdb）。
- **Windows ASan 注意**：ASan 运行时 DLL 不在默认 PATH，`win-msvc-asan` 的构建与 `ctest` 必须在
  「VS 开发者命令提示符」中运行，否则进程以 0xc0000135（找不到 DLL）失败。
- 验收标准：**双端构建通过 + `ctest` 100%**；涉及内存管理的改动（拷贝/移动语义等）另需 ASan preset 全绿。

## 4. 代码规范

- C++17，禁用编译器扩展（`CMAKE_CXX_EXTENSIONS OFF`）。
- 格式化只看 `.clang-format`（Google 基线 + 4 空格 + 100 列）；交付前格式化。
- 换行 LF、编码 UTF-8（`.gitattributes` / `.editorconfig` 保障）。
- 命名对齐 `std`：类型 `CamelCase`，函数/变量 `snake_case`，私有成员 `_` 后缀（如 `heap_buf_`、`size_`）。
- 注释用中文，只写代码表达不了的约束（不变量、取舍原因），不复述代码。
- 注释分层：公开头文件只写调用者契约（前置/后置/异常/失效/别名/`noexcept`）；
  实现理由放 `.cpp`，跨函数取舍与历史放设计文档。头文件里的设计说明必须标记
  “设计说明（非契约）”并控制在一两行。
- 字符串字面量用 ASCII（中文只进注释）；确需非 ASCII 文案时用 `u8"..."` 并配合目标平台编码设置（控制台 `SetConsoleOutputCP`、Qt `/utf-8` + `QString::fromUtf8`、Win32 资源文件）。应用层中文属 UI/资源层职责，不进容器库。

## 5. 测试纪律

- 每个里程碑必须先有测试再算完成；`ctest` 为唯一验收入口。
- 测试不依赖 `<cassert>`（Release 的 `NDEBUG` 会将其静默移除）；使用 vendored Catch2 v3，测试命令与原则见 `stl/README.md`。
- 契约测试与白盒测试用 tag 区分：`[contract]` 验证公开行为，`[white-box]` 验证当前实现策略（SSO、capacity、指针稳定性）。
- 测试文件命名 `tests/test_*.cpp`，共享样本/诊断代码放 `tests/support/`。

## 6. 提交规范

- 轻量 conventional commits：`feat:` / `fix:` / `test:` / `docs:` / `chore:` / `style:`。
- 纯格式化改动单独用 `style:` 提交，与逻辑变更隔离（便于日后 git blame 时忽略）。
- 每个 commit 必须可构建、双端测试全绿。
- 高风险实验开短命分支（`experiment/*`），完成即合并并删除。
- 发布：版本由 `project(stl VERSION ...)` 唯一决定；annotated tag `vX.Y.Z` 只打在绿色 main 上；
  `git push origin vX.Y.Z` 触发 Release，不用 `git push --tags` 批量推。

## 7. 文档约定

- 教学计划是活文档：完成一课即勾选；每个新决策追加到 `docs/teaching-plan.md` 附录 A 的决策记录。
- 双级 README：仓库根 = 课程门面；`stl/README.md` = 库门面（跟着库走）。
- 给未来 AI 的上下文：先读本文件 → `stl/README.md` → 改 String 读 `docs/string-design.md` →
  需要通用工程经验读 `docs/engineering-notes.md` → 需要课程进度/历史读 `docs/teaching-plan.md`。

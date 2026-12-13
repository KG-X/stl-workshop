# stl · 手写 STL 风格容器库

学习工程 [Learning_STL](../README.md) 的产线：一个从零实现的 STL 风格容器库。
目标是吃透内存模型、值语义与设计取舍——每一行实现都由学员亲手完成。

本目录是一个**完整独立的 CMake 工程**：整体搬走即可单独构建。

## 当前状态

- 版本由 CMake `project(stl VERSION ...)` 唯一决定；公开头文件 `version.hpp` 在构建目录生成
- `stl` 为 **STATIC** 库（`src/string.cpp`）
- 已实现 `String`（M1–M8）：构造/拷贝/移动、容量管理、访问/追加、比较/I/O、迭代器、SSO、带长度/填充构造、`erase`/`insert`、`_s` 字面量
- String 测试已迁移到 Catch2 v3.16.1（vendored 在 `third_party/catch2/`），旧的 `mini_test` 与旧测试文件已删除

## 构建与测试

在本目录（`stl/`）下执行：

| 端                 | 配置             | 构建             | 测试             |
| ------------------ | ---------------- | ---------------- | ---------------- |
| Windows（MSVC）    | `win-msvc`       | `win-msvc-debug` | `win-msvc-debug` |
| Windows ASan       | `win-msvc-asan`  | `win-msvc-asan`  | `win-msvc-asan`  |
| Linux（WSL2；GCC） | `linux-gcc`      | `linux-gcc`      | `linux-gcc`      |
| Linux ASan         | `linux-gcc-asan` | `linux-gcc-asan` | `linux-gcc-asan` |

```bash
cmake --preset win-msvc
cmake --build --preset win-msvc-debug
ctest --preset win-msvc-debug
```

命名规则：`<os>-<compiler>[-<generator>][-asan]`。Linux 固定 Ninja，故省略生成器。

Windows ASan 的构建与 `ctest` 需在 VS 开发者命令提示符中运行（运行时 DLL 不在默认 PATH）；
完整验证入口见 [AGENTS.md](../AGENTS.md) §3。

## 测试

测试框架：**Catch2 v3.16.1**（源码 vendored 在 `third_party/catch2/`，不走 FetchContent）。
`test_string` 是一个 Catch2 可执行文件；CTest 通过 `catch_discover_tests(... ADD_TAGS_AS_LABELS)`
按 `TEST_CASE` 注册，并把 Catch2 tag 映射为 CTest label。

### 命令

```bash
# 双端 Debug
ctest --preset win-msvc-debug
ctest --preset linux-gcc

# ASan
ctest --preset win-msvc-asan     # 在 VS 开发者命令提示符中
ctest --preset linux-gcc-asan    # Linux ASan 同时是 LSan 泄漏门禁
```

构建仍是三个入口：

```bash
cmake --preset <configure>
cmake --build --preset <build>
ctest --preset <test>
```

### 筛选

```bash
# 按 CTest label（tag）筛选
ctest --preset win-msvc-debug -L contract
ctest --preset win-msvc-debug -L white-box
ctest --preset win-msvc-debug -L self-ref
ctest --preset win-msvc-debug -L construction

# 按测试名
ctest --preset win-msvc-debug -R "String append"

# 只看不跑
ctest --preset win-msvc-debug -N -L contract
```

直接运行 Catch2 时可用 tag：

```bash
# WSL
./build/linux-gcc/test_string "[string]"
./build/linux-gcc/test_string "[string][construction]"
./build/linux-gcc/test_string "~[smoke]"

# Windows
build/win-msvc/Debug/test_string.exe "[string]"
```

Catch2 默认随机顺序运行测试；测试必须相互独立，不能依赖声明顺序。

### 测试原则

- `[contract]`：用户可依赖的公开行为；不依赖指针身份、是否原地复用等实现策略。
- `[white-box]`：当前实现策略，常配 `[sso]` / `[capacity]`；实现策略变化时允许改写。
- `[self-ref]` / `[embedded-null]` / `[exception]` / `[c-string]`：横切场景标签。
- 样本层在 `tests/support/string_samples.hpp`：只描述内容形态；SSO 边界不进通用样本。
- 内嵌 `'\0'` 的内容断言用 `size()` + 字节比较，不用 `strcmp` / `strlen`。
- 测试文件按关注点拆分：`test_string_<feature>.cpp`；共享诊断/样本放 `tests/support/`。
- String 测试契约与分层说明见 [docs/string-design.md](../docs/string-design.md) 的 C10.1。

## 设计约定

- C++17，禁用编译器扩展（`CMAKE_CXX_EXTENSIONS OFF`）
- 命名对齐 `std`：类型 `CamelCase`，函数/变量 `snake_case`，私有成员 `_` 后缀
- 类不变量：`size_ <= capacity_`，`capacity_ == kLocalCapacity` 时为 SSO，否则为堆；
  `data()[size_] == '\0'`
- String 的契约、实现取舍与决策见 [docs/string-design.md](../docs/string-design.md)

## 许可证

本库代码采用 MIT；单独分发 `stl/` 时请一并带上仓库根 `LICENSE` 与 `THIRD_PARTY_NOTICES.md`
（Catch2 为 BSL-1.0），完整声明见 [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md)。

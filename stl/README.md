# stl · 手写 STL 风格容器库

学习工程 [Learning_STL](../README.md) 的产线：一个从零实现的 STL 风格容器库。
目标是吃透内存模型、值语义与设计取舍——每一行实现都由学员亲手完成。

本目录是一个**完整独立的 CMake 工程**：整体搬走即可单独构建。

## 当前状态

- 版本 **0.1.0**；`stl` 为 **STATIC** 库（`src/string.cpp`）
- 已实现 `String`（M1–M8）：构造/拷贝/移动、容量管理、访问/追加、比较/I/O、迭代器、SSO、带长度/填充构造、`erase`/`insert`、`_s` 字面量
- 下一步：异常安全对照与 Vector 阶段（另行规划）

## 构建与测试

在本目录（`stl/`）下执行：

| 端 | 配置 | 构建 | 测试 |
|---|---|---|---|
| Windows（MSVC） | `win-msvc` | `win-msvc-debug` | `win-msvc-debug` |
| Windows ASan | `win-msvc-asan` | `win-msvc-asan` | `win-msvc-asan` |
| WSL（g++/Ninja） | `linux-ninja` | `linux-ninja` | `linux-ninja` |
| WSL ASan | `linux-asan` | `linux-asan` | `linux-asan` |

```bash
cmake --preset win-msvc
cmake --build --preset win-msvc-debug
ctest --preset win-msvc-debug
```

Windows ASan 的构建与 `ctest` 需在 VS 开发者命令提示符中运行（运行时 DLL 不在默认 PATH）；
完整验证入口见 [AGENTS.md](../AGENTS.md) §3。

## 设计约定

- C++17，禁用编译器扩展（`CMAKE_CXX_EXTENSIONS OFF`）
- 命名对齐 `std`：类型 `CamelCase`，函数/变量 `snake_case`，私有成员 `_` 后缀
- 类不变量：`size_ <= capacity_`，`capacity_ == kLocalCapacity` 时为 SSO，否则为堆；
  `data()[size_] == '\0'`
- String 的契约、实现取舍与决策见 [docs/string-design.md](../docs/string-design.md)

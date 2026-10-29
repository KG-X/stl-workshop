# stl · 手写 STL 风格容器库

学习工程 [Learning_STL](../README.md) 的产线：一个从零实现的 STL 风格容器库。
目标是吃透内存模型、值语义与设计取舍——每一行实现都由学员亲手完成。

本目录是一个**完整独立的 CMake 工程**：整体搬走即可单独构建。

## 当前状态

- 版本 **0.1.0**，`INTERFACE`（header-only）库
- 已有接口：`<stl/version.hpp>`
- 下一步：M1 起实现 `String`，库升级为 `STATIC`

## 构建与测试

在本目录（`stl/`）下执行，双端命令等价：

| 端 | 配置预设 | 构建预设 | 测试预设 |
|---|---|---|---|
| Windows（MSVC） | `win-msvc` | `win-msvc-debug` | `win-msvc-debug` |
| WSL（g++ / Ninja） | `linux-ninja` | `linux-ninja` | `linux-ninja` |

```bash
cmake --preset win-msvc                    # WSL: cmake --preset linux-ninja
cmake --build --preset win-msvc-debug      # WSL: cmake --build --preset linux-ninja
ctest --preset win-msvc-debug              # WSL: ctest --preset linux-ninja
```

## 设计约定

- C++17，禁用编译器扩展（`CMAKE_CXX_EXTENSIONS OFF`）
- 命名对齐 `std`：类型 `CamelCase`，函数/变量 `snake_case`
- 类不变量写进设计文档；`String` 的起点是：`size_ < capacity_`，`c_str()` 以 `'\0'` 结尾

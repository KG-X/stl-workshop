# Learning_STL · 手写 STL 容器学习工程

从 0 到 1 手写 STL 风格容器（String → Vector → …），完整掌握现代 C++ 工程化：
CMake 双端构建、调试、测试与 AI 协作规范。

- **课程资料**：[docs/teaching-plan.md](docs/teaching-plan.md)（教学计划 / 进度 / 决策记录，活文档）
- **AI 协作规范**：[AGENTS.md](AGENTS.md)（人与 AI 共同遵守的红线与约定）
- **库工程本体**：[stl/](stl/)（见 [stl/README.md](stl/README.md)）

## 环境要求

| 端 | 工具链 |
|---|---|
| Windows | VS2019（MSVC v142）、CMake ≥ 3.21、Git |
| WSL2 | Ubuntu 22.04、g++、gdb、Ninja、CMake ≥ 3.21 |

## 快速开始

> 所有构建命令在 `stl/` 目录下执行。

| 端 | 配置 | 构建 | 测试 |
|---|---|---|---|
| Windows | `cmake --preset win-msvc` | `cmake --build --preset win-msvc-debug` | `ctest --preset win-msvc-debug` |
| WSL | `cmake --preset linux-ninja` | `cmake --build --preset linux-ninja` | `ctest --preset linux-ninja` |

## 目录导航

```
.
├── AGENTS.md          # AI 协作规范：红线 / 目录地图 / 验证入口 / 代码规范
├── docs/              # 课程资产：教学计划、学习笔记
└── stl/               # 库工程本体（可整体搬走的独立 CMake 工程）
```

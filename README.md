# Learning_STL · 手写 STL 容器学习工程

[![CI](https://github.com/KG-X/stl-workshop/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/KG-X/stl-workshop/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

从 0 到 1 手写 STL 风格容器（String → Vector → …），完整掌握现代 C++ 工程化：
CMake 双端构建、调试、测试与 AI 协作规范。

## 仓库与 CI

- 远程：<https://github.com/KG-X/stl-workshop>
- 默认分支 `main`：PR + 四套 CI（Linux/Windows × Debug/ASan）作为门禁
- 发布：tag `vX.Y.Z` 触发 GitHub Release 源码包；见 [Releases](https://github.com/KG-X/stl-workshop/releases)
- 克隆：`git clone https://github.com/KG-X/stl-workshop.git`

## 文档导航

- **课程计划 / 进度 / 决策（附录 A）**：[docs/teaching-plan.md](docs/teaching-plan.md)
- **String 设计 / 契约 / D13–D22**：[docs/string-design.md](docs/string-design.md)
- **通用工程笔记**：[docs/engineering-notes.md](docs/engineering-notes.md)
- **AI 协作规范**：[AGENTS.md](AGENTS.md)
- **库工程本体**：[stl/](stl/)（见 [stl/README.md](stl/README.md)）

## 环境要求

| 端 | 工具链 |
|---|---|
| Windows | VS2019（MSVC v142）、CMake ≥ 3.21、Git |
| Linux（WSL2） | Ubuntu 22.04、g++、gdb、Ninja、CMake ≥ 3.21 |

完整版本与双端验证记录见 [teaching-plan.md](docs/teaching-plan.md) §2。

## 快速开始

> 所有构建命令在 `stl/` 目录下执行。

| 端 | 配置 | 构建 | 测试 |
|---|---|---|---|
| Windows | `cmake --preset win-msvc` | `cmake --build --preset win-msvc-debug` | `ctest --preset win-msvc-debug` |
| Linux（WSL2） | `cmake --preset linux-gcc` | `cmake --build --preset linux-gcc` | `ctest --preset linux-gcc` |

完整验证矩阵（含 ASan）与 Windows ASan 注意事项见 [AGENTS.md](AGENTS.md) §3。

## 目录导航

```text
.
├── .github/workflows/ # CI（ci.yml）与 tag 发布（release.yml）
├── AGENTS.md          # AI 协作红线、构建/验收入口、代码与测试纪律
├── README.md          # 仓库门面与导航
├── LICENSE            # MIT
├── THIRD_PARTY_NOTICES.md  # Catch2 等第三方声明
├── docs/
│   ├── teaching-plan.md      # 课程目标、进度、决策记录（附录 A）
│   ├── string-design.md      # String 契约、设计与 D13–D22
│   └── engineering-notes.md  # 通用工程原则与实践
└── stl/               # 库工程本体（可整体搬走的独立 CMake 工程）
```

## 许可证

本项目代码采用 MIT，见 [LICENSE](LICENSE)；Catch2 等第三方组件见
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。

# 第三方组件声明

本仓库包含下列第三方源码。复制、分发本仓库或其衍生作品时，请保留相应的
版权声明与许可证文本。

## Catch2 v3.16.1

| 项 | 内容 |
|---|---|
| 组件 | Catch2（C++ 测试框架） |
| 版本 | v3.16.1 |
| vendored 位置 | `stl/third_party/catch2/` |
| 用途 | 仅供 `stl/tests/` 使用；不进入 `stl` 静态库产物 |
| 上游 | <https://github.com/catchorg/Catch2> |
| 来源归档 | <https://github.com/catchorg/Catch2/archive/refs/tags/v3.16.1.zip> |
| 归档 SHA256 | `7509086E230246C393E82A4065B0C2B3B934C3F9E0572B7AB4927A74CF50EFC0` |
| vendored 日期 | 2026-12-10 |
| 许可证 | Boost Software License 1.0（BSL-1.0） |
| 许可证文本 | `stl/third_party/catch2/LICENSE.txt` |
| 源码修改 | 无；保留的 Catch2 文件与上游一致 |
| 裁剪说明 | 未复制上游 `tests/`、`docs/`、`examples/`、`benchmarks/`、`fuzzing/` 等与本项目构建无关的目录；保留清单与来源见 `stl/third_party/catch2/VENDORED.md` |

### 分发注意事项

- **源码分发**：本仓库根目录的 `LICENSE`（MIT）适用于本项目代码；Catch2 仍受
  BSL-1.0 约束，源码包中必须保留 `stl/third_party/catch2/LICENSE.txt`。
- **二进制分发**：MIT 要求随副本保留版权与许可声明；BSL-1.0 对“纯机器可执行
  目标码”有豁免，但若发布包中同时包含头文件、文档或其他源码，仍需附许可证。
  建议无论哪种形式都随包附带本文件与两份许可证文本。
- Catch2 是独立组件，其许可证不会因本项目采用 MIT 而改变。

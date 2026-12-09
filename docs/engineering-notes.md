# STL 容器工程笔记（M1–M8）

> **版本** v1.7 · 2026-12-09
> **组织原则**：先规范（怎么做事）、再原则（为什么）、后实例（String 怎么做）、最后附录。
> **Part A** 工程规范与协作；**Part B** 通用工程原则；**Part C** String 设计档案；
> **Part D** 清单、事故索引与迁移对照。
> **阅读路径**：配环境/提交看 A；写新代码前看 B + D1；改 String 看 C；踩坑查 D2。

---

## 0. 原则 → String 实例 → 迁移 速查矩阵

| 通用原则            | 在 String 中的落点                           | 迁移到 Vector / 日常开发                               |
| ------------------- | -------------------------------------------- | ------------------------------------------------------ |
| 所有权唯一、RAII    | `heap_buf_` 独占堆缓冲；local 不释放；析构按模式释放 | Vector 缓冲 + 元素生命周期（placement new / 显式析构） |
| Rule of Five / Zero | 析构 + 拷贝 + 移动全部手写                   | 元素类型同样适用；能用 RAII 成员就 Rule of Zero        |
| 抽象、复用与重构    | `assign_from` 统一构造/赋值；move 构造/赋值保留少量重复 | 先识别共同契约再抽 helper；不同异常保证不强行合并（B13） |
| 值语义与值类别      | 左值拷贝、右值移动；`std::move` 只是 cast    | 参数按值 + `std::move`、返回值省略                     |
| 按值返回与值类别    | `operator+` 先 `lhs += rhs` 再 `return lhs;`；不要 `return (lhs += rhs);` | 工厂函数/运算符返回局部对象；返回 `T&` 表达式会多一次拷贝 |
| 异常安全强保证      | 先分配后释放；失败不改对象                   | Vector 扩容失败回滚、元素构造失败清理                  |
| 接口契约            | capacity 以字符计、默认 N、被移后为空、自移动 no-op | capacity 以元素计、被移后 valid、`noexcept` 传播       |
| 构造契约            | 长度构造按 n 字节、允许内嵌 `'\0'`；填充构造 count-first；`n==0` 仍要求源非空 | 容器 count/value 与迭代器区间构造；契约先于实现 |
| 整数与边界          | `kMaxCapacity`、先判断后计算、`length_error` | `max_size`、`difference_type`、size 算术               |
| const 正确性        | const 重载返回 `const char&`，非 const 返回 `char&`；const 对象不可写 | 容器 const 访问器/迭代器；不从 const 接口泄露可变引用 |
| 指针比较与来源      | 别名检测用 `std::less<const char*>`，不用内置 `<`；优先用释放顺序消除检测 | 迭代器/缓冲区归属判断；跨对象指针关系运算不可移植 |
| 迭代器与半开区间    | `iterator = char*`；`end == data + size`；修改 size/capacity 即失效 | Vector 的 begin/end、reserve/insert 失效、范围算法 |
| 修改与别名          | erase 搬尾部含 `'\0'`；insert 源区间与改写区间相交时先存临时；String/C 串委托长度感知原语 | Vector insert/erase 的移动构造、自引用插入与失效 |
| 复杂度与均摊        | 2× 几何增长，总拷贝 < 2N                     | Vector 增长因子、摊还 O(1)                             |
| 测试策略            | 契约断言 vs 白盒断言；失败路径               | 元素生命周期、迭代器失效、ASan                         |
| 工程规范            | presets、四套构建、提交类型、ADR             | 同左，直接复用                                         |

---

# Part A · 工程规范与协作

## A1. 目录与构建入口

- 仓库根 = 课程容器（git 治理 + docs）；`stl/` = 完整独立 CMake 工程；
- `include/stl/` 公开头、`src/` 实现、`tests/` 测试、`examples/` 消费者、`docs/` 文档；
- 所有命令在 `stl/` 下执行：

```bash
cmake --preset win-msvc
cmake --build --preset win-msvc-debug
ctest --preset win-msvc-debug

cmake --preset linux-ninja
cmake --build --preset linux-ninja
ctest --preset linux-ninja
```

### A1.1 `CMakePresets.json`：一条指令构建的基础

`stl/CMakePresets.json`（version 3，要求 CMake ≥ 3.21）把“怎么配置、怎么构建、怎么测试”从命令行参数搬进版本化 JSON。**命令里只出现 preset 名，不再出现生成器、架构、构建目录、Debug/Release 或编译开关**——这就是“一句指令构建”的来源。

职责分工：

| 文件                | 负责                                                                              |
| ------------------- | --------------------------------------------------------------------------------- |
| `CMakeLists.txt`    | 目标（库/测试/示例）、依赖、编译选项（`/W4`、ASan 的 `-fsanitize` 等）            |
| `CMakePresets.json` | 生成器、架构、构建目录、`CMAKE_BUILD_TYPE`、缓存开关（如 `STL_ENABLE_ASAN`）      |
| 命令行              | 只选 preset：`cmake --preset …` → `cmake --build --preset …` → `ctest --preset …` |

配置 preset 一览：

| 配置 preset     | 生成器                                | 关键设置                                      | 构建目录              |
| --------------- | ------------------------------------- | --------------------------------------------- | --------------------- |
| `win-msvc`      | Visual Studio 16 2019 / x64（多配置） | 仅 Windows 可用（`condition.hostSystemName`） | `build/win-msvc`      |
| `win-msvc-asan` | 继承 `win-msvc`                       | `STL_ENABLE_ASAN=ON`                          | `build/win-msvc-asan` |
| `linux-base`    | Ninja（隐藏基座）                     | 仅 Linux 可用；供 `inherits` 复用             | —                     |
| `linux-ninja`   | 继承 `linux-base`                     | `CMAKE_BUILD_TYPE=Debug`                      | `build/linux-ninja`   |
| `linux-asan`    | 继承 `linux-base`                     | Debug + `STL_ENABLE_ASAN=ON`                  | `build/linux-asan`    |

几个关键机制：

- **`inherits` + 隐藏基座**：`linux-base` 用 `hidden: true` 只做公共配置（Ninja、Linux 条件、构建目录模板），`linux-ninja` / `linux-asan` 只写差异；改一处公共项，所有派生 preset 一起生效；
- **`condition.hostSystemName`**：Windows preset 在 Linux 上、Linux preset 在 Windows 上会被自动排除，`cmake --list-presets` 只列出当前平台可用的；
- **`binaryDir: ${sourceDir}/build/${presetName}`**：每个 preset 独立构建目录，Debug / ASan / Release 互不污染；
- **多配置 vs 单配置**：VS 生成器是多配置，`cmake --build --preset win-msvc-debug` 用 build preset 的 `configuration: Debug` 选配置；Ninja 是单配置，Debug/Release 由 configure preset 里的 `CMAKE_BUILD_TYPE` 决定；
- **build/test preset 引用 configure preset**：`configurePreset` 把“用哪个构建目录、哪个生成器”绑定好，所以 `ctest --preset win-msvc-debug` 不需要再写 `--test-dir` 和 `-C Debug`；
- **本地覆盖**：个人路径/临时选项放 `CMakeUserPresets.json`（已 gitignore），不污染团队共用的 `CMakePresets.json`。

工程习惯：

- **新增一种构建配置 = 往 `CMakePresets.json` 加一个 preset**，而不是在 README/脚本里维护第二套命令；
- 文档、CI、IDE（VSCode CMake Tools）都消费同一份 preset；
- 用 `cmake --list-presets` 发现当前平台可用配置，不靠记忆。

## A2. 工具链与 ASan

- MSVC：`/W4 /permissive- /utf-8`；GCC：`-Wall -Wextra -Wpedantic`；当前双端 0 warning；
- ASan：MSVC `/fsanitize=address` + `/INCREMENTAL:NO`；GCC `-fsanitize=address -fno-omit-frame-pointer`（编译 + 链接）；
- Windows ASan 运行时 DLL 不在默认 PATH：在 VS 开发者命令提示符中运行，或把运行时目录加入 PATH，否则 `0xc0000135`；
- 能力矩阵：

| 检查                    | MSVC ASan（Windows） | GCC/Clang ASan（Linux） |
| ----------------------- | -------------------- | ----------------------- |
| 堆越界、UAF、重复释放   | ✅                    | ✅                       |
| `new[]/delete[]` 不匹配 | ✅                    | ✅                       |
| 内存泄漏（LSan）        | ❌ 不支持             | ✅ 默认开启              |

- **Linux ASan 是泄漏门禁**；Windows 查泄漏用普通 Debug + `_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF)` 或 Application Verifier（不要与 ASan 混用）。

## A3. VSCode 工作区配置

`.vscode/` 只提交团队共享的三份配置；机器相关/自动生成的文件（`c_cpp_properties.json`、`BROWSE.VC.DB*`、`build/`）全部 gitignore（见 `.gitignore`）。

| 文件 | 作用 | 关键点 |
|---|---|---|
| `settings.json` | 工作区编辑器与 CMake 设置 | CMake 工程指到 `stl/`；IntelliSense 由 CMake Tools 提供；LF、保存格式化、末尾换行、去尾空格 |
| `launch.json` | 调试启动配置（DAP） | Windows `cppvsdbg` + MSVC 产物；WSL `cppdbg` + gdb；`program` 指向对应 preset 的产物 |
| `extensions.json` | 推荐扩展 | cpptools、cmake-tools、remote-wsl、editorconfig |

### settings.json

- `cmake.sourceDirectory: "${workspaceFolder}/stl"`：仓库根是课程容器，CMakeLists 在 `stl/`；不指路的话 CMake Tools 会在根目录找不到工程；
- `C_Cpp.default.configurationProvider: "ms-vscode.cmake-tools"`：IntelliSense 用 CMake Tools 的配置（编译命令、include 路径），而不是手写 `c_cpp_properties.json`；
- `files.eol: "\n"`：与 `.gitattributes` / `.editorconfig` 一起把换行钉死在 LF；
- `editor.formatOnSave` + `files.insertFinalNewline` + `files.trimTrailingWhitespace`：保存时交给 clang-format（C/C++ 扩展）格式化，并保持文件卫生；
- 不提交 `c_cpp_properties.json`：它由 CMake Tools 生成，属于本机缓存。

### launch.json

两个启动配置：

| 配置 | `type` | `program` | 说明 |
|---|---|---|---|
| `Windows: debug_demo (MSVC)` | `cppvsdbg` | `${workspaceFolder}/stl/build/win-msvc/Debug/debug_demo.exe` | VS 生成器是多配置，产物在 `Debug/` 子目录 |
| `WSL: debug_demo (gdb)` | `cppdbg` | `${workspaceFolder}/stl/build/linux-ninja/debug_demo` | Ninja 是单配置，产物直接在构建目录根 |

- `cwd` 都设为 `${workspaceFolder}/stl`，程序里的相对路径按工程根解析；
- WSL 配置用 `MIMode: "gdb"`、`miDebuggerPath: "/usr/bin/gdb"`，并开启 `-enable-pretty-printing`；
- Windows 配置用 `console: "integratedTerminal"`，输入/输出留在 VSCode 终端；
- **调试器不负责构建**：先 `cmake --build --preset …` 再启动；要让 launch 自动构建可加 `preLaunchTask`，但当前保持显式构建，便于确认用的是哪个 preset、哪个构建目录；
- 新增调试目标：复制一个配置，改 `name` 和 `program`，不要写死绝对路径。

### extensions.json

- `ms-vscode.cpptools`：C/C++ 语言支持，也是 `cppvsdbg` 调试器的提供者；
- `ms-vscode.cmake-tools`：CMake 集成，选择 preset、构建、跑测试，并给 IntelliSense 提供配置；
- `ms-vscode-remote.remote-wsl`：WSL 远程开发，配合 `cppdbg` + gdb；
- `editorconfig.editorconfig`：让根目录 `.editorconfig` 生效。

### 为什么只提交这三份

判断标准：**换一台机器打开工作区就应该一致的内容，提交；需要本机生成/手改的内容，忽略。**

- `settings.json` / `launch.json` / `extensions.json` 是团队共享的编辑器行为，与环境无关；
- `c_cpp_properties.json`、`BROWSE.VC.DB*` 是本机缓存，`build/` 是构建产物，`CMakeUserPresets.json` 是个人覆盖——全部在 `.gitignore`；
- 这样新成员克隆后只需装推荐扩展、选 preset，就能复现构建与调试。

## A4. 编码与格式化

- UTF-8 + LF（`.gitattributes` / `.editorconfig`）；
- 库/测试字符串字面量用 ASCII，中文只进注释；应用文案用 `u8` + 平台边界转换（D12）；
- `.clang-format`：Google 基线 + 4 空格 + 100 列 + 指针贴类型 + Stroustrup 大括号；
- 注释只写代码表达不了的约束（不变量、取舍原因），不复述代码；
- 文件/目录名 ASCII（D8）。

## A5. 测试纪律

- 每个里程碑先有测试；`ctest` 是唯一验收入口；
- 不用 `<cassert>`（`NDEBUG` 会静默移除）；用 `tests/mini_test.hpp`；
- 每个 commit 四套 preset 全绿：Windows Debug/ASan、Linux Ninja/ASan；
- 涉及内存的改动额外要求 ASan 无报告；失败路径（`length_error`）必须测试；
- 测试文件命名 `tests/test_*.cpp`。

## A6. 提交与分支

- 轻量 conventional commits：`feat:` / `fix:` / `test:` / `docs:` / `chore:` / `style:`；
- 纯格式化单独 `style:` 提交；
- 每个 commit 必须可构建、四套测试全绿；
- 高风险实验开短命分支（`experiment/*`），完成即合并删除。

## A7. ADR 与活文档

- 每个非显然取舍写进 [teaching-plan.md](teaching-plan.md) §3（结论 + 一句话理由，D1–D22）；
- 语义变更（如 capacity 口径）要在依赖功能之前完成，并在同一个 commit 更新代码、测试、文档；
- 允许实现比标准更强的契约（被移后为空、`shrink_to_fit` 绑定），前提是注释写清、测试钉死；
- 笔记、README 不复制 ADR 表格；用“链接 + 映射”表达引用，避免两处维护造成漂移；
- 不要拿 std 的实现现状当契约。

## A8. AI 协作红线

- 容器实现体必须由学员手写；AI 不得代写任务范围内的实现；
- AI 可以：讲解概念、出思考题、给接口骨架（声明 + 注释）、review（🔴/🟡/🔵）、生成模板性配置（需批准）；
- AI 发现明显重复实现或可复用逻辑时，应指出并建议抽象；是否重构、何时重构由学员决定，AI 不主动代写重构实现；
- 学员可对具体任务授权“你来改”，授权仅对当次任务有效。

---

# Part B · 通用工程原则

## B1. 所有权与生命周期

**原则**：每个资源只有一个主人；主人负责释放；构造失败不能泄漏；析构只释放、不抛。

**为什么**：异常会跳过“手动清理”路径；裸指针没有析构语义，默认拷贝/移动只是复制地址。

**String 落点**：`heap_buf_` 是堆缓冲的唯一拥有者，`local_buf_` 属于对象自身；析构按 `capacity_` 模式决定是否 `delete[]`；构造函数先完成所有可能抛的操作，再让对象进入有效状态；`reallocate` 先分配后释放（C5）。

**迁移**：Vector 的缓冲由容器独占；**元素**的生命周期与缓冲分离——扩容时用 placement new 构造、显式调用析构，不能对非 trivial 元素用 `memcpy`。

## B2. Rule of Five / Rule of Zero

**原则**：类需要自定义析构（或拷贝/移动）时，通常五个特殊成员都要考虑；反之，成员全是 RAII 类型时一个都不写（Rule of Zero）。

**为什么**：声明析构或拷贝操作会抑制隐式移动；默认移动对裸指针是逐位复制——两个对象指向同一块内存，析构时 double-free。

**String 落点**：M2 显式 `= delete` 移动，M3 手写移动；`String(String&&) = default` 是灾难（C4）。

**迁移**：Vector 同样要五件套；元素类型是否 `noexcept` 移动，会影响 Vector 扩容策略。

## B3. 值语义、值类别与 `std::move`

**原则**：左值走拷贝，右值走移动；`std::move(x)` 只是把 `x` 转成 `T&&` 的 cast，本身不搬运任何字节；真正的搬运发生在被选中的移动构造/赋值体内。

**为什么**：重载决议由静态类型和值类别决定；`const T&&` 不能绑定 `T&&`，会退回拷贝；赋值运算符的返回值是左值，链式赋值不会传播“右值性”。

**String 落点**：`String b = std::move(a)` 调用移动构造；`s2 = s1 = std::move(s0)` 只有内层移动（C4/C7）。

**迁移**：函数参数按值接收 + `std::move` 转入成员；返回局部对象依赖复制省略/移动；不要对 `const` 对象用 `std::move` 期待移动。

## B4. 异常安全

**原则**：区分不抛（nothrow）、强保证（失败时对象不变）、基本保证（仍有效但内容可变）。强保证的通用模板是：**先获取新资源 → 用不抛的操作填充 → 释放旧资源 → 更新状态**。

**为什么**：一旦先释放旧资源，后续分配失败就无法回滚；`noexcept` 函数内抛异常等于 `std::terminate`。

**String 落点**：拷贝赋值、`reserve`、`push_back`、`shrink_to_fit` 都是强保证；移动构造 `noexcept`（内部 1 字节分配失败 = terminate，C4）；失败路径测试见 C10。

**迁移**：Vector 扩容时若元素移动可能抛，标准库改为拷贝以保住强保证；元素构造中途失败要销毁已构造元素并释放新缓冲。

## B5. 接口契约：单位、状态、`noexcept`

**原则**：公开 API 必须明确三件事——**单位**（长度/容量是否含结尾符）、**状态契约**（被移后、空对象、失败后）、**异常规格**（是否 `noexcept`）。

**为什么**：单位混用是 off-by-one 的温床；被移后状态若只写“有效”无法测试；`noexcept` 会影响标准库选择移动还是拷贝。

**String 落点**：`capacity()` 是可容纳字符数（不含 `'\0'`），缓冲字节数 = `capacity()+1`；被移后为空串、capacity 不保证、自移动 no-op；`reserve/push_back/shrink_to_fit` 都不是 `noexcept`（C2–C5）。

**迁移**：Vector 的 `capacity()` 是元素个数；被移后容器 valid but unspecified；元素移动构造的 `noexcept` 决定扩容搬迁方式。

## B6. 整数与边界：先判断、后计算

**原则**：所有尺寸算术在乘法/加法**之前**判断溢出；无符号回绕是“定义良好”的静默错误；容量类接口超限时抛 `std::length_error`。

**为什么**：回绕后再比较，比较的是错误的小数字；浮点参与尺寸计算会丢精度，越界转换是 UB。

**String 落点**：`kMaxCapacity = SIZE_MAX - 1`；2× 用减法判断 `cap <= kMaxCapacity - cap`；1.5× 判断 `cap <= kMaxCapacity - cap/2`；2.5× 分两步（C6）。

**迁移**：Vector 用 `max_size()`/`difference_type`；任何 `size + n` 都要先确认上限。

## B7. 复杂度与均摊：几何增长

**原则**：按几何因子扩容，才能让 `push_back` 摊还 O(1)；每次 +1 会退化成 O(n) 单次、O(n²) 总拷贝。

**为什么**：2× 增长的总拷贝量 `1+2+4+…+n < 2n`；1.5× 约 3n；每次 +1 约 n²/2。

**String 落点**：本项目 2×，公式 `max(2×capacity, size+1)`（C5/C6）；测试用 N vs 4N 的扩容次数差验证，不锁精确次数（C10）。

**迁移**：Vector 的增长因子（2×/1.5×）有同样的时间/空间/碎片取舍；生产库常用 1.5×。

## B8. 测试策略：契约 vs 白盒，正常 vs 失败

**原则**：测试分两类——**契约测试**验证用户可依赖的行为；**白盒测试**验证当前实现策略，必须标注、允许未来重构时改写。失败路径（溢出、分配失败、空对象）和正常路径同等重要。

**为什么**：把实现细节当契约，重构时会被自己的测试挡住；只测正常路径，异常安全就是一句空话。

**String 落点**：指针易主、capacity 变化次数是白盒；`size()/empty()/内容/被移后为空`是契约；`reserve(SIZE_MAX)` 抛 `length_error` 且对象不变（C10）。

**迁移**：Vector 的迭代器失效、元素搬移次数是白盒；元素内容、size、异常安全是契约。

## B9. 性能取舍：时间、空间、实现复杂度

**原则**：先正确和可测，再谈性能；性能取舍要写出**代价**（时间/空间/异常行为），不要只写“更快”。

**为什么**：移动语义、增长因子、SSO 都有反直觉的代价（如移动构造里的一次小分配）；不记录就会在下次重构时被“优化”回去。

**String 落点**：swap 式移动赋值零分配但会保留目标旧缓冲；std::string 的 moved-from 形状依赖 SSO；2× 比 1.5× 少拷贝但多浪费（C4/C6/C8）。

**迁移**：Vector 的 `reserve`/增长因子、元素移动 vs 拷贝，都要用同一套取舍框架评估。

## B10. const 正确性：成员函数的 const 是接口契约

**原则**：成员函数末尾的 `const` 修饰 `this`，承诺“可在 const 对象上调用，且不提供修改对象的路径”。它与函数体是否写了成员赋值无关；返回可变引用的函数即使一行都不改成员，也不是逻辑 const 的。

**为什么**：`const` 是调用者可以依赖的接口属性，不是实现细节。若 const 访问器返回 `char&`，`const String` 就能被写穿，const 正确性形同虚设。

**String 落点**：

- `char& operator[](...)` / `char& at(...)` 是非 const 重载；`const char&` 版本才是 const 重载。
- 浅 const 陷阱：const 成员函数里 `char* heap_buf_` 变成 `char* const`——指针不能改，指向的 `char` 仍可写；`data()[pos]` 仍得到 `char&`。语言不拦，类必须用返回类型堵住。
- 返回类型不参与重载签名，不能只靠 `char&` / `const char&` 区分两个 const 成员函数；“非 const 对象可写、const 对象只读”必须靠 `this` 的 const 性重载。
- 去重方向：让非 const 版本复用 const 版本（`static_cast<const T&>(*this)` 调用，再对返回的 `const char&` 做 `const_cast<char&>`）；不要反过来去掉 `this` 的 const。函数很短时直接写两份更清楚。
- 典型反例：`const stl::String cs("abc"); cs[0] = 'X';` 必须编译失败。

**迁移**：Vector 的 `operator[]` / `at` / `front` / `back` / `begin` 都要成对提供 const 与非 const 版本；审查所有从 const 接口返回内部引用的地方。`mutable` 是逻辑 const 的例外，不是绕过 const 的常规手段。

## B11. 指针关系比较与来源：内置 `<` 不是地址全序

**原则**：内置 `<`、`<=`、`>`、`>=` 只有在两个指针指向同一数组（含 one-past-end）时才由下标顺序定义；指向不同对象时结果未指定。`==` / `!=` 可以比较任意指针，但关系运算不能当“地址大小”用。

**为什么**：别名检测经常要问“这个指针是否落在我的缓冲区内”。调用者可能传字面量、栈数组或另一块堆内存；直接用 `<` 与 `data()` 比较，标准不保证结果，优化器也可能利用这一点。更危险的是先比较、再决定是否做指针减法：跨对象减法本身是 UB。

**String 落点**：

- `append(const char*)` 若采用 offset 检测，必须用 `std::less<const char*>`（需 `<functional>`）判断 `s` 是否落在 `[data(), data() + size_ + 1)`；确认后再 `s - data()` 取偏移。
- 不要用 `std::less<>`：透明版本仍走内置 `<`，没有全序保证。
- 更稳的方案是调整操作顺序，根本不做检测：追加时先分配新缓冲，在新缓冲中写完前缀和追加段，最后才释放旧缓冲（融合式分配）。这样 `s` 是否指向旧缓冲都安全。
- 若确需地址比较，`reinterpret_cast<std::uintptr_t>` 是实现定义的常见做法，但 `std::less<T*>` 更标准、更可读。

**迁移**：Vector 的迭代器/指针归属判断、`insert`/`erase` 的自引用参数、allocator/内存池的地址排序，都不要假设“指针数值小就是先分配”。优先用区间/所有权信息或调整操作顺序来消除比较。

## B12. 按值返回：返回局部对象本身，别返回引用表达式

**原则**：函数按值返回时，返回表达式的值类别决定复制还是移动。返回一个局部对象/参数本身（`return x;`）可走复制省略或隐式移动；返回一个返回 `T&` 的表达式（如 `return x += y;`）是左值，会触发拷贝构造。

**为什么**：`operator+=` 的返回类型是 `T&`，表达式 `lhs += rhs` 是左值；按值返回时编译器不能把它当成右值，只能复制。写成 `lhs += rhs; return lhs;` 时，`lhs` 是函数参数，返回时按右值处理（隐式移动），通常只移动指针/容量，不做深拷贝。

**String 落点**：

- `String operator+(String lhs, const String& rhs)` 使用 `lhs += rhs; return lhs;`；
- 不要写 `return (lhs += rhs);`：多一次深拷贝；
- 不要对局部对象/参数画蛇添足 `return std::move(lhs);`：可能抑制 NRVO/复制省略；直接 `return lhs;` 即可；
- 返回 `T&` / `const T&` 的函数按值接收时必然复制；返回 `T` 的函数返回引用表达式也会复制。

**迁移**：工厂函数、运算符、辅助函数按值返回局部对象时，先完成修改再 `return local;`；审查 `return (a += b);`、`return *ptr;`、`return member;` 这类“按值返回引用表达式”的写法。

## B13. 抽象、复用与重构：先识别共同契约，再决定是否提取

**原则**：新增或修改代码时，先找“相同功能”的重复：相同的前置条件、数据流和异常保证。重复出现两次以上、且未来可能一起变化时，提取私有 helper（如 `assign_from`）或统一入口；只是为了少写几行、但抽象会引入额外状态或前置条件时，保留重复反而更清楚。

**为什么**：抽象的价值是让同一不变量只有一个实现点，修改时不会漏改；代价是调用链、前置条件和可读性。过早抽象会把暂时相似、未来分叉的逻辑绑死；过度重复会让修 bug 时改一处漏一处。

**String 落点**：

- C 串构造、带长度构造、拷贝构造、拷贝赋值、C 串赋值共享“按长度建立内容”的逻辑，统一走 `assign_from(src, n)`；构造/赋值失败时对象不变，自引用 C 串用 `memmove`。填充构造的源不是字符区间，复用 `reserve` + 填充，不为它硬套 `assign_from`。
- `insert(pos, const String&)` / `insert(pos, const char*)` 委托 `insert(pos, ptr, count)`；`insert(const_iterator, char)` 用 1 字节局部源委托同一原语；`erase` 的迭代器重载共享索引实现。统一的是“按区间修改、保持结尾符”的契约。
- 移动构造与移动赋值共享“转移缓冲 + 重置源”的 7 行；当前保留少量重复，换取四象限分派直观、无临时对象。若未来重复扩大，再考虑 `take_from` 或 move-and-swap。
- `reallocate` 与 `append_impl` 不强行合并：append 有自引用和融合式分配，语义与 reallocate 不同；合并会引入额外条件分支，反而更难审查。
- 判断标准：重复的是“契约”还是“巧合”？契约相同 → 抽；只是代码形状相似 → 先保留。

**迁移**：Vector 的 `reallocate`/`insert`/`erase` 会有大量搬移逻辑；先识别共同的不变量（元素生命周期、异常安全），再抽 helper；不要为了消除重复，把不同异常保证的路径合并成一个函数。

**协作提示**：review/骨架阶段发现明显重复时，指出它并说明“复用收益 vs 抽象成本”；是否重构由学员决定，AI 不主动改写实现。

---

# Part C · String 设计档案

> 这一部分是“本项目的具体决策与实现模式”。原则见 Part B，流程见 Part A。

## C1. 数据模型与不变量

```text
union {
    char* heap_buf_;                      // 堆模式
    char local_buf_[kLocalCapacity + 1];  // SSO 模式；kLocalCapacity = 15
};
size_      → 字符数（不含 '\0'）
capacity_  → 可容纳字符数（不含 '\0'）；缓冲字节数 = capacity_ + 1
```

```cpp
// 类不变量（任何时刻都成立，函数边界必须恢复）：
// 1. capacity_ == kLocalCapacity 时 local_buf_ 活跃；capacity_ > kLocalCapacity 时 heap_buf_ 活跃；
//    堆串的 capacity_ 永远 > kLocalCapacity
// 2. 活跃缓冲至少有 capacity_ + 1 字节；data()[size_] == '\0'
// 3. size_ <= capacity_          // size == capacity 是合法的“满”状态
// 4. 不读取非活跃 union 成员；实现依赖 trivial union + capacity 判别的编译器行为
```

- `kLocalCapacity = 15`，内嵌缓冲 16 字节；x64 下 union 16 字节，`sizeof(String) == 32`；
- 默认构造是 SSO 空串：`capacity_ == kLocalCapacity`，`local_buf_[0] == '\0'`；
- `data()/c_str()` 按模式返回 `local_buf_` 或 `heap_buf_`；空串也返回非空指针；
- 私有 helper 返回时也要恢复不变量：`reallocate`/`assign_from` 写 `'\0'` 就是为了这一点；
- 移动/交换/任何改变 size/capacity 的操作都会使迭代器、指针、引用失效；SSO 的 `data()` 指向对象内部，尤其不能跨 move/swap 保存。

## C2. 容量口径（D15 / D17）

- `capacity()` 返回**可容纳字符数，不含 `'\0'`**，与 `std::string` 同口径；
- 缓冲字节数 = `capacity() + 1`；
- 默认构造 `capacity() == kLocalCapacity`（SSO）；std 的 15/22 是实现值，不是契约；
- 构造容量：长度为 n 的构造（C 串/拷贝/带长度/填充）容量 = `max(n,N)`；`n<=N` 用 local，`n>N` 堆容量精确为 n；
- `size() <= capacity()`；`size() == capacity()` 是合法的“满”状态；
- `capacity_ == kLocalCapacity` 表示 local 模式；`> kLocalCapacity` 表示 heap 模式；不存在 `< kLocalCapacity` 的容量；
- 统一口径后，`reserve(n)` 的 `n`、`capacity()`、`size()` 全用字符单位，不需要每处记得 ±1。

## C3. 构造、析构与拷贝（D13 / D18 / D19）

- 默认构造：SSO 空串，`capacity_ = kLocalCapacity`，不分配；`local_buf_[0] = '\0'`；
- 从 C 字符串构造：`n = strlen(s)`；`n <= kLocalCapacity` 走 local（容量 N），否则堆容量 = n；`s != nullptr`；
- 带长度构造：`String(const char* s, std::size_t n)`；前置 `s != nullptr`，且 `[s, s+n)` 有效（`n == 0` 时 `s` 仍须非空）；按恰好 n 字节拷贝，允许内嵌 `'\0'`，不要求源以 `'\0'` 结尾；`n == 0` 构造空串；容量 `max(n, N)`；`n > kMaxCapacity` 抛 `length_error`。实现用 `if (n > 0) assign_from(s, n);`，`n == 0` 直接得到默认空串；该分支不是 `nullptr` 合法化的依据——`n == 0` 时 `s` 仍须非空；
- 填充构造：`String(std::size_t n, char ch)`；参数顺序对齐 `std::basic_string(size_type, charT)`；`n == 0` 为空串；`reserve(n)` 后填充、补 `'\0'`，最后写 `size_ = n`；容量 `max(n, N)`；`reserve` 是唯一可能抛的调用，之后不抛；
- 构造路径：C 串构造与拷贝构造保留现有实现，不委托长度构造；新增构造复用 `assign_from`（填充构造复用 `reserve` + 填充），不引入 `construct_from`；
- 构造失败：委托到 `String()` 后外层构造体抛异常时，完整对象析构会被调用；长度构造的失败点是 `assign_from` 的 `new`，填充构造的失败点是 `reserve`；两者都在修改对象前抛出，析构看到 local 模式，不泄漏；
- 拷贝构造：先默认构造，再 `assign_from(other.c_str(), other.size_)`；按 size 最小分配——`size <= N` 留在 local（容量 N），否则堆容量 = size，**不继承源的空闲容量**；
- 析构：`heap` 模式 `delete[] heap_buf_`；local 模式不释放；`noexcept`；
- 拷贝赋值（**容量策略感知**）：
  1. 自赋值守卫 `if (this != &other)`；
  2. 容量足够 → 复用缓冲（即使当前是堆、内容变短也不收缩）；
  3. 不足 → 按 `other.size()` **先分配后释放**；
  4. 拷贝/移动 `size_ + 1` 字节并更新 `size_`；强异常保证；
- 不用 copy-and-swap：交换会把 `capacity` 也换掉，违背“保留更大容量”；
- `operator=(const char*)`：直接 `assign_from(str, strlen(str))`，保留目标容量策略；`src` 指向自身缓冲时走 `memmove`，重叠安全；
- `assign_from(src, n)`：`n > kMaxCapacity` 先抛 `length_error`；`n <= capacity_` 时 `memmove`（允许 src 指向自身）+ 补 `'\0'`；否则分配 `n + 1` 字节新堆，先拷贝 src 再释放旧堆，容量 = n；`size_` 最后更新；
- `operator=` 返回 `String&`，支持链式赋值；但运算符返回值是左值，链式外层仍是拷贝（C7）。

## C4. 移动语义与被移后契约（D14）

- **必须手写**：`= default` 对裸指针是逐位拷贝、源不置空 → double-free；
- SSO 后 local 缓冲不能零成本窃取，移动构造/赋值按“源模式”直接分派：
  - 源 local → `memcpy(local_buf_, other.local_buf_, size_ + 1)`；
  - 源 heap → 接管 `other.heap_buf_`；
  - 移动赋值先自移动守卫，若目标当前是 heap 则 `delete[]` 旧堆，再转移；
  - 最后把源重置为 SSO 空串：`local_buf_[0] = '\0'; size_ = 0; capacity_ = kLocalCapacity;`
- 两种操作都零分配、`noexcept`；D14 的契约保持不变；
- 被移后契约（强于标准的 valid but unspecified）：
  - 空串：`size() == 0`、`c_str()` 可安全当 C 字符串、可析构、可重新赋值；
  - `capacity()` 不保证；当前实现回到 `kLocalCapacity`；
  - 自移动赋值是 no-op（内容不变）；
- **不要追 std::string 的 moved-from 形状**：`capacity()==15/22` 是 SSO 内部缓冲，不是契约；测试里的指针断言按“源是否 heap”分支并标注白盒。

## C5. 容量管理接口（D15 / D16 / D17）

| 接口              | 语义                                                           | 实现要点                                                                               |
| ----------------- | -------------------------------------------------------------- | -------------------------------------------------------------------------------------- |
| `reserve(n)`      | 保证 `capacity() >= n`；只增不减；no-op 条件 `n <= capacity()` | `n > capacity()` 时精确分配 `n + 1` 字节（此时 `n > N`，堆）；强异常保证              |
| `push_back(ch)`   | 追加一个字符                                                   | `size_ == capacity_` 时按 `max(2×capacity, size+1)` 增长；`size_ >= kMaxCapacity` 时抛 `length_error` |
| `append(...)`     | `append(const char*)` / `append(const String&)`；返回 `*this`，支持自引用 | 容量够直接 `memcpy`；不足时按 `max(2×capacity, size+n)` 分配新缓冲，写完前缀、追加段和 `'\0'` 后才释放旧缓冲 |
| `shrink_to_fit()` | 尽量释放未使用容量                                             | `size_ <= N` 时迁移到 local（`capacity=N`）；`size_ > N` 时堆容量收缩到 `size_`；已是最小容量时 no-op；会分配，不能 `noexcept` |

- `reserve` / `shrink_to_fit` / `push_back` 的内存操作走同一个私有入口：

```text
reallocate(new_capacity):
    new_capacity = max(new_capacity, N)
    若 new_capacity == capacity_：直接返回
    new_size = min(size_, new_capacity)
    1. new_capacity > N：
       new char[new_capacity + 1]；
       从活跃缓冲拷贝 new_size 字节；
       若原来是堆，delete[] 旧堆；
       heap_buf_ = 新；[new_size] = '\0'
    2. new_capacity == N：
       从旧堆拷贝 new_size 字节到 local_buf_；
       local_buf_[new_size] = '\0'；
       delete[] 旧堆
    3. size_ = new_size；capacity_ = new_capacity
    异常：超上限抛 length_error；失败时对象不变（强保证）
```

- 当前调用路径都满足 `new_capacity >= size_`（`shrink_to_fit` 传 `size_`，其余传更大值）；`min` 只是防御性写法，正常路径不会截断。
- `grow_capacity(current)` 是纯计算函数：返回 `2×current`（超过 `kMaxCapacity` 时封顶），不分配、不修改对象；调用方再与目标容量取 `max`。`push_back` 和 `append` 共用同一增长公式，不重复写溢出判断。
- `append(const char*)` / `append(const String&)` 的扩容路径是例外，**不能**直接调用 `reallocate`：`reallocate` 在旧缓冲有效期内只拷贝前缀，随后释放旧缓冲，追加段还没拷；若源串指向本对象旧缓冲（`s.append(s)`、`s.append(s.c_str())`），后续拷贝就会悬垂。正确顺序是“分配新缓冲 → 拷前缀 → 拷追加段 → 写 `'\0'` → 释放旧缓冲 → 更新成员”，即 `append_impl` 的融合式分配。
- `append_impl(src, n)` 统一两条路径：`n == 0` 直接返回（不失效指针）；`n > kMaxCapacity - size_` 在分配前抛 `length_error`；容量足够时 `memcpy` 到 `data() + size_` 再补 `'\0'`；不足时走上面的融合式分配。只有分配可能抛，故为强异常保证。
- 自引用且不扩容时，合法源区间 `[data()+k, data()+size_)` 的终点不超过 `data() + size_`，目标从 `data() + size_` 开始，二者不重叠；只拷贝 `n` 字节，不能连旧 `'\0'` 一起拷 `n+1`（旧 `'\0'` 正好是目标首字节，会构成重叠拷贝）。

## C6. 增长策略与溢出防护

```text
push_back 满时：
    新容量 = max(2 × capacity_, size_ + 1)
    缓冲   = 新容量 + 1 字节

append 需要扩容时：
    新容量 = max(2 × capacity_, size_ + n)
    缓冲   = 新容量 + 1 字节

上限：kMaxCapacity = SIZE_MAX - 1   // 缓冲字节数 = capacity_ + 1 不能回绕
```

- SSO 下默认容量为 `kLocalCapacity`；local 满（`size_ == N`）时首次 `push_back` 增长到 `max(2N, N+1) = 2N`，随后进入堆模式；堆容量始终 `>N`。
- `push_back` 在 `size_ >= kMaxCapacity` 时先抛 `length_error`；`append` 在 `n > kMaxCapacity - size_` 时先抛，**不要**先算 `size_ + n`（无符号回绕）。
- 增长因子用**整数**（本项目硬编码 2）：`size_t` 超过 2⁵³ 后 `double` 不能精确表示每个整数，`float` 更早（2²⁴）；浮点转回 `size_t` 越界是 UB；
- 若将来实验 1.5× / 2.5×：
  - 1.5×：`grown = capacity_ + capacity_ / 2`；溢出判断 `capacity_ <= kMaxCapacity - capacity_ / 2`；
  - 2.5×：`2×capacity_ + capacity_ / 2`，先判 `2*capacity_` 不超限，再判加 `capacity_/2` 不超限；
  - 一般 `p/q`：`capacity_ + capacity_*(p-q)/q`，先判乘法再判加法；
  - **不要**写 `if (capacity_ * 3 / 2 <= kMaxCapacity)`：乘法先执行，回绕后比较的是错误值；
- 超限抛 `std::length_error`（在分配之前）；失败后对象不变（强保证）。

## C7. API 设计细节

- `String(const char* s)` 与 `std::string` 一致，**不加 `explicit`**，允许 `String s = "abc";`；代价是隐式转换，需在文档中说明；
- `String(const char*, std::size_t)` 与 `String(std::size_t, char)` 同样不加 `explicit`；后者 count-first 与 std 一致；`String('x', 3)` 会按整数转换命中填充构造（`'x'→size_t`、`3→char`），属调用方错误；`String(0, 0)` 会二义，测试里避免（std 的可用性依赖实现细节，不是可移植契约）；`String(nullptr, 0)` 违反前置，不测试；
- `npos` 是 `static constexpr std::size_t`；`erase` 有索引和迭代器两类重载。裸指针迭代器使 `erase(0)`、`erase(0, 0)` 二义；清空用 `erase()` 或 `erase(begin(), end())`；
- `insert` 公开 String / C 串 / 指针+count / 迭代器字符四种；不提供 fill `insert(pos, count, char)`。`insert(0, 'x')` 命中迭代器重载（0 是空指针），`insert(0, 0, 'x')` 在移除 fill 后命中指针重载（nullptr、count=120）；测试与文档都避免 0 字面量；
- `_s` 在 `stl::string_literals` 中，使用 `using namespace stl::string_literals;`；与 `std::string_literals` 的 `s` 后缀可共存，细节见 C13；
- `operator=(const char*)` 与 `operator=(const String&)`、`operator=(String&&)` 三者并存：左值走拷贝、临时量走移动、C 字符串走 `assign_from`；C 字符串指向自身缓冲时用 `memmove`；
- `operator=` 返回 `String&`；链式赋值 `a = b = c` 的外层是拷贝（返回值是左值）；
- `swap(String&) noexcept`：交换内容、size、capacity；四象限分派；自交换显式守卫；`std::swap` 由移动构造 + 两次移动赋值组成；
- `c_str()` 返回内部缓冲指针（SSO 时指向对象内部）；任何扩容/收缩/赋值都可能使其失效；`append` / `operator+=` 扩容时同样失效，文档中写明；
- `operator[]` 不检查边界、非 const 返回 `char&`、const 返回 `const char&`；`at()` 检查并在 `pos >= size_` 时抛 `std::out_of_range`；写入 `pos == size_` 属 UB；
- 访问器 `size/empty/capacity/c_str` 全部 `noexcept`；`reserve/push_back/shrink_to_fit/append/operator+=/insert` 都可能分配，不标 `noexcept`；`erase` 不分配，但索引重载会抛 `out_of_range`，也不标 `noexcept`；`at` 抛异常，`operator[]` 不抛但越界是 UB。

## C8. 与 std::string 的对照

| 维度             | 本项目 String                   | std::string            | 说明                         |
| ---------------- | ------------------------------- | ---------------------- | ---------------------------- |
| capacity 单位    | 字符（不含 `'\0'`）             | 字符（不含 `'\0'`）    | 已对齐                       |
| 默认 capacity    | 15（SSO，实现值）               | 15/22（SSO，实现值）   | 实现差异，不是契约           |
| 被移后           | 空串（本项目契约），cap 回到 N  | valid but unspecified  | 我们更强；cap=N 是实现值     |
| reserve 是否精确 | `n > capacity()` 时精确         | 实现可能按增长策略多给 | 标准只保证 `capacity() >= n`；短串 `n<=N` 为 no-op |
| shrink_to_fit    | 短串→N；长串堆 cap=size         | 非约束请求             | 我们绑定更强，但结果不是 `capacity==size` 一律成立 |
| 移动代价         | 构造/赋值都零分配、`noexcept`   | SSO 下通常零分配       | 直接分派，不经过 swap        |
| 容量增长         | 2×（从 N 或堆容量起）           | 实现相关（1.5×/2×）    | 两者都满足均摊 O(1)          |
| `String(s,n)`    | 恰好 n 字节，允许内嵌 `'\0'`；`n==0` 空串，`s` 仍须非空 | 同；标准要求 `s` 指向至少 n 个元素，`nullptr/0` 非正式保证 | 不把实现的 nullptr 容忍当契约 |
| `String(n,ch)`   | count-first；容量 `max(n,N)`    | count-first；容量至少 n | 参数顺序对齐 std；容量按构造最小 |
| 构造容量         | `max(n,N)`（N=15）              | 至少 n，实现可多给     | 我们绑定最小容量             |
| erase            | `npos`；`pos>size` 抛 `out_of_range`；count 截断；迭代器参数 `const_iterator`；改变 size 全失效 | 同；`const_iterator` 是类，`erase(0)` 选索引重载 | 我们的裸指针导致 `erase(0)`/`erase(0,0)` 二义，需文档规避 |
| insert           | String / C 串 / 指针+count / 迭代器字符；无 fill(count,char)；自引用安全 | 有 fill `insert(pos,count,char)`；语义相同 | 移除 fill 是 API 裁剪；长度感知原语覆盖内嵌 `'\0'` |
| 字面量 `_s`      | `stl::string_literals`；按字面量长度构造 | `std::string_literals` 的 `s`；长度同样完整 | 后缀不同，可共存；不照抄命名空间层级 |

**结论**：向 std 对齐的是**契约与单位**；不要对齐**实现现状**（SSO 容量、reserve 精确性、moved-from 形状、`nullptr/0` 容忍）。

## C9. String 专项事故案例

| 事故                          | 根因                                                              | 修复/预防                                          |
| ----------------------------- | ----------------------------------------------------------------- | -------------------------------------------------- |
| 浅拷贝 double-free            | 默认拷贝/移动复制裸指针                                           | 深拷贝 + 手写移动；ASan 演示（M2 `copy_disaster`） |
| `memcpy` 越界读               | `reallocate` 里按 `new_capacity + 1` 拷旧缓冲，而不是 `size_ + 1` | 先修长度；ASan 在两端抓到（普通构建全绿）          |
| 忘记 `delete[]` 只在 Linux 报 | MSVC ASan 没有 LeakSanitizer                                      | Linux ASan 做泄漏门禁；Windows 用 CRT 调试堆       |
| capacity 差 1                 | 口径混用（含/不含 `'\0'`）                                        | 统一为字符数；缓冲 = capacity+1；不变量 + 测试     |
| 填充构造 size 未更新          | `reserve` + `memset` 后忘记写 `size_`；`size()==0` 但缓冲有内容   | 填充成功后立即 `size_ = n`；测试逐 n 检查 size/内容/拷贝构造 |
| erase 后结尾符未搬            | `memmove` 长度少 `+1`，只搬有效字符不搬 `'\0'`                     | `memmove(..., size-pos-count+1)`；测试检查 `c_str()[size()]` |
| `insert(0,0,'x')` 误命中      | 移除 fill 后 `0→const char*`，第三参数 `'x'→count`                | 文档/测试避免 0 字面量；必要时再加 deleted 保护重载        |
| 自移动后对象被清空            | 移动赋值缺守卫；自移动时执行了清空源                              | 守卫放在移动赋值入口                               |
| 赋值后容量丢失                | 临时量触发了移动赋值                                              | 明确值类别；容量策略测试                           |
| 扩容后读到旧指针              | `c_str()`/迭代器失效                                              | 文档化失效规则；白盒测试注明                       |
| 自引用 append 扩容后源悬垂    | 先释放旧缓冲再拷追加段                                            | 融合式分配；扩容/不扩容两条路径都测；ASan          |
| 自引用赋值 `memcpy` 重叠      | `operator=(const char*)` 直接在自身缓冲上 `memcpy`                | 无扩容路径改 `memmove`；Linux ASan 报 `memcpy-param-overlap`，Windows ASan 不查，不能以 Windows 绿为准 |
| 内嵌 `'\0'` 被 C 串函数截断   | 用 `strlen`/`strcmp` 测量或比较整串内容                           | `size_` 是长度权威；String 与 C 串重载语义分开；`memcmp` |
| const 对象被写穿              | const 访问器返回 `char&`                                          | const 重载返回 `const char&`；`static_assert` 返回类型 |

## C10. String 测试清单

- 构造：默认（SSO，`capacity()==N`）、空串、短串、长串、任意 C 字符串（`nullptr` 是前置条件违反，不测）；SSO 边界 `N-1/N/N+1/N+2` 的构造/copy/move；
- 带长度/填充构造：`String(s,n)` 的 `n==0`（`s` 非空；`nullptr` 是前置违反，不测）、截断、`n==strlen`、源不以 `'\0'` 结尾、n 含源结尾 `'\0'`、内嵌/全 `'\0'`、`N-1/N/N+1/N+2`、长串；`String(n,ch)` 的 `n==0`、边界、逐字节、全 `'\0'`、拷贝构造；构造后同时断言 `size()`、`c_str()[size_]`、`memcmp`，填充构造尤其防“只填充没设 `size_`”；
- 字面量 / erase / insert：`_s` 的类型/空串/内嵌 `'\0'`/长字面量/与 std `s` 共存；erase 索引+迭代器、`count=0/1/剩余/npos`、`pos==size`、`out_of_range`、内嵌 `'\0'`、capacity/指针不变、结尾符；insert 的 String/C 串/指针+count/迭代器字符、`count=0`、SSO→heap、`reserve` 原地、自引用前缀/跨点/尾部/整串、C 串 `strlen` 与 String `size()` 的内嵌 `'\0'` 差异、`out_of_range`/`length_error`、失败不变；不要写 `erase(0)`、`erase(0,0)`、`insert(0,'x')`、`insert(0,0,'x')`；
- 拷贝：深拷贝、容量策略（本地/本地、堆/堆、短→长、长→短）、短内容堆串（`reserve` 后 size 仍小）的拷贝构造/赋值、自赋值、链式、空串；C 字符串指向自身缓冲的赋值；
- 移动：源 local/heap、短内容堆串、堆→堆、源为空、源可复用、自移动 no-op、链式移动、`std::vector<String>` 扩容；移动后源 `capacity()==N` 是实现值，不是契约；
- 容量：默认 `capacity()==N`；`reserve(n<=N)` no-op；`reserve(N+1)` 精确分配；`shrink_to_fit` 短串→N、长串→size、二次 no-op；`reserve(SIZE_MAX)` 抛 `length_error` 且对象不变；`push_back`/`append` 从 N→N+1 的 SSO/堆边界；
- 访问：`operator[]` / `at` 的 const/非 const 返回类型（`static_assert`）、读写、`pos == size_` 读 `'\0'`、`at` 越界抛 `out_of_range` 且对象不变；
- 追加：`append` / `operator+=` 的 `const char*` 与 `String` 重载、空串 no-op（指针不变）、返回 `*this`、链式、`reserve` 后不扩容、自引用（`s.append(s)`、`s += s`、`s.append(s.c_str())`、`s.append(s.c_str()+k)`）、扩容/不扩容两条路径；SSO 下源可能指向 local 或 heap；
- 内嵌 `'\0'`：`append(String)` 按 `size_` 保留全部字节，`append(const char*)` 按 C 串语义截断；断言用 `size()` + `memcmp`，不用 `strcmp`/`strlen`；
- 属性：`size() <= capacity()`、`c_str()[size_] == '\0'`；`strlen(c_str()) == size()` 仅对无内嵌 `'\0'` 的内容成立；移动构造/赋值的 `noexcept` 用 `static_assert` 钉住；
- 失败路径：`at` 越界可测；`append` 的 `length_error` 与 `push_back` 的 `kMaxCapacity` 上限分支在 64 位不可正常构造，记录为代码审查/一次性实验缺口；
- 白盒断言（指针易主、capacity 变化次数、`reserve`/`shrink` 后指针稳定、模式判别）必须注释用途；SSO 容量 N 从默认构造推导，不写死 15；指针易主只对“源是 heap”成立，local 源不应断言接管堆地址；
- 平台差异：Linux ASan 检查 `memcpy-param-overlap` 与 LSan；Windows ASan 不查这两项，Windows 绿不能替代 Linux ASan；测试不依赖 `<cassert>`（`NDEBUG` 会移除）。

## C11. M5 访问与追加：陷阱与测试

### 访问契约

- `operator[]` 不做边界检查：非 const 返回 `char&`，const 返回 `const char&`；`data()[size_] == '\0'`，所以 `pos == size_` 可读结尾符，但写入 `pos == size_` 或访问 `pos > size_` 属 UB。
- `at()` 做检查：`pos >= size_` 抛 `std::out_of_range`；成功返回字符引用。const 对象只能拿到 `const char&`，写操作在编译期被拒绝。
- 两个重载不能只靠返回类型区分（返回类型不参与签名），必须靠 `this` 的 const 性；细节见 B10。
- 测试返回类型用 `static_assert` + `decltype`，测试写权限用“非 const 可写、const 只读”；`at` 越界后检查 `size()` 和内容不变（`at` 不修改对象）。

### 自引用追加

- 危险入口：`s.append(s)`、`s += s`、`s.append(s.c_str())`、`s += s.c_str()`、`s.append(s.c_str() + k)`。
- 扩容会释放旧缓冲；若实现先 `reallocate` 再拷贝源串，源指针已悬垂。不要用“比较指针是否在 `[data(), data()+size_+1)` 内”作为唯一方案：跨对象指针关系比较不可移植，见 B11。
- 本项目采用融合式分配（D16）：先分配新缓冲，在新缓冲中完成前缀和追加段拷贝，最后才 `delete[]` 旧缓冲；因此不需要别名检测，`String` 和 `const char*` 两种重载都安全。
- 不扩容时，合法自引用源的终点不超过 `data() + size_`，目标从 `data() + size_` 开始，不重叠；只拷 `n` 字节，不能连旧 `'\0'` 一起拷 `n+1`，否则旧 `'\0'` 正好是目标首字节，构成重叠 `memcpy`。
- SSO 下源可能指向 `local_buf_` 或 `heap_buf_`：不扩容时同样按“目标从末尾开始”保证不重叠；扩容时融合式分配先把前缀和源拷到新堆，再切换模式/释放旧堆，`local` 源无需释放。
- `operator+=` 只是委托 `append`；测试要覆盖两种重载的自引用，并检查 `&(s += ...) == &s`。

### 内嵌 `'\0'`

- `String` 可以包含内嵌 `'\0'`：`push_back('\0')` 或 `operator[]`/`at` 写入；`size_` 是唯一长度权威，`c_str()[size_]` 仍是结尾符。
- `append(const String&)` 必须按 `other.size_` 拷贝全部字节；`append(const char*)` 按 C 串语义，遇到第一个 `'\0'` 停止。二者不能互相替代。
- `c_str()` 仍是 null-terminated，但 C 字符串函数只看到第一个 `'\0'` 之前的前缀；`strlen(c_str())` 可能小于 `size()`，这不是不变量违反。
- 内嵌 `'\0'` 的测试用 `size()` + `memcmp`；禁止用 `strcmp`/`strlen` 判断整串内容。

### 测试与失败路径

- 追加的两种前置都要测：`capacity_ == size_`（必扩容）与 `reserve` 后（不扩容，白盒断言 `c_str()` 指针不变）。
- 覆盖四种入口：`append(const char*)`、`append(const String&)`、`operator+=(const char*)`、`operator+=(const String&)`；再加空串 no-op、返回引用、链式调用。
- `at` 越界是可直接测的失败路径；`append` 的 `length_error` 与 `push_back` 的 `kMaxCapacity` 上限分支在 64 位不可正常构造，记录为代码审查或一次性调小上限的实验缺口，不引入生产测试缝。
- 自引用组合必须交给 ASan；`memcpy` 重叠与泄漏只有 Linux ASan 覆盖，Windows ASan 不能替代；普通构建全绿不能证明没有 use-after-free。

## C12. M7 迭代器与视图

- 类型：`iterator = char*`、`const_iterator = const char*`；`reverse_iterator` / `const_reverse_iterator` 用 `std::reverse_iterator` 包装。标准 typedef（`value_type`、`size_type`、`difference_type`、`reference`、`pointer` 等）完整提供，方便泛型代码。
- 半开区间：`begin() == data()`，`end() == data() + size_`；`end` 不含结尾 `'\0'`。空串 `begin == end`，`std::distance == 0`。
- 反向：`*rbegin()` 是最后一个字符；`rbegin().base() == end()`，`rend().base() == begin()`；空串 `rbegin == rend`。
- 视图：`data() == c_str()`，`data()[size_] == '\0'`；非 const `data()` 只能写 `[0, size_)`。`front() == *begin()`，`back() == *(end() - 1)`；`front/back` 前置条件 `!empty()`。
- `pop_back()`：前置条件 `!empty()`；`--size_` 后写 `data()[size_] = '\0'`；不改变 capacity。空串调用是 UB，不检查。
- 失效契约（SSO 保守版）：任何改变 `size_` 或 `capacity_` 的操作都使迭代器/指针/引用失效；`reserve(n <= capacity())`、`operator[]`/`data()` 写入不失效。`move`/`swap` 使两个操作数的所有迭代器/指针/引用失效，即使数值上的 size/capacity 没变；SSO 的 `data()` 指向对象内部，尤其不能跨 move/swap 保存。精确的“仅 end 失效”规则留给 Vector 阶段。
- 算法：raw pointer 是随机访问迭代器；`find/sort/reverse/copy/distance` 直接可用。算法看到内嵌 `'\0'`，但 `c_str()` 的 C 串视图仍会截断。
- 测试：空串/短串/长串、const/非 const、range-for、反向、`data/front/back`、`pop_back`、内嵌 `'\0'`、算法与 `std::begin/cbegin/rbegin`。I/O 测试使用标准 `stringstream` 作为流缓冲，不把 `std::string` 当作 String 的替身。
- SSO 后，涉及“迭代器等于内部缓冲指针”的白盒断言按模式分支：local 的 `data()` 指向对象内部，move/swap 后旧指针失效；heap 源 move 后物理指针可能仍有效，但契约上仍失效。

## C13. M8 字面量、erase/insert（D20 / D21 / D22）

### `npos` 与 erase

- `npos`：`static constexpr std::size_t npos = static_cast<std::size_t>(-1)`；C++17 静态 constexpr 成员隐式 inline，不需要类外定义。
- 索引重载：`erase(pos = 0, count = npos)`；`pos > size()` 抛 `out_of_range`；`count = min(count, size() - pos)`；`pos == size()`/`count == 0` 是 no-op。
- 不分配、`capacity()` 不变；`memmove(data()+pos, data()+pos+count, size()-pos-count+1)` 必须包含结尾 `'\0'`，最后更新 `size_`。少搬 `+1` 会让 `c_str()` 暴露旧字符，直接违反不变量。
- 迭代器重载：`erase(const_iterator)` / `erase(const_iterator first, last)`；前置有效范围，无效是 UB，不做运行期检查；先算 offset/count，再委托索引重载；返回删除区间之后的位置（原 `last` 或 `end()`）。
- 裸指针迭代器使 `erase(0)`、`erase(0,0)` 与迭代器重载二义；清空用 `erase()`/`erase(begin(), end())`，测试不要写 `erase(0)`。
- 失效：改变 size 的 erase 使所有迭代器/指针/引用失效；`count == 0`/空范围不改变 size，不失效。
- 异常：只有索引重载可能抛 `out_of_range`；不标 `noexcept`。

### insert

- 公开重载：`insert(pos, const String&)`、`insert(pos, const char*)`、`insert(pos, const char*, count)`、`iterator insert(const_iterator, char)`；不提供 `insert(pos, count, char)`。
- `insert(pos, const char*)` 前置 `str != nullptr`（内部 `strlen`）；`insert(pos, const String&)` 的 `data()` 即使空串也非空，`size()==0` 时是 no-op。
- `String` 重载委托 `insert(pos, s.data(), s.size())`；`const char*` 重载委托 `insert(pos, str, strlen(str))`；迭代器字符插入用一个 1 字节局部源委托 `insert(offset, ptr, 1)`。
- 长度感知原语：前置 `ptr != nullptr`（`count == 0` 也一样）且 `[ptr, ptr+count)` 有效可读；`pos > size()` 抛 `out_of_range`；`count == 0` 在检查位置后直接返回；`size()+count` 超限抛 `length_error`；拷贝恰好 count 字节，允许内嵌 `'\0'`。
- 原地路径（`new_size <= capacity()`）：先算 `new_size = size()+count`；源区间 `[ptr, ptr+count)` 与改写区间 `[data()+pos, data()+new_size]` 相交时，先构造临时 `String` 再 `memmove`；源区间结束于 `pos` 之前可免临时。用 `std::less<const char*>` 做区间比较，不用内置 `<`。
- 扩容路径（`new_size > capacity()`）：`new_capacity = max(grow_capacity(capacity()), new_size)`；先 `new`，按 prefix + 源 + suffix 拷贝，最后释放旧缓冲。旧缓冲在拷贝期间存活，因此自引用不需要临时对象或别名检测。
- `pos > size()`、长度检查都在分配/修改前；`new`/临时对象是唯一可能失败点；之后 `memmove`/`memcpy` 不抛，强异常保证成立。
- 自引用：`s.insert(pos, s)`、`s.insert(pos, s.c_str())`、`s.insert(pos, s.c_str()+k)`；String 重载按 `size()` 保留内嵌 `'\0'`，C 串重载按 `strlen` 截断。
- 失效：改变 size 的 insert 使所有迭代器/指针/引用失效；`count == 0`/空源不改变 size，不失效。
- 重载坑：`insert(0, 'x')` 命中 `insert(const_iterator, char)`（0 是空指针）；移除 fill 后 `insert(0, 0, 'x')` 命中 `insert(size_t, const char*, size_t)`（nullptr、count=120），`insert(0, 0, 0)` 同理。文档和测试都避免 0 字面量；若真要恢复 fill，需重新评估这组重载。

### 字面量 `_s`

- `inline namespace string_literals` 中提供 `inline String operator""_s(const char*, std::size_t)`，定义在头文件；返回 `String(str, n)`。
- `n` 是字面量完整长度：含内嵌 `'\0'`，不含隐式结尾；`""_s` 的 n=0 得到空串，`"a\0b"_s` 的 size() 是 3。
- 不能 `constexpr`（`String` 非 literal type），不能 `noexcept`（长字面量会分配）；`inline` 头文件定义避免 ODR。
- 使用 `using namespace stl::string_literals;`；与 `std::string_literals` 的 `s` 后缀不冲突。`static_assert` 可检查 `decltype("abc"_s)` 是 `stl::String`，长度在运行时测。

### 测试要点

- `npos` 用 `static_assert` 钉住；字面量测类型、空串、内嵌 `'\0'`、长字面量、与 std 后缀共存。
- erase 每个真正删除字符的路径都要检查 `c_str()[size()] == '\0'`；这是本次实现最初漏掉 `+1` 时唯一暴露问题的断言。
- insert 自引用至少覆盖：整串、末尾、前缀、正好结束于插入点、跨插入点、尾部源、C 串内嵌 `'\0'`、长串扩容；扩容/原地两条路径都测。
- 避免 UB 调用：`erase(0)`、`erase(0,0)`、`erase(end())`、`insert(0,'x')`、`insert(0,0,'x')` 不写进测试。

---

# Part D · 附录

## D1. 开工检查清单

**通用/新类：**

- [ ] 不变量写下来了吗？每个函数边界都能恢复吗？
- [ ] 谁拥有、谁释放、异常时谁清理？（Rule of Five / Rule of Zero）
- [ ] 拷贝/移动是深拷贝/窃取，而不是逐位复制？
- [ ] 移动构造/移动赋值标 `noexcept` 了吗？声明和定义一致吗？
- [ ] 自赋值、自移动安全吗？守卫放在正确的函数里了吗？
- [ ] 赋值/扩容/收缩遵循“先分配后释放”的强保证模式了吗？
- [ ] 按值返回时，返回的是局部对象/参数本身（可省略/移动），而不是返回 `T&` 表达式导致多一次拷贝？
- [ ] 相同功能是否抽成了 helper/统一入口？抽象是否服务不变量和可读性，而不是单纯为去重？（B13）
- [ ] 长度/容量单位统一吗？结尾符只在实现内部吗？
- [ ] 带长度构造是否按 n 字节而不是 C 串语义？`n == 0` 时 `s != nullptr` 的前置写清了吗？填充构造是否在填充后设置 `size_`？
- [ ] erase 搬尾部时把结尾 `'\0'` 一起搬了吗（长度 `size-pos-count+1`）？
- [ ] insert 是否按“源区间 vs 改写区间”处理自引用？扩容路径是否保留旧缓冲到拷贝完成？`count == 0` 是否早退？
- [ ] 裸指针迭代器下的 `erase(0)` / `insert(0, ...)` 重载坑是否文档化并在测试中规避？
- [ ] 所有算术在溢出前判断了吗？超限抛 `length_error` 了吗？
- [ ] const 访问器是否只返回 `const` 引用？非 const 对象才暴露可写引用吗？
- [ ] 指针归属/别名判断是否避免了跨对象内置 `<`？能否用操作顺序消除检测？
- [ ] 析构、访问器、swap 是否 `noexcept`？有没有在 `noexcept` 里分配？
- [ ] 测试覆盖正常/边界/失败路径吗？契约断言与白盒断言分开了吗？
- [ ] 四套 preset 全绿、0 warning、ASan 无报告吗？
- [ ] ADR、文档、文件头注释同步更新了吗？

**容器（Vector 前夜）：**

- [ ] 缓冲与元素生命周期分离（placement new / 显式析构）？
- [ ] 扩容用 `move_if_noexcept`，而不是 `memcpy`？
- [ ] `erase/insert` 的搬移用移动赋值，且知道无拷贝回退？
- [ ] 迭代器/指针失效规则写清了吗？
- [ ] `emplace_back` 参数转发、自引用插入（`v.insert(v.begin(), v[0])`）考虑了吗？
- [ ] 元素构造失败时的清理路径测了吗？

## D2. 事故速查

| 症状                       | 根因                                  | 预防                                |
| -------------------------- | ------------------------------------- | ----------------------------------- |
| double free                | 默认拷贝/移动复制裸指针               | Rule of Five；手写移动；ASan        |
| heap-buffer-overflow（读） | `memcpy` 长度用了新容量而非 `size_+1` | 注释写清拷贝契约；ASan 四套         |
| 只在 Linux 报泄漏          | MSVC ASan 无 LSan                     | Linux ASan 门禁；Windows CRT 调试堆 |
| capacity 差 1              | 含/不含 `'\0'` 的口径混用             | 统一字符口径；缓冲 = capacity+1     |
| `size()==0` 但数据有内容   | 填充构造漏设 `size_`                  | 构造后立即设 `size_`；逐 n 测 size/内容/拷贝 |
| erase 后 `c_str()` 有尾随字节 | `memmove` 长度少 `+1`，没搬结尾 `'\0'` | 搬尾部长度 `size-pos-count+1`；检查 `c_str()[size()]` |
| `insert(0,0,'x')` 静默走错重载 | 移除 fill 后 `0→const char*`、`'x'→count` | 文档/测试避免 0 字面量；必要时加 deleted 保护 |
| 静默的错误容量             | 无符号乘法先回绕再比较                | 先判断后计算；`kMaxCapacity`        |
| 自移动后对象为空           | 移动赋值缺守卫                        | 守卫放在移动赋值入口                |
| 赋值后容量丢失             | 临时量触发移动赋值                    | 明确值类别；容量策略测试            |
| 悬垂指针/迭代器            | 扩容后继续用旧地址                    | 文档化失效规则；白盒测试注明        |
| 浮点容量误差               | 用 `float/double` 算尺寸              | 整数/有理数因子                     |

## D3. String → Vector 迁移对照

| String（已实现）             | Vector（阶段 C）                                          |
| ---------------------------- | --------------------------------------------------------- |
| `union(local_buf_/heap_buf_) + size_ + capacity_` | `begin / end / end_of_storage` 三指针                     |
| 元素 `char`（trivial）       | 元素 `T`：placement new + 显式析构                        |
| 扩容 `memcpy`                | 逐元素 `move_if_noexcept`（不抛则移动，否则拷贝）         |
| 容量单位 = 字符              | 容量单位 = 元素                                           |
| `push_back(char)`            | `push_back(const T&)` / `push_back(T&&)` / `emplace_back` |
| 移动构造 `noexcept`          | 元素移动构造 `noexcept` 决定 vector 扩容是否移动          |
| erase/insert 搬移 = `memmove`/拷贝（char） | Vector 用移动赋值，无拷贝回退；迭代器失效更严格 |
| 扩容失败回滚                 | 元素构造失败：销毁已构造元素、释放新缓冲，保持强保证      |
| `s = s` 自赋值               | `v.insert(v.begin(), v[0])` 自引用插入是额外陷阱          |

## D4. 决策索引

本笔记直接引用的决策：

| 决策 | 主题                                   | 笔记中的位置 |
| ---- | -------------------------------------- | ------------ |
| D13  | 拷贝赋值：容量复用、不用 copy-and-swap | C3           |
| D14  | 移动语义与被移后状态                   | C4           |
| D15  | 容量口径与增长策略                     | C2 / C5 / C6 |
| D16  | 自引用追加：融合式分配与内嵌 `'\0'`    | C5 / C11     |
| D17  | SSO 存储与模式判别                     | C1 / C2      |
| D18  | SSO 下的拷贝、赋值与交换               | C3 / C7 / C10 |
| D19  | 带长度构造与填充构造                   | C3 / C7 / C8 / C10 |
| D20  | `npos` 与 erase                        | C7 / C8 / C13 |
| D21  | insert 与自引用                        | C7 / C8 / C13 |
| D22  | 字面量 `_s`                            | C7 / C8 / C13 |

完整记录（背景、理由、日期）见 [teaching-plan.md](teaching-plan.md) §3；
若本笔记与 ADR 冲突，以 ADR 为准。

## D5. 参考

- [teaching-plan.md](teaching-plan.md)：课程进度与 D1–D22 决策记录
- [AGENTS.md](../AGENTS.md)：构建入口、代码规范、提交与 AI 协作红线
- [string.hpp](../stl/include/stl/string.hpp)：契约与不变量
- [string.cpp](../stl/src/string.cpp)：RAII、拷贝/移动、容量管理、访问/修改、erase/insert 实现
- [test_string.cpp](../stl/tests/test_string.cpp)：契约/白盒测试范例

> 维护约定：Part A/B 保持稳定；Part C 随 M5–M8 追加（访问与修改、运算符、迭代器、SSO、字面量与 erase/insert）。每个里程碑只追加“新接口的陷阱与测试方法”，不重写通用规则。

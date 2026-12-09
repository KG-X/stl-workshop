# STL 容器工坊 · 教学计划

> **版本** v1.8 · 2026-12-09 更新
> **性质**：活文档——随课程推进持续勾选进度、追加决策记录。
> **读者**：学员本人 + 辅助 AI。项目骨架建成后，本文将被 `README.md` 与 `AGENTS.md` 引用。

---

## 1. 项目目标

1. **从 0 到 1 手写 STL 风格容器**（String → Vector → …），吃透背后的内存模型、值语义与设计取舍；
2. **同步学会现代 C++ 工程化**：CMake（多配置 / 跨平台 / Presets）、Git、VSCode 调试、测试习惯、AI 协作规范。

## 2. 环境基线（2026-10-27 双端验证通过）

| 端 | 组件 | 版本 / 状态 |
|---|---|---|
| Windows | IDE | VSCode（主）+ Visual Studio Community 2019（备胎） |
| Windows | 编译器 | MSVC v142，工具集 14.29.30133（完整 C++17；x64 支持 ASan） |
| Windows | CMake | 4.3.2（`D:\cmake-4.3.2-windows-x86_64`），默认生成器 `Visual Studio 16 2019` |
| Windows | Git | 2.33.1 |
| WSL2 | 发行版 | Ubuntu 22.04 |
| WSL2 | 编译/构建/调试 | g++ 11.4.0、gdb 12.1、GNU Make 4.3、ninja 1.10.1 |
| WSL2 | CMake | 3.22.1（Ubuntu 22.04 apt 上限；本计划够用，见下） |

**说明**

- Ubuntu 22.04 官方 apt 源的 cmake 上限就是 3.22.1。本计划采用 CMakePresets **version 3** 规范（要求 CMake ≥ 3.21），双端通吃；将来确需新特性时，再经 Kitware 官方 apt 源升级，现阶段不做。
- 源码单副本放 `E:\Code\STL`（WSL 视角 `/mnt/e/Code/STL`）；CMake 工程根为 `stl/`，**所有 cmake/ctest 命令在 `stl/` 下执行**，双端 build 目录（`stl/build/<preset>`）彼此独立、互不污染。

## 3. 已定决策记录（ADR-lite）

| # | 议题 | 结论 | 一句话理由 |
|---|---|---|---|
| D1 | 工具链 | Windows=MSVC（VS2019），Linux=WSL2 gcc；不引入 MSYS2 | 双生态恰好覆盖多配置/单配置两种构建范式，正是学习目标 |
| D2 | C++ 标准 | C++17 起步 | 聚焦容器本质；M6 后视需要评估升 C++20 |
| D3 | 目录布局 | `include/stl` + `src` + `tests` + `examples` + `docs`（Pitchfork 精神） | 公开/私有以 include 划界；生态与 AI 最熟悉的形态 |
| D4 | 测试路线 | 先手写微型断言框架，阶段末期可选引入 doctest | 先懂原理，再上工程工具 |
| D5 | 调试 | VSCode 为唯一主界面（Windows 用 cppvsdbg，WSL 用 Remote-WSL + gdb）；VS2019 作重型备胎 | 一套键位心智，双端通吃 |
| D6 | 换行/编码 | 仓库统一 LF + UTF-8（.gitattributes + .editorconfig 把关） | 跨平台双端构建的卫生前提 |
| D7 | 构建入口 | CMakePresets.json（version 3）：`win-msvc` / `linux-ninja` 双 preset | 两端同一命令：`cmake --preset <名>` |
| D8 | 命名 | 文件/目录名用 ASCII，内容可中文 | 工具链与 AI 兼容性最佳（本文档即此规则首例） |
| D9 | 仓库分层 | 仓库根 = 课程容器（git 治理 + docs）；`stl/` = 完整独立 CMake 工程（库与 tests/examples 同住） | 兑现"独立成活"承诺；贴近 fmt/spdlog 式库仓库形态 |
| D10 | 代码风格 | clang-format：Google 基线 + 4 空格 + 100 列 + 指针贴类型 + Stroustrup 大括号（函数体换行、控制语句同行、else/catch 另起） | 学员拍板；风格交工具执行，人只审阅 |
| D11 | 头文件后缀 | 全库统一 `.hpp`（不用 `.h`） | 明确"C++ 专用头"信号；避免 version.hpp / string.h 混用；与平台 C 头天然区分 |
| D12 | 编码策略 | 内部统一 UTF-8；库/测试字符串字面量用 ASCII，中文只进注释；应用文案用 `u8` + 边界转换（控制台 `SetConsoleOutputCP`、Qt `/utf-8`、Win32 资源文件） | 规避 MSVC C4819 与控制台乱码；库不产出人类文案 |
| D13 | 拷贝赋值策略 | 不用 copy-and-swap：容量足够则复用缓冲区，不足则按 `other.size()` 先分配后释放，自赋值显式检查 | swap 会交换 capacity，违背"保留更大容量"策略；先分配后释放同样达成强异常保证；按 size 分配避免继承源的空闲容量 |
| D14 | 移动语义与被移后状态 | 契约：被移后为空串（`size()==0`、`c_str()` 可用、可析构、可赋值；自移动赋值 no-op）；`capacity()` 不保证。实现：SSO 下源 local → `memcpy`，源 heap → 窃取指针；移动赋值先释放目标旧堆缓冲；两者零分配、`noexcept`；被移后源 `capacity` 回到 `kLocalCapacity`（实现值，不是契约）。D13 仍只针对拷贝赋值 | SSO 的 local 缓冲不能零成本窃取，按四象限直接分派最直观 |
| D15 | 容量口径与增长策略 | `capacity()` 返回可容纳字符数（不含 `'\0'`），缓冲字节数 = `capacity()+1`；`size() <= capacity()`；默认容量为 `kLocalCapacity`（15，SSO）；`reserve(n)` 只在 `n > capacity()` 时精确分配，`n <= capacity()` 为 no-op；`push_back`/`append` 增长按 `max(2×capacity, size+n)`；`shrink_to_fit` 在 `size <= kLocalCapacity` 时迁移到 local（`capacity=N`），否则堆容量收缩到 `size`；均先分配后释放，强异常保证；容量上限 `kMaxCapacity = SIZE_MAX-1`，超限抛 `std::length_error` | 让 `'\0'` 成为实现细节；SSO 下最小物理容量是 N，`shrink_to_fit` 不能承诺 `capacity == size`；2× 增长仍均摊 O(1) |
| D16 | 自引用追加策略 | `append` 扩容采用融合式分配：先分配新缓冲，写完前缀与追加段后才释放旧缓冲；`append(const String&)` 按 `size_` 保留内嵌 `'\0'`，`append(const char*)` 按 C 串语义；不做指针归属检测 | 别名安全由释放顺序保证，避免跨对象指针比较和偏移重算；代价是 append 扩容路径不能复用 `reallocate` |
| D17 | SSO 存储与模式判别 | `union { char* heap_buf_; char local_buf_[kLocalCapacity+1]; }` + `size_` + `capacity_`；`kLocalCapacity=15`（x64 下 union 16 字节，`sizeof(String)==32`）；`capacity_==N` 时 local 活跃，`>N` 时 heap 活跃；堆容量永远 `>N`；默认构造为空 SSO 串；依赖 trivial union + capacity 判别，不读取非活跃成员 | 短串零堆分配；用已有 capacity 字段作判别，不增加 flag；15 由 16 字节内嵌缓冲布局决定，不照抄 std 实现值 |
| D18 | SSO 下的拷贝、赋值与交换 | 拷贝构造按 size 最小分配（`size<=N` → local cap N，否则 heap cap=size，不继承源空闲容量）；拷贝赋值容量足够复用，否则按 `other.size()` 分配；`assign_from(src,n)` 统一构造/赋值路径，C 串自引用赋值用 `memmove`；`swap` 交换内容/size/capacity，自交换 no-op；移动/交换使所有迭代器、指针、引用失效 | 容量是资源不是值；SSO 的最小容量是 `max(size,N)`；`swap` 容量交换作为契约，便于复用和测试；`memmove` 处理重叠赋值，避免 UB |
| D19 | 带长度构造与填充构造 | `String(const char* s, std::size_t n)`：前置 `s != nullptr` 且 `[s, s+n)` 有效（`n == 0` 时 `s` 仍须非空）；按恰好 n 个字符拷贝，允许内嵌 `'\0'`，不要求以 `'\0'` 结尾；`n == 0` 构造空串；容量 `max(n, kLocalCapacity)`；超 `kMaxCapacity` 抛 `std::length_error`。`String(std::size_t n, char ch)`：构造 n 个 ch，参数顺序对齐 `std::basic_string(size_type, charT)`，容量同上；`n == 0` 为空串。两者超 `kMaxCapacity` 均抛 `std::length_error`，分配失败抛 `std::bad_alloc`，构造失败不泄漏。现有 C 串/拷贝构造保持独立；长度构造复用 `assign_from`，填充构造复用 `reserve` + 填充 | 长度构造是 C 串/拷贝构造的自然泛化；填充构造补齐 std 初始化形态；按构造最小容量与 D18 一致；参数顺序跟 std，避免自创 API |
| D20 | `npos` 与 `erase` | 引入 `npos`；`erase(pos = 0, count = npos)`、`erase(const_iterator)`、`erase(const_iterator first, last)`；`pos > size()` 抛 `std::out_of_range`；`count` 截断到剩余长度；`pos == size()`/`count == 0` no-op；迭代器重载前置有效范围，无效是 UB，返回被删区间之后的位置；不分配、`capacity` 不变，`memmove` 搬尾部时必须包含结尾 `'\0'`（长度 `size - pos - count + 1`）；改变 size 使所有迭代器/指针/引用失效；裸指针迭代器使 `erase(0)`/`erase(0, 0)` 与迭代器重载二义，文档化并在测试中规避 | 与 std 语义对齐；erase 不分配，保留 capacity；结尾符是硬不变量；裸指针二义是 `iterator = char*` 的已知代价 |
| D21 | `insert` 与自引用 | 公开 `insert(pos, const String&)`、`insert(pos, const char*)`、`insert(pos, const char* ptr, count)`、`iterator insert(const_iterator, char)`；前两者委托长度感知原语（C 串用 `strlen`，String 用 `size()`）；`pos > size()` 抛 `out_of_range`；`count == 0` no-op；`size + count` 超限抛 `length_error`；原地路径按“源区间 `[ptr, ptr+count)` 与改写区间 `[data()+pos, data()+new_size]` 相交”判断，命中先构造临时 `String`；前缀源结束于 `pos` 前可免临时；扩容路径先分配新缓冲，prefix + 源 + suffix 写完再释放旧缓冲；容量按 `max(2×capacity, new_size)`；强异常保证。不实现 `insert(pos, count, char)`（低使用；0 字面量重载风险），但文档化 `insert(0, 'x')`/`insert(0, 0, 'x')` 的误命中 | 一个按字节原语统一 String/C 串/迭代器字符插入；区间相交判断比“ptr 是否在缓冲内”完整；扩容保留旧缓冲使自引用安全；放弃 fill 重载保持接口小，代价是 0 字面量调用需文档约束 |
| D22 | 字面量 `_s` | `inline namespace string_literals` 中提供 `inline String operator""_s(const char*, std::size_t)`，定义在头文件；按 n 个字符构造并保留内嵌 `'\0'`（n 不含字面量隐式结尾）；使用方 `using namespace stl::string_literals;`；与 `std::string_literals` 的 `s` 后缀不冲突；不能 `constexpr`（String 非 literal type）、不能 `noexcept`（长字面量分配） | 两参形式才匹配字符串字面量；长度保留内嵌 `'\0'`；inline namespace 便于选择性 using；inline 头文件定义避免 ODR |

## 4. 目标目录结构（第 1 课落地）

```
E:\Code\STL\                  ← 仓库根 = 课程容器
├── .git\
├── .gitignore  .gitattributes     ← git 治理（全库政策，留根）
├── .vscode\                # 调试与构建配置（第 2 课，需指路 stl/）
├── .clang-format  .editorconfig   # 第 3 课（全库政策，留根）
├── AGENTS.md  README.md          # 第 3 课（课程级说明，留根）
├── docs\teaching-plan.md         # 本文档
└── stl\                     ← ★ 完整独立的 CMake 工程（可整体搬走）
    ├── CMakeLists.txt      # 唯一构建脚本：project(stl) + 库 + tests + examples
    ├── CMakePresets.json   # 双端统一入口
    ├── include\stl\        # 对外头文件（version.hpp、string.hpp …）
    ├── src\                # 私有实现（string.cpp，M1 启用）
    ├── examples\           # 库的消费者（每容器一个演示）
    └── tests\              # 测谁就住谁家：测试 + 微型断言框架
```

## 5. 课程路线图（内嵌进度）

> 更新规则：每完成一课/里程碑，勾选并在末尾注日期。

### 阶段 A：工程从 0 到 1

- [x] 第 0 课 · 双端环境验证（2026-10-27）
- [x] 第 1 课 · 工程骨架：git init、目录、CMakeLists、CMakePresets、.gitignore / .gitattributes、hello world 双端构建；彩蛋：cl.exe 与 g++ 手工编译各一次（2026-10-27 双端验收通过）
- [x] 第 2 课 · 调试闭环：Windows cppvsdbg + WSL gdb 各实战一次，抓教师埋的 bug（2026-10-29 双端验收通过）
- [x] 第 3 课 · AI 规范落地：.clang-format、.editorconfig、AGENTS.md、README.md、提交规范（2026-10-29 验收通过；风格含 Stroustrup 大括号）

### 阶段 B：实现 String（M1 → M8，每里程碑走 §6 SOP）

| # | 主题 | 核心概念 | 完成 |
|---|---|---|---|
| M1 | 数据成员与生命周期 | char* + size + capacity、类不变量、构造/析构、RAII | [x] 2026-10-29 |
| M2 | 拷贝语义 | 深拷贝、自赋值安全、强异常保证（容量策略感知的赋值；因容量策略弃用 copy-and-swap）；ASan 亲见浅拷贝 double-free | [x] 2026-11-14 |
| M3 | 移动语义 | 移动构造/赋值、noexcept、被移后状态（空串，capacity 不保证）、std::move 真相 | [x] 2026-11-20 |
| M4 | 容量管理 | reserve、2 倍扩容、均摊 O(1)、shrink_to_fit、push_back(char) 增长入口、容量上限溢出防护 | [x] 2026-11-23 |
| M5 | 访问与修改 | operator[] vs at()、append / +=、自引用别名、内嵌 '\0' 语义、强异常保证 | [x] 2026-12-01 |
| M6 | 运算符与 I/O | compare、六个非成员关系运算符、按值 operator+、非成员 << / >>（无 friend、无 width/fill、输入强目标保证） | [x] 2026-12-02 |
| M7 | 迭代器 | raw pointer iterator/const_iterator、begin/end/cbegin/cend、rbegin/rend、data/front/back、pop_back、range-for/算法、失效规则 | [x] 2026-12-03 |
| M8 | 进阶（选） | SSO、异常安全等级、与 std::string 全面对照；带长度构造、内嵌 `'\0'`、`operator""_s`、erase/insert | [ ] |

> **M7 契约（2026-12-03 记）**：`iterator = char*`，`const_iterator = const char*`；`end == data() + size()`，不含结尾 `'\0'`；`rbegin/rend` 使用 `std::reverse_iterator`；`front/back/pop_back` 的前置条件是 `!empty()`，`data()` 空串仍有效；任何改变 size/capacity 的操作使迭代器/指针/引用失效。

> **M6 范围裁剪（2026-12-02 记）**：比较与 I/O 全部非成员、不用 friend；`operator<<` 只写字节，不实现 width/fill；`operator>>` 不实现 width，无 token 时目标不变（强于 std），读取失败不回滚流；`operator+` 按值接收左操作数并在成功路径返回局部对象。

> **M8 范围（2026-12-05 更新）**：
>
> 1. **SSO（小字符串优化）**：设计短串内嵌缓冲（union + char 数组），默认 `capacity`、move/swap、`data`/迭代器失效都要重新定义；M1–M7 的 heap-only 假设（默认 capacity=0、移动后指针、白盒指针断言）必须逐项重审。对标 std::string 的契约，不照抄其 15/22 等实现值。
> 2. **异常安全等级**：为构造/赋值/`append`/`insert`/`erase`/`reserve`/`shrink_to_fit`/`operator>>` 等逐个标注 no-throw / 强保证 / 基本保证；重点讨论 `insert` 分配失败、`erase`/`insert` 的移动顺序、自引用操作的回滚。
> 3. **带长度构造**：`String(const char* s, std::size_t n)`（按 n 个字符构造，允许内嵌 `'\0'`；前置 `s != nullptr`，`n == 0` 也不例外），以及 `String(std::size_t n, char ch)`（参数顺序对齐 std）；容量均为 `max(n, N)`；测试用 `size()` + `memcmp`，覆盖内嵌 `'\0'` 的构造、拷贝/移动、`reserve`/`shrink_to_fit`、`append` 与下标/迭代器访问。
> 4. **字面量构造**：`operator""_s(const char* s, std::size_t n)`，按长度构造并保留内嵌 `'\0'`；支持 `"abc"_s`、`"a\0b"_s`。实际放在 `namespace stl { inline namespace string_literals { ... } }`，使用方 `using namespace stl::string_literals;`；C++17 UDL，注意与 `std::string_literals` 的 `s` 后缀区分。
> 5. **erase**：`npos`；`erase(pos = 0, count = npos)`、`erase(const_iterator)`、`erase(const_iterator first, last)`；`pos > size` 抛 `std::out_of_range`；count 截断到剩余长度；不改变 capacity；`memmove` 搬尾部时包含结尾 `'\0'`；返回 `String&`/`iterator`；改变 size 使所有迭代器失效；`erase(0)`/`erase(0, 0)` 因裸指针迭代器二义，测试规避。
> 6. **insert**：`insert(pos, const String&)`、`insert(pos, const char*)`、`insert(pos, const char*, count)`、`iterator insert(const_iterator, char)`；前两者委托长度感知原语；`pos > size` 抛 `std::out_of_range`；自引用按“源区间与改写区间相交”处理；扩容走增长策略；强异常保证；不实现 `insert(pos, count, char)`，文档化 `insert(0, 'x')`/`insert(0, 0, 'x')` 的重载误命中。
> 7. **测试与对照**：覆盖 SSO/heap 边界、长短串、内嵌 `'\0'`、字面量、erase/insert 的边界/自引用/异常/容量交互；四套 preset + ASan；更新旧测试中依赖 heap-only 的指针断言。建议顺序：SSO 存储与 move/swap → 带长度/填充构造 → 字面量 `_s` → erase/insert → 异常安全与 std::string 对照。

> **M8 子阶段 1–3 进度（2026-12-09 记）**：子阶段 1（SSO 存储、copy/move/swap）、子阶段 2（带长度/填充构造）与子阶段 3（`_s`、erase、insert、自引用与长度感知插入）已落地；四套 preset + ASan 全绿。M8 整体仍未勾选（子阶段 4：总结、代码/测试结构复查与文档收尾）。

### 阶段 C：展望（另行规划）

Vector（placement new、显式析构、reallocate 移动而非拷贝、异常安全）→ List / 简易 HashTable / allocator。

## 6. 每课固定节奏（SOP）

1. 教师：本课目标 + 前置概念 + 2~3 道设计思考题；
2. 学员：口答思考题，教师纠偏；
3. 学员：按接口骨架实现（教师只给声明与注释，不给实现体）；
4. 学员：编译 + 跑测试，回报结果；
5. 教师：review，按 🔴错误 / 🟡建议 / 🔵风格 三级给意见；
6. 学员：修复 → commit（`feat:` / `test:` / `docs:` / `chore:`）。

## 7. 协作约定（师生 + 人机）

- **默认教师（AI）只说不动手**：一切命令、代码、配置以代码块交付，由学员执行；review 时仅只读查看。
- **例外**：纯模板性、手抄易错的配置文件（.clang-format、.vscode/、AGENTS.md 骨架等），经学员批准可由 AI 直接生成——本文档即经批准的首例。
- 学员随时可宣布"这个你来改"切换模式。

## 8. 给未来 AI 的备忘（AGENTS.md 种子）

- 本项目是**学习工程**：容器实现体（String / Vector 等）必须由学员完成，AI 不得代写任务范围内的实现。
- AI 可以：讲概念、出思考题、给接口骨架、review 代码、生成模板性配置（需批准）。
- 第 1 课建成后，验证入口统一为（**在 `stl/` 目录下**执行）：`cmake --preset win-msvc|linux-ninja` → `cmake --build --preset …` → `ctest`。

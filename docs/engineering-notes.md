# 通用工程笔记

> **最后更新** 2026-12-13
> **范围**：可复用的工程原则、工具链实践、测试/提交流程与检查清单。
> **不包含** String/Vector 的具体设计；容器设计见 [string-design.md](string-design.md) 等设计文档。
> **配套**：[AGENTS.md](../AGENTS.md)（协作与验收入口）、[teaching-plan.md](teaching-plan.md)（课程与进度）、[string-design.md](string-design.md)（String 契约与 D13–D22）。

---

# Part A · 工程实践

## A1. 构建入口与 CMakePresets

`CMakePresets.json`（version 3，要求 CMake ≥ 3.21）把生成器、架构、构建目录、Debug/Release 和 ASan 开关从命令行参数搬进版本化 JSON。命令行只出现 preset 名：

```bash
cmake --preset <configure>
cmake --build --preset <build>
ctest --preset <test>
```

职责分工：

| 文件 | 负责 |
|---|---|
| `CMakeLists.txt` | 目标、依赖、编译选项（`/W4`、`-fsanitize` 等） |
| `CMakePresets.json` | 生成器、架构、构建目录、`CMAKE_BUILD_TYPE`、缓存开关 |
| 命令行 | 只选 preset |

几个可复用机制：

- `inherits` + `hidden: true` 基座：公共配置只写一处，派生 preset 只写差异；
- `condition.hostSystemName`：按平台排除 preset，`cmake --list-presets` 只显示当前可用项；
- `binaryDir: ${sourceDir}/build/${presetName}`：每个 preset 独立构建目录，普通/ASan 互不污染；
- 多配置生成器（VS）用 build preset 的 `configuration` 选 Debug；单配置生成器（Ninja）由 `CMAKE_BUILD_TYPE` 决定；
- build/test preset 通过 `configurePreset` 绑定构建目录，`ctest --preset` 不需要再写 `--test-dir -C`；
- 个人覆盖放 `CMakeUserPresets.json`（gitignore），不污染团队共享配置。

命名规则：`<os>-<compiler>[-<generator>][-asan]`。编译器是主轴；生成器只在同一个
OS + 编译器存在多个生成器时入名（如 Windows 的 VS 与 Ninja）。Linux preset 显式设置
`CMAKE_CXX_COMPILER=g++`，Windows Ninja 显式 `cl`，不要依赖 PATH 的默认编译器。

工程习惯：新增构建配置时加 preset，而不是维护第二套命令；文档、CI、IDE 都消费同一份 preset。

## A2. 工具链与 ASan

- MSVC：`/W4 /permissive- /utf-8`；GCC：`-Wall -Wextra -Wpedantic`；
- ASan：MSVC `/fsanitize=address` + `/INCREMENTAL:NO`；GCC `-fsanitize=address -fno-omit-frame-pointer`（编译 + 链接）；
- Windows ASan 运行时 DLL 不在默认 PATH：在 VS 开发者命令提示符中运行，或把运行时目录加入 PATH，否则 `0xc0000135`；
- 能力矩阵：

| 检查 | MSVC ASan（Windows） | GCC/Clang ASan（Linux） |
|---|---|---|
| 堆越界、UAF、重复释放 | ✅ | ✅ |
| `new[]/delete[]` 不匹配 | ✅ | ✅ |
| 内存泄漏（LSan） | ❌ 不支持 | ✅ 默认开启 |

Linux ASan 是泄漏门禁；Windows 查泄漏用普通 Debug + `_CrtSetDbgFlag` 或 Application Verifier，不要与 ASan 混用。

## A3. VSCode 工作区（项目案例）

`.vscode/` 只提交三份共享配置：`settings.json`、`launch.json`、`extensions.json`；`c_cpp_properties.json`、`BROWSE.VC.DB*`、`build/`、`CMakeUserPresets.json` 全部忽略。

- `settings.json`：CMake 工程指到 `stl/`；CMake Tools 提供 IntelliSense；LF、保存格式化、末尾换行、去尾空格；
- `launch.json`：Windows `cppvsdbg` + MSVC 产物；WSL `cppdbg` + gdb；`program` 指向对应 preset 的产物；
- 调试器不负责构建：先 `cmake --build --preset ...`，再启动；
- 新增调试目标时复制配置，改 `name` 和 `program`，不要写死绝对路径。

## A4. 编码与格式化

- UTF-8 + LF（`.gitattributes` / `.editorconfig`）；
- 库/测试字符串字面量用 ASCII，中文只进注释；应用文案用 `u8` + 平台边界转换；
- `.clang-format`：Google 基线 + 4 空格 + 100 列 + 指针贴类型 + Stroustrup 大括号；
- 注释只写代码表达不了的约束（不变量、取舍原因），不复述代码；
- 文件/目录名 ASCII。

## A5. 测试纪律

- 先有测试或明确验收标准；测试入口统一；
- 不用 `<cassert>`（`NDEBUG` 会静默移除）；用可靠的断言框架或测试库；
- 按项目定义的验收矩阵执行（例如双端 Debug + 涉及内存改动时的 ASan）；
- 失败路径（溢出、分配失败、空对象）必须测试；
- 测试文件命名与目录约定保持统一。

## A6. 提交与分支

- 轻量 conventional commits：`feat:` / `fix:` / `test:` / `docs:` / `chore:` / `style:`；
- 纯格式化单独 `style:` 提交，与逻辑变更隔离；
- 每个 commit 必须可构建、测试全绿；
- 高风险实验开短命分支（`experiment/*`），完成即合并并删除。

## A7. ADR 与文档

- 非显然取舍写 ADR：背景、备选方案、结论、理由、日期；
- 决策保持单一来源；语义变更在依赖功能之前完成，并在同一个 commit 更新代码、测试、文档；
- 允许实现比标准更强的契约，前提是注释写清、测试钉死；
- 文档用链接引用 ADR，不复制决策表格，避免两处维护。

## A8. 远程仓库与首次推送

- 远程只是“名字 + URL + refs”；`origin` 是约定，不是特殊对象。
- 首次推送前审计：构建产物、密钥、大文件、绝对路径、作者邮箱；public 仓库的历史、fork、缓存都不可撤回。
- 空仓库首推：网页建库时不要初始化 README/.gitignore/license，避免 unrelated histories；若已初始化，删库重建比 `--force` 干净。
- 分支与 tag 是不同 ref：`git push origin main` 不推 tag；发布用 `git push origin vX.Y.Z`，不要 `--tags` 批量推。
- 发布用 annotated tag（tagger/日期/说明，可签名）；轻量 tag 只适合临时标记。
- SSH：公钥末尾 comment 不参与认证；GitHub 用邮箱关联 commit，不是用 key comment。
- 22 端口被重置时走 `ssh.github.com:443`；改 `~/.ssh/config` 前先核对 host key 指纹与 `github.com` 一致，不盲目 `accept-new`。
- 身份按仓库隔离：`git config --local user.name/email`；global 留给其他托管平台；邮箱不一致时优先在首推前重写历史。

## A9. GitHub Actions CI/CD

- 触发：`push`（main）+ `pull_request` + `workflow_call`；tag 发布单独 workflow，避免普通 push 误发布。
- 权限：workflow 默认 `contents: read`；只有发布 job 需要 `contents: write`；不需要 PAT 时用 `GITHUB_TOKEN`。
- 并发：按 ref 分组取消旧 run；发布设置 `cancel-in-progress: false`。
- 矩阵：OS × sanitizer；job `name` 固定为 `linux-debug` 等，直接作为 required checks。
- 复用：`release.yml` 用 `uses: ./.github/workflows/ci.yml`，发布前重跑完整矩阵，避免“tag 打错 commit”。
- 版本门禁：tag 去 `v` 后必须等于 `project(VERSION)`；`git archive <tag>` 生成源码包 + `SHA256SUMS`，用 `gh release create/upload --clobber` 保持幂等。
- 发布后验收：下载 tar.gz，与从同一 tag 重新 `git archive` 的 SHA256 对比；解压后跑一次构建/测试。
- 保护：Rulesets 管 main（PR + required checks + 禁删除/force push）与 tag（禁删除/移动）；bypass 留空。
- runner 事实：GitHub 托管 Windows 已无 VS2019 镜像，用 VS2022 + Ninja；Linux 用 ubuntu-22.04 对齐本地 g++ 11。
- 常见顺序错误：required checks 必须在 PR 上至少跑过一次才能选中；tag 必须打在包含 `release.yml` 的 commit 上。
- 第三方 action 先用主版本 tag（如 `@v4`、`@v1`），需要更强供应链保证时 pin 到 commit SHA。

---

# Part B · 通用工程原则

> 下文示例以 String 为素材；完整 String 设计见 [string-design.md](string-design.md)。

## B1. 所有权与生命周期

**原则**：每个资源只有一个主人；主人负责释放；构造失败不能泄漏；析构只释放、不抛。

**为什么**：异常会跳过手动清理路径；裸指针没有析构语义，默认拷贝/移动只是复制地址。

**示例**：堆缓冲由容器独占；析构按存储模式释放；构造函数先完成可能抛的操作，再让对象进入有效状态。

**迁移**：Vector 的缓冲由容器独占；元素生命周期与缓冲分离——扩容时 placement new、显式析构，不能对非 trivial 元素用 `memcpy`。

## B2. Rule of Five / Rule of Zero

**原则**：类需要自定义析构（或拷贝/移动）时，通常五个特殊成员都要考虑；成员全是 RAII 类型时一个都不写（Rule of Zero）。

**为什么**：声明析构或拷贝操作会抑制隐式移动；默认移动对裸指针是逐位复制，析构时 double-free。

**迁移**：Vector 同样要五件套；元素类型是否 `noexcept` 移动，会影响 Vector 扩容策略。

## B3. 值语义、值类别与 `std::move`

**原则**：左值走拷贝，右值走移动；`std::move(x)` 只是转成 `T&&` 的 cast，本身不搬运字节；真正的搬运发生在被选中的移动构造/赋值体内。

**为什么**：重载决议由静态类型和值类别决定；`const T&&` 不能绑定 `T&&`，会退回拷贝；赋值运算符的返回值是左值，链式赋值不会传播右值性。

**迁移**：函数参数按值接收 + `std::move` 转入成员；返回局部对象依赖复制省略/移动；不要对 `const` 对象用 `std::move` 期待移动。

## B4. 异常安全

**原则**：区分不抛（nothrow）、强保证（失败时对象不变）、基本保证（仍有效但内容可变）。强保证的通用模板：先获取新资源 → 用不抛操作填充 → 释放旧资源 → 更新状态。

**为什么**：先释放旧资源，后续分配失败就无法回滚；`noexcept` 函数内抛异常等于 `std::terminate`。

**迁移**：Vector 扩容时若元素移动可能抛，标准库改为拷贝以保住强保证；元素构造中途失败要销毁已构造元素并释放新缓冲。

## B5. 接口契约：单位、状态、`noexcept`

**原则**：公开 API 必须明确三件事——单位（长度/容量是否含结尾符）、状态契约（被移后、空对象、失败后）、异常规格（是否 `noexcept`）。

**为什么**：单位混用是 off-by-one 的温床；被移后状态若只写“有效”无法测试；`noexcept` 会影响标准库选择移动还是拷贝。

**迁移**：Vector 的 `capacity()` 是元素个数；被移后容器 valid but unspecified；元素移动构造的 `noexcept` 决定扩容搬迁方式。

## B6. 整数与边界：先判断、后计算

**原则**：所有尺寸算术在乘法/加法之前判断溢出；无符号回绕是“定义良好”的静默错误；容量类接口超限时抛 `std::length_error`。

**为什么**：回绕后再比较，比较的是错误的小数字；浮点参与尺寸计算会丢精度，越界转换是 UB。

**迁移**：Vector 用 `max_size()`/`difference_type`；任何 `size + n` 都要先确认上限。

## B7. 复杂度与均摊：几何增长

**原则**：按几何因子扩容，才能让 `push_back` 摊还 O(1)；每次 +1 会退化成 O(n) 单次、O(n²) 总拷贝。

**为什么**：2× 增长的总拷贝量 `1+2+4+…+n < 2n`；1.5× 约 3n；每次 +1 约 n²/2。

**迁移**：Vector 的增长因子（2×/1.5×）有同样的时间/空间/碎片取舍；生产库常用 1.5×。

## B8. 测试策略：契约 vs 白盒，正常 vs 失败

**原则**：契约测试验证用户可依赖的行为；白盒测试验证当前实现策略，必须标注、允许未来重构时改写。失败路径（溢出、分配失败、空对象）和正常路径同等重要。

**为什么**：把实现细节当契约，重构时会被自己的测试挡住；只测正常路径，异常安全就是一句空话。

**迁移**：Vector 的迭代器失效、元素搬移次数是白盒；元素内容、size、异常安全是契约。

## B9. 性能取舍：时间、空间、实现复杂度

**原则**：先正确和可测，再谈性能；性能取舍要写出代价（时间/空间/异常行为），不要只写“更快”。

**为什么**：移动语义、增长因子、SSO 都有反直觉的代价；不记录就会在下次重构时被“优化”回去。

**迁移**：Vector 的 `reserve`/增长因子、元素移动 vs 拷贝，都要用同一套取舍框架评估。

## B10. const 正确性：成员函数的 const 是接口契约

**原则**：成员函数末尾的 `const` 修饰 `this`，承诺“可在 const 对象上调用，且不提供修改对象的路径”。它与函数体是否写了成员赋值无关；返回可变引用的函数即使一行都不改成员，也不是逻辑 const。

**为什么**：`const` 是调用者可以依赖的接口属性，不是实现细节；const 访问器返回 `char&` 会让 const 对象被写穿。

**迁移**：Vector 的 `operator[]` / `at` / `front` / `back` / `begin` 都要成对提供 const 与非 const 版本；审查所有从 const 接口返回内部引用的地方。

## B11. 指针关系比较与来源：内置 `<` 不是地址全序

**原则**：内置 `<`、`<=`、`>`、`>=` 只有在两个指针指向同一数组（含 one-past-end）时才由下标顺序定义；指向不同对象时结果未指定。`==` / `!=` 可以比较任意指针，但关系运算不能当“地址大小”用。

**为什么**：别名检测经常要问“这个指针是否落在我的缓冲区内”。调用者可能传字面量、栈数组或另一块堆内存；直接用 `<` 与 `data()` 比较，标准不保证结果，优化器也可能利用这一点。

**做法**：

- 用 `std::less<const char*>` 或调整操作顺序消除检测；不要用 `std::less<>` 的透明版本（仍走内置 `<`）；
- 优先用“先分配新资源、最后释放旧资源”的顺序，让源指针是否在旧缓冲内都安全；
- 确认指针同属一个数组后，才能做指针减法取偏移。

**迁移**：Vector 的迭代器/指针归属判断、`insert`/`erase` 的自引用参数、allocator/内存池的地址排序，都不要假设“指针数值小就是先分配”。

## B12. 按值返回：返回局部对象本身，别返回引用表达式

**原则**：函数按值返回时，返回表达式的值类别决定复制还是移动。返回局部对象/参数本身（`return x;`）可走复制省略或隐式移动；返回 `T&` 表达式（如 `return x += y;`）是左值，会触发拷贝。

**为什么**：`operator+=` 的返回类型是 `T&`，表达式 `lhs += rhs` 是左值；写成 `lhs += rhs; return lhs;` 时，`lhs` 是函数参数，返回时按右值处理，通常只移动指针/容量。

**做法**：不要写 `return (lhs += rhs);`；不要对局部对象/参数画蛇添足 `return std::move(lhs);`，可能抑制复制省略。

**迁移**：工厂函数、运算符、辅助函数按值返回局部对象时，先完成修改再 `return local;`。

## B13. 抽象、复用与重构：先识别共同契约，再决定是否提取

**原则**：先找“相同功能”的重复：相同的前置条件、数据流和异常保证。重复出现两次以上、且未来可能一起变化时，提取 helper 或统一入口；只是为了少写几行、但抽象会引入额外状态或前置条件时，保留重复反而更清楚。

**为什么**：抽象的价值是让同一不变量只有一个实现点；代价是调用链、前置条件和可读性。过早抽象会绑死未来分叉的逻辑，过度重复会让修 bug 时改一处漏一处。

**判断标准**：重复的是“契约”还是“巧合”？契约相同 → 抽；只是代码形状相似 → 先保留。

**迁移**：Vector 的 `reallocate`/`insert`/`erase` 会有大量搬移逻辑；先识别共同不变量（元素生命周期、异常安全），再抽 helper。

---

# Part C · 检查清单与事故索引

## 开工检查清单

**通用/新类：**

- [ ] 不变量写下来了吗？每个函数边界都能恢复吗？
- [ ] 谁拥有、谁释放、异常时谁清理？（Rule of Five / Rule of Zero）
- [ ] 拷贝/移动是深拷贝/窃取，而不是逐位复制？
- [ ] 移动构造/移动赋值标 `noexcept` 了吗？声明和定义一致吗？
- [ ] 自赋值、自移动安全吗？守卫放在正确的函数里了吗？
- [ ] 赋值/扩容/收缩遵循“先分配后释放”的强保证模式了吗？
- [ ] 按值返回时，返回的是局部对象/参数本身，而不是返回 `T&` 表达式导致多一次拷贝？
- [ ] 相同功能是否抽成了 helper/统一入口？抽象是否服务不变量和可读性，而不是单纯为去重？
- [ ] 长度/容量单位统一吗？结尾符只在实现内部吗？
- [ ] 所有算术在溢出前判断了吗？超限抛 `length_error` 了吗？
- [ ] const 访问器是否只返回 `const` 引用？非 const 对象才暴露可写引用吗？
- [ ] 指针归属/别名判断是否避免了跨对象内置 `<`？能否用操作顺序消除检测？
- [ ] 析构、访问器、swap 是否 `noexcept`？有没有在 `noexcept` 里分配？
- [ ] 测试覆盖正常/边界/失败路径吗？契约断言与白盒断言分开了吗？
- [ ] 项目验收矩阵全绿、0 warning、内存检查无报告吗？
- [ ] ADR、设计文档、文件头注释同步更新了吗？

**容器实现（元素生命周期）：**

- [ ] 缓冲与元素生命周期分离（placement new / 显式析构）？
- [ ] 扩容用 `move_if_noexcept`，而不是 `memcpy`？
- [ ] `erase/insert` 的搬移用移动赋值，且知道无拷贝回退？
- [ ] 迭代器/指针失效规则写清了吗？
- [ ] `emplace_back` 参数转发、自引用插入（`v.insert(v.begin(), v[0])`）考虑了吗？
- [ ] 元素构造失败时的清理路径测了吗？

**CI / 发布：**

- [ ] workflow 权限最小化，只有发布 job 写仓库？
- [ ] job 名称稳定，四个 required checks 已配置？
- [ ] tag 与 `project(VERSION)` 一致，且打在绿色 main 上？
- [ ] Release 资产含源码包 + `SHA256SUMS`，解压后能离线构建？
- [ ] main/tag 保护与 bypass 策略明确，没有“临时绕过”留在配置里？

## 事故速查

| 症状 | 根因 | 预防 |
|---|---|---|
| double free | 默认拷贝/移动复制裸指针 | Rule of Five；手写移动；ASan |
| heap-buffer-overflow（读） | `memcpy` 长度用了新容量而非 `size+1` | 注释写清拷贝契约；ASan 验收矩阵 |
| 只在 Linux 报泄漏 | MSVC ASan 无 LSan | Linux ASan 门禁；Windows CRT 调试堆 |
| capacity 差 1 | 含/不含结尾符的口径混用 | 统一单位；缓冲 = capacity+1 |
| 静默的错误容量 | 无符号乘法先回绕再比较 | 先判断后计算；`length_error` |
| 自移动后对象为空 | 移动赋值缺守卫 | 守卫放在移动赋值入口 |
| 赋值后容量丢失 | 临时量触发移动赋值 | 明确值类别；容量策略测试 |
| 悬垂指针/迭代器 | 扩容后继续用旧地址 | 文档化失效规则；白盒测试注明 |
| 浮点容量误差 | 用 `float/double` 算尺寸 | 整数/有理数因子 |
| GitHub push `Connection reset ... port 22` | 22 端口被网络重置 | 走 `ssh.github.com:443`；先核对 host key 指纹 |
| `GH013: Repository rule violations` | Rulesets 拒绝直推 | 走 PR；检查 required checks / tag 保护 |
| required check 无法选择 | 该 check 尚未在 PR 上跑过 | 先让 CI 跑一次，再在规则集里勾选 |
| tag 不触发 Release | tag 不匹配 `v*`，或 tag 指向的 commit 无 `release.yml` | tag 打在含 workflow 的绿色 main 上 |
| Release 版本校验失败 | tag 与 `project(VERSION)` 不一致 | 改 tag 或版本，不绕过校验 |
| Windows ASan `0xc0000135` / D8016 | ASan DLL 不在 PATH / `/RTC1` 冲突 | VS 开发者环境；必要时 `/RTC-` |

String 专项事故与测试细节见 [string-design.md](string-design.md) 的 C9/C10。

---

# Part D · 参考

- [AGENTS.md](../AGENTS.md)：协作红线、构建入口、代码/测试纪律
- [teaching-plan.md](teaching-plan.md)：课程进度与 D1–D28 决策（附录 A）
- [string-design.md](string-design.md)：String 契约、实现模式、测试清单与 D13–D22
- [stl/README.md](../stl/README.md)：库门面与当前 API
- [stl/include/stl/string.hpp](../stl/include/stl/string.hpp)：String 公共契约的最终来源

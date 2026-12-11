# stl::String 设计文档

> **最后更新** 2026-12-11
> **范围**：`stl::String` 的公共契约、数据模型、实现取舍、测试与事故记录。
> **权威性**：公共 API 契约以 `stl/include/stl/string.hpp` 为准；本文解释“为什么这样设计”，并保存 D13–D22 决策。
> **配套**：通用工程原则见 [engineering-notes.md](engineering-notes.md)；课程进度见 [teaching-plan.md](teaching-plan.md)。

---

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
- 目标接管源的容量：移动后目标的 `capacity()` 等于移动前源的 `capacity()`；源自身的 `capacity()` 不保证；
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

`reserve` / `shrink_to_fit` / `push_back` 的内存操作走同一个私有入口：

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
| `insert(0,0,'x')` 误命中      | 移除 fill 后 `0→const char*`，第三参数 `'x'→count`                | 文档/测试避免 0 字面量；必要时再加 deleted 保护重载 |
| 自移动后对象被清空            | 移动赋值缺守卫；自移动时执行了清空源                              | 守卫放在移动赋值入口                               |
| 赋值后容量丢失                | 临时量触发了移动赋值                                              | 明确值类别；容量策略测试                           |
| 扩容后读到旧指针              | `c_str()`/迭代器失效                                              | 文档化失效规则；白盒测试注明                       |
| 自引用 append 扩容后源悬垂    | 先释放旧缓冲再拷追加段                                            | 融合式分配；扩容/不扩容两条路径都测；ASan          |
| 自引用赋值 `memcpy` 重叠      | `operator=(const char*)` 直接在自身缓冲上 `memcpy`                | 无扩容路径改 `memmove`；Linux ASan 报 `memcpy-param-overlap`，Windows ASan 不查，不能以 Windows 绿为准 |
| 内嵌 `'\0'` 被 C 串函数截断   | 用 `strlen`/`strcmp` 测量或比较整串内容                           | `size_` 是长度权威；String 与 C 串重载语义分开；`memcmp` |
| const 对象被写穿              | const 访问器返回 `char&`                                          | const 重载返回 `const char&`；`static_assert` 返回类型 |

## C10. String 测试清单

### C10.1 测试组织与契约（2026-12-11）

当前 String 测试由 `stl/tests/test_string_*.cpp` 的 Catch2 套件承载；`mini_test` 与旧 `test_string.cpp` 已删除。测试按关注点分三层：

| 层 | 标签 | 说明 |
|---|---|---|
| 契约 | `[contract]` | 用户可依赖的公开行为；不依赖指针身份、是否原地复用等实现策略 |
| 白盒 | `[white-box]`（常配 `[sso]` / `[capacity]`） | 当前实现策略：SSO 边界、capacity 策略、指针易主/稳定性 |
| 场景 | `[self-ref]` / `[embedded-null]` / `[exception]` / `[c-string]` | 自引用、内嵌 `'\0'`、失败路径、C 串语义等横切场景 |

样本层在 `stl/tests/support/string_samples.hpp`：样本只描述内容形态（空、短、长、内嵌 `'\0'`、全零），**SSO 边界不进通用样本**；白盒测试本地构造 `N-1/N/N+1/N+2`。

| API 组 | 契约 | 失败/异常 | 别名/内嵌 `'\0'` | 白盒观察 |
|---|---|---|---|---|
| 构造 | size/content/结尾 `'\0'`；C 串在首个 `'\0'` 截断；长度感知构造保留全部字节 | `length_error` / `bad_alloc` | 内嵌 `'\0'`；C 串 vs 长度感知 | 默认容量、`N/N+1` 边界 |
| 拷贝/移动/swap | 深拷贝；拷贝赋值容量复用策略；move 目标 capacity == 源 capacity；源被移后为空串、可复用；自操作 no-op | `bad_alloc`；move/swap `noexcept` | `std::vector<String>` 扩容；自引用 | 指针是否易主、是否原地、短内容堆串 |
| 容量 | `reserve` 精确/no-op；`shrink_to_fit` 目标容量；`push_back` 摊还 O(1) | `length_error`；失败对象不变 | 内嵌 `'\0'` 内容保持 | 指针稳定、扩容次数、SSO 边界 |
| 访问/追加 | `operator[]` 读 `pos<=size`；`at` 越界抛异常；`append/+=` 两种重载；返回引用 | `out_of_range`；`length_error` | 自追加/偏移自引用；C 串截断 vs String 全字节 | `reserve` 后指针稳定、SSO→heap |
| compare/plus/IO | 按 size+字节的字典序；`operator+` 保留字节；流按 size 输出/输入 | 流 failbit/eofbit/badbit；目标保持 | compare/plus 的内嵌 `'\0'`；输入把 `'\0'` 当普通字符 | 无（IO 类型用 `static_assert`） |
| erase/insert | 索引/迭代器重载；count 截断；erase 不改变 capacity；insert 内容正确 | `out_of_range` / `length_error`；失败对象不变 | 自插入前缀/跨点/尾部/整串；C 串截断 | 原地复用、扩容换缓冲、指针稳定 |

测试文件与关注点：

- `test_string_construction.cpp`：构造、字面量；
- `test_string_copy_move.cpp`：拷贝、移动、swap；
- `test_string_capacity.cpp`：容量、SSO、增长、容量策略矩阵；
- `test_string_access.cpp`：`operator[]` / `at`；
- `test_string_append.cpp`：`append` / `operator+=` / `operator+`；
- `test_string_compare.cpp`：`compare` 与关系运算符；
- `test_string_io.cpp`：流 I/O；
- `test_string_iterator.cpp`：迭代器、data/front/back、算法；
- `test_string_erase_insert.cpp`：erase / insert 与自引用。

CTest 用 `catch_discover_tests(... ADD_TAGS_AS_LABELS)` 把 tag 映射为 label；可按 `-L contract`、`-L white-box`、`-L self-ref` 等筛选。命令与原则见 `stl/README.md`。

### 覆盖清单

- 构造：默认（SSO，`capacity()==N`）、空串、短串、长串、任意 C 字符串（`nullptr` 是前置条件违反，不测）；SSO 边界 `N-1/N/N+1/N+2` 的构造/copy/move；
- 带长度/填充构造：`String(s,n)` 的 `n==0`（`s` 非空；`nullptr` 是前置违反，不测）、截断、`n==strlen`、源不以 `'\0'` 结尾、n 含源结尾 `'\0'`、内嵌/全 `'\0'`、`N-1/N/N+1/N+2`、长串；`String(n,ch)` 的 `n==0`、边界、逐字节、全 `'\0'`、拷贝构造；构造后同时断言 `size()`、`c_str()[size_]`、`memcmp`，填充构造尤其防“只填充没设 `size_`”；
- 字面量 / erase / insert：`_s` 的类型/空串/内嵌 `'\0'`/长字面量/与 std `s` 共存；erase 索引+迭代器、`count=0/1/剩余/npos`、`pos==size`、`out_of_range`、内嵌 `'\0'`、capacity 不变（指针稳定性由白盒测试覆盖）、结尾符；insert 的 String/C 串/指针+count/迭代器字符、`count=0`、SSO→heap、`reserve` 原地、自引用前缀/跨点/尾部/整串、C 串 `strlen` 与 String `size()` 的内嵌 `'\0'` 差异、`out_of_range`/`length_error`、失败不变；不要写 `erase(0)`、`erase(0,0)`、`insert(0,'x')`、`insert(0,0,'x')`；
- 拷贝：深拷贝、容量策略（本地/本地、堆/堆、短→长、长→短）、短内容堆串（`reserve` 后 size 仍小）的拷贝构造/赋值、自赋值、链式、空串；C 字符串指向自身缓冲的赋值；
- 移动：源 local/heap、短内容堆串、堆→堆、源为空、源可复用、自移动 no-op、链式移动、`std::vector<String>` 扩容；移动后源 `capacity()==N` 是实现值，不是契约；
- 容量：默认 `capacity()==N`；`reserve(n<=N)` no-op；`reserve(N+1)` 精确分配；`shrink_to_fit` 短串→N、长串→size、二次 no-op；`reserve(SIZE_MAX)` 抛 `length_error` 且对象不变；`push_back`/`append` 从 N→N+1 的 SSO/堆边界；
- 访问：`operator[]` / `at` 的 const/非 const 返回类型（`static_assert`）、读写、`pos == size_` 读 `'\0'`、`at` 越界抛 `out_of_range` 且对象不变；
- 追加：`append` / `operator+=` 的 `const char*` 与 `String` 重载、空串 no-op（size/content 不变；指针稳定性由白盒测试覆盖）、返回 `*this`、链式、`reserve` 后不扩容、自引用（`s.append(s)`、`s += s`、`s.append(s.c_str())`、`s.append(s.c_str()+k)`）、扩容/不扩容两条路径；SSO 下源可能指向 local 或 heap；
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

> 实现：`tests/test_string_append.cpp`；契约分层与标签见 C10.1。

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

> 实现：`tests/test_string_erase_insert.cpp`；契约分层与标签见 C10.1。

- `npos` 用 `static_assert` 钉住；字面量测类型、空串、内嵌 `'\0'`、长字面量、与 std 后缀共存。
- erase 每个真正删除字符的路径都要检查 `c_str()[size()] == '\0'`；这是本次实现最初漏掉 `+1` 时唯一暴露问题的断言。
- insert 自引用至少覆盖：整串、末尾、前缀、正好结束于插入点、跨插入点、尾部源、C 串内嵌 `'\0'`、长串扩容；扩容/原地两条路径都测。
- 避免 UB 调用：`erase(0)`、`erase(0,0)`、`erase(end())`、`insert(0,'x')`、`insert(0,0,'x')` 不写进测试。

### 原 String 设计中的原则映射

工程原则到 String 的速查（原 `engineering-notes.md` 速查矩阵）：

| 通用原则            | 在 String 中的落点                           |
| ------------------- | -------------------------------------------- |
| 所有权唯一、RAII    | `heap_buf_` 独占堆缓冲；local 不释放；析构按模式释放 |
| Rule of Five / Zero | 析构 + 拷贝 + 移动全部手写                   |
| 抽象、复用与重构    | `assign_from` 统一构造/赋值；insert/erase 委托原语；move 保留少量重复 |
| 值语义与值类别      | 左值拷贝、右值移动；`std::move` 只是 cast    |
| 按值返回与值类别    | `operator+` 先 `lhs += rhs` 再 `return lhs;` |
| 异常安全强保证      | 先分配后释放；失败不改对象                   |
| 接口契约            | capacity 以字符计、默认 N、被移后为空、自移动 no-op |
| 构造契约            | 长度构造按 n 字节、允许内嵌 `'\0'`；填充构造 count-first；`n==0` 仍要求源非空 |
| 整数与边界          | `kMaxCapacity`、先判断后计算、`length_error` |
| const 正确性        | const 重载返回 `const char&`，非 const 返回 `char&` |
| 指针比较与来源      | 别名检测用 `std::less<const char*>`，不用内置 `<`；优先用释放顺序消除检测 |
| 迭代器与半开区间    | `iterator = char*`；`end == data + size`；修改 size/capacity 即失效 |
| 修改与别名          | erase 搬尾部含 `'\0'`；insert 源区间与改写区间相交时先存临时 |
| 复杂度与均摊        | 2× 几何增长，总拷贝 < 2N                     |
| 测试策略            | 契约断言 vs 白盒断言；失败路径               |
| 工程规范            | presets、四套构建、提交类型、ADR             |

## C14. ADR 附录：D13–D22

| # | 议题 | 结论 | 一句话理由 |
|---|---|---|---|
| D13 | 拷贝赋值策略 | 不用 copy-and-swap：容量足够则复用缓冲区，不足则按 `other.size()` 先分配后释放，自赋值显式检查 | swap 会交换 capacity，违背“保留更大容量”策略；先分配后释放同样达成强异常保证；按 size 分配避免继承源的空闲容量 |
| D14 | 移动语义与被移后状态 | 契约：被移后为空串（`size()==0`、`c_str()` 可用、可析构、可赋值；自移动赋值 no-op）；`capacity()` 不保证。实现：SSO 下源 local → `memcpy`，源 heap → 窃取指针；移动赋值先释放目标旧堆缓冲；两者零分配、`noexcept`；被移后源 `capacity` 回到 `kLocalCapacity`（实现值，不是契约）。D13 仍只针对拷贝赋值 | SSO 的 local 缓冲不能零成本窃取，按四象限直接分派最直观 |
| D15 | 容量口径与增长策略 | `capacity()` 返回可容纳字符数（不含 `'\0'`），缓冲字节数 = `capacity()+1`；`size() <= capacity()`；默认容量为 `kLocalCapacity`（15，SSO）；`reserve(n)` 只在 `n > capacity()` 时精确分配，`n <= capacity()` 为 no-op；`push_back`/`append` 增长按 `max(2×capacity, size+n)`；`shrink_to_fit` 在 `size <= kLocalCapacity` 时迁移到 local（`capacity=N`），否则堆容量收缩到 `size`；均先分配后释放，强异常保证；容量上限 `kMaxCapacity = SIZE_MAX-1`，超限抛 `std::length_error` | 让 `'\0'` 成为实现细节；SSO 下最小物理容量是 N，`shrink_to_fit` 不能承诺 `capacity == size`；2× 增长仍均摊 O(1) |
| D16 | 自引用追加策略 | `append` 扩容采用融合式分配：先分配新缓冲，写完前缀与追加段后才释放旧缓冲；`append(const String&)` 按 `size_` 保留内嵌 `'\0'`，`append(const char*)` 按 C 串语义；不做指针归属检测 | 别名安全由释放顺序保证，避免跨对象指针比较和偏移重算；代价是 append 扩容路径不能复用 `reallocate` |
| D17 | SSO 存储与模式判别 | `union { char* heap_buf_; char local_buf_[kLocalCapacity+1]; }` + `size_` + `capacity_`；`kLocalCapacity=15`（x64 下 union 16 字节，`sizeof(String)==32`）；`capacity_==N` 时 local 活跃，`>N` 时 heap 活跃；堆容量永远 `>N`；默认构造为空 SSO 串；依赖 trivial union + capacity 判别，不读取非活跃成员 | 短串零堆分配；用已有 capacity 字段作判别，不增加 flag；15 由 16 字节内嵌缓冲布局决定，不照抄 std 实现值 |
| D18 | SSO 下的拷贝、赋值与交换 | 拷贝构造按 size 最小分配（`size<=N` → local cap N，否则 heap cap=size，不继承源空闲容量）；拷贝赋值容量足够复用，否则按 `other.size()` 分配；`assign_from(src,n)` 统一构造/赋值路径，C 串自引用赋值用 `memmove`；`swap` 交换内容/size/capacity，自交换 no-op；移动/交换使所有迭代器、指针、引用失效 | 容量是资源不是值；SSO 的最小容量是 `max(size,N)`；`swap` 容量交换作为契约，便于复用和测试；`memmove` 处理重叠赋值，避免 UB |
| D19 | 带长度构造与填充构造 | `String(const char* s, std::size_t n)`：前置 `s != nullptr` 且 `[s, s+n)` 有效（`n == 0` 时 `s` 仍须非空）；按恰好 n 个字符拷贝，允许内嵌 `'\0'`，不要求以 `'\0'` 结尾；`n == 0` 构造空串；容量 `max(n, kLocalCapacity)`；超 `kMaxCapacity` 抛 `std::length_error`。`String(std::size_t n, char ch)`：构造 n 个 ch，参数顺序对齐 `std::basic_string(size_type, charT)`，容量同上；`n == 0` 为空串。两者超 `kMaxCapacity` 均抛 `std::length_error`，分配失败抛 `std::bad_alloc`，构造失败不泄漏。现有 C 串/拷贝构造保持独立；长度构造复用 `assign_from`，填充构造复用 `reserve` + 填充 | 长度构造是 C 串/拷贝构造的自然泛化；填充构造补齐 std 初始化形态；按构造最小容量与 D18 一致；参数顺序跟 std，避免自创 API |
| D20 | `npos` 与 `erase` | 引入 `npos`；`erase(pos = 0, count = npos)`、`erase(const_iterator)`、`erase(const_iterator first, last)`；`pos > size()` 抛 `std::out_of_range`；`count` 截断到剩余长度；`pos == size()`/`count == 0` no-op；迭代器重载前置有效范围，无效是 UB，返回被删区间之后的位置；不分配、`capacity` 不变，`memmove` 搬尾部时必须包含结尾 `'\0'`（长度 `size - pos - count + 1`）；改变 size 使所有迭代器/指针/引用失效；裸指针迭代器使 `erase(0)`/`erase(0, 0)` 与迭代器重载二义，文档化并在测试中规避 | 与 std 语义对齐；erase 不分配，保留 capacity；结尾符是硬不变量；裸指针二义是 `iterator = char*` 的已知代价 |
| D21 | `insert` 与自引用 | 公开 `insert(pos, const String&)`、`insert(pos, const char*)`、`insert(pos, const char* ptr, count)`、`iterator insert(const_iterator, char)`；前两者委托长度感知原语（C 串用 `strlen`，String 用 `size()`）；`pos > size()` 抛 `out_of_range`；`count == 0` no-op；`size + count` 超限抛 `length_error`；原地路径按“源区间 `[ptr, ptr+count)` 与改写区间 `[data()+pos, data()+new_size]` 相交”判断，命中先构造临时 `String`；前缀源结束于 `pos` 前可免临时；扩容路径先分配新缓冲，prefix + 源 + suffix 写完再释放旧缓冲；容量按 `max(2×capacity, new_size)`；强异常保证。不实现 `insert(pos, count, char)`（低使用；0 字面量重载风险），但文档化 `insert(0, 'x')`/`insert(0, 0, 'x')` 的误命中 | 一个按字节原语统一 String/C 串/迭代器字符插入；区间相交判断比“ptr 是否在缓冲内”完整；扩容保留旧缓冲使自引用安全；放弃 fill 重载保持接口小，代价是 0 字面量调用需文档约束 |
| D22 | 字面量 `_s` | `inline namespace string_literals` 中提供 `inline String operator""_s(const char*, std::size_t)`，定义在头文件；按 n 个字符构造并保留内嵌 `'\0'`（n 不含字面量隐式结尾）；使用方 `using namespace stl::string_literals;`；与 `std::string_literals` 的 `s` 后缀不冲突；不能 `constexpr`（String 非 literal type）、不能 `noexcept`（长字面量分配） | 两参形式才匹配字符串字面量；长度保留内嵌 `'\0'`；inline namespace 便于选择性 using；inline 头文件定义避免 ODR |

## C15. I/O 设计（M6）

- `operator<<` 只写字节：写出恰好 `size()` 个字符，不写结尾 `'\0'`，内嵌 `'\0'` 原样输出；不支持 width/fill；写失败由流状态表示。
- `operator>>` 用 `istream::sentry` 跳过前导空白并检查流状态；循环 `peek`/`get` 读到空白或 EOF；空白分隔符不消费，保证 `is >> a >> b` 正确。
- 目标强保证：先读入临时 `String tmp`，只在成功（有 token 且未 fail/bad）时 `swap` 到目标；无 token 置 `failbit`，目标不变；分配失败/badbit 时目标不变，流可能已消费字符，不回滚。
- 内嵌 `'\0'` 按普通字符处理；不支持 width，避免引入格式化提取的额外语义。
- 测试使用 `std::stringstream` 作为流缓冲，不把 `std::string` 当作 String 的替身。

## C16. 迁移到 Vector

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

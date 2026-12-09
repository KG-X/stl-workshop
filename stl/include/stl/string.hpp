#pragma once

#include <cstddef>
#include <iosfwd>
#include <iterator>  // std::reverse_iterator

namespace stl {

// 手写 STL 风格字符串
//
// 单位：size()/capacity() 均为字符数，不含结尾 '\0'；data()/c_str() 始终以 '\0' 结尾。
// 内容可包含内嵌 '\0'；C-String 接口按第一个 '\0' 截断。
//
// 失效：任何改变 size()/capacity() 的操作，以及 swap/移动，都会使迭代器、指针、引用失效；
//       reserve(n <= capacity()) 和 [0, size()) 内的 data() 写入不失效。
//
// 异常：对 String 对象本身，可能分配的操作失败时提供强异常保证；涉及流的函数按各自契约。
//       move/swap/析构/默认构造为 noexcept。
//
// 容量策略：非移动构造只分配容纳内容所需的最小容量；拷贝赋值在目标容量足够时复用，不主动收缩。
//
class String {
public:
    // 构造空串
    String() noexcept;

    // 从 C-String 构造字符串
    // 前置：str != nullptr。
    // 范围：[str, '\0')
    // 异常：可能抛 std::bad_alloc
    String(const char* str);

    // 从字符数组构造：拷贝 n 个字符，允许内嵌 '\0'，不要求以 '\0' 结尾
    // 前置：ptr != nullptr（含 n == 0 情况）；[ptr, ptr + n) 是有效可读范围
    // 异常：n 超过允许上限抛 std::length_error；分配失败抛 std::bad_alloc
    String(const char* ptr, std::size_t n);

    // 构造内容为 n 个 ch 的 String（注意参数顺序）
    // 异常：n 超过允许上限抛 std::length_error；分配失败抛 std::bad_alloc
    String(std::size_t n, char ch);

    ~String() noexcept;

    // 拷贝构造
    // 异常：可能抛 std::bad_alloc。
    String(const String& other);

    // 拷贝赋值
    // 策略：容量足够时复用，否则按 other.size() 分配
    // 异常：强异常保证
    // 自拷贝赋值为 no-op
    String& operator=(const String& other);

    // 从 C-String 赋值
    // 前置：str != nullptr。
    // 范围：[str, '\0')
    // 策略：容量足够时复用，否则按 C-String 长度分配
    // 异常：强异常保证
    String& operator=(const char* str);

    // 移动
    // 移动后源对象为空串，可复用；capacity() 不保证
    // 自移动赋值为 no-op
    String(String&& other) noexcept;
    String& operator=(String&& other) noexcept;

    // 无效位置/长度
    static constexpr auto npos{static_cast<std::size_t>(-1)};

    // 内容长度
    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] bool empty() const noexcept;

    // 可容纳字符数（不含 '\0'）；始终 >= size()
    [[nodiscard]] std::size_t capacity() const noexcept;

    // 扩容
    // 策略：n <= capacity() 时 no-op，否则 capacity() == n（精确分配）
    // 异常：超出实现上限抛 std::length_error；强异常保证
    void reserve(std::size_t n);

    // 尽量释放未使用的容量
    void shrink_to_fit();

    // 返回 C-String 指针
    // 始终返回非空、以 '\0' 结尾的缓冲；data()[size()] == '\0'。
    // 仅 [0, size()) 可写；禁止写 data()[size()]
    [[nodiscard]] const char* c_str() const noexcept;
    [[nodiscard]] char* data() noexcept;
    [[nodiscard]] const char* data() const noexcept;

    // 交换两个字符串
    // 包括：内容、size、capacity
    // 注意：自交换 no-op
    void swap(String& other) noexcept;

    // 访问
    // operator[] 不做边界检查
    // 说明：可读 pos <= size_，可写 pos < size_，写 pos == size_ 或 pos > size_ 属 UB
    [[nodiscard]] char& operator[](std::size_t pos);
    [[nodiscard]] const char& operator[](std::size_t pos) const;

    // at 做检查边界
    // 说明：pos >= size_ 抛 std::out_of_range
    [[nodiscard]] char& at(std::size_t pos);
    [[nodiscard]] const char& at(std::size_t pos) const;

    // 拼接
    // 说明：当字符串长度超出系统允许的最大长度时将抛 std::length_error（目前无法测试该异常）;
    //      当内存分配失败时抛 std::bad_alloc;
    //      强异常保证，失败时对象不变。
    String& append(const char* str);  // [str, '\0')，str != nullptr
    String& append(const String& other);

    String& operator+=(const char* str) { return append(str); }
    String& operator+=(const String& other) { return append(other); }

    // 后部追加/弹出
    void push_back(char ch);
    void pop_back() noexcept;  // 前置条件：!empty()，否则UB

    // 三路字典序比较
    // 返回值：*this 小于 other 返回 < 0，相等返回 0，大于返回 > 0。
    [[nodiscard]] int compare(const String& other) const noexcept;

    // 基本类型定义
    using value_type = char;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference = char&;
    using const_reference = const char&;
    using pointer = char*;
    using const_pointer = const char*;

    // 迭代器类型定义
    using iterator = char*;
    using const_iterator = const char*;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    // 正向迭代器：[begin, end)
    // end == data() + size()，指向最后一个字符的后一位，不是结尾 '\0'。
    // 空串时 begin() == end()；std::distance(begin(), end()) == size()。
    [[nodiscard]] iterator begin() noexcept;
    [[nodiscard]] const_iterator begin() const noexcept;
    [[nodiscard]] const_iterator cbegin() const noexcept;

    [[nodiscard]] iterator end() noexcept;
    [[nodiscard]] const_iterator end() const noexcept;
    [[nodiscard]] const_iterator cend() const noexcept;

    // 反向迭代器：*rbegin() 是最后一个字符，rend 是第一个字符之前的位置。
    // rbegin() == reverse_iterator(end())；rend() == reverse_iterator(begin())。
    // 空串时 rbegin() == rend()；不包含结尾 '\0'。
    [[nodiscard]] reverse_iterator rbegin() noexcept;
    [[nodiscard]] const_reverse_iterator rbegin() const noexcept;
    [[nodiscard]] const_reverse_iterator crbegin() const noexcept;

    [[nodiscard]] reverse_iterator rend() noexcept;
    [[nodiscard]] const_reverse_iterator rend() const noexcept;
    [[nodiscard]] const_reverse_iterator crend() const noexcept;

    // 访问首项/末项
    // 前置条件：!empty()；空串调用是 UB，不检查、不抛异常。
    // front() == *begin()；back() == *(end() - 1)，不包含结尾 '\0'。
    [[nodiscard]] char& front() noexcept;
    [[nodiscard]] const char& front() const noexcept;
    [[nodiscard]] char& back() noexcept;
    [[nodiscard]] const char& back() const noexcept;

    // ---- 删除 ----
    // 注意：裸指针迭代器使 erase(0) / erase(0, 0) 与迭代器重载二义；
    //       清空请用 erase() 或 erase(begin(), end())。

    // 删除 [offset, offset + count) 内容
    // 说明：offset > size() 抛 out_of_range；count 超过剩余长度时截断到末尾；
    //       offset == size() 或 count == 0 为 no-op；
    //       不改变 capacity；改变 size 时所有迭代器/指针/引用失效。
    String& erase(std::size_t offset = 0, std::size_t count = npos);

    // 删除迭代器位置处的元素
    // 前置：where 在 [begin(), end()) 内；
    // 返回：被删元素之后的位置
    iterator erase(const_iterator where);

    // 删除迭代器 [first, last) 区间中的元素
    // 前置：[first, last) 是 [begin(), end()] 内的有效范围；
    // 返回：原 last 位置
    iterator erase(const_iterator first, const_iterator last);

    // ---- 插入 ----

    // 在指定偏移处插入字符串
    // 备注：允许 s 指向本对象；按 size() 保留内嵌 '\0'
    // 异常：offset > size() 抛 out_of_range，长度超限抛 length_error，
    //      分配失败抛 bad_alloc；强异常保证
    String& insert(std::size_t offset, const String& s);

    // 在指定偏移处插入 C-String
    // 前置：str != nullptr
    // 备注：允许 str 指向本对象
    // 异常：offset > size() 抛 out_of_range，长度超限抛 length_error，
    //      分配失败抛 bad_alloc；强异常保证
    String& insert(std::size_t offset, const char* str);

    // 在指定偏移处插入指针指向的特定数目的数据
    // 前置：ptr != nullptr（含 count == 0 情况）；[ptr, ptr + count) 是有效可读范围
    // 备注：允许 ptr 指向本对象
    // 异常：offset > size() 抛 out_of_range，长度超限抛 length_error，
    //      分配失败抛 bad_alloc；强异常保证
    String& insert(std::size_t offset, const char* ptr, std::size_t count);

    // 在迭代器处插入指定字符
    // 前置：where 在 [begin(), end()] 内；
    // 返回：插入字符的迭代器位置
    // 注意：insert(0, 'x') 会命中本重载（0 是空指针常量），请写 insert(begin(), 'x')
    iterator insert(const_iterator where, char ch);

private:
    // 不变量：
    // - capacity_ == kLocalCapacity 时 local_buf_ 活跃；
    //   capacity_ > kLocalCapacity 时 heap_buf_ 活跃；
    // - 活跃缓冲至少有 capacity_ + 1 字节，且 data()[size_] == '\0'；
    // - size_ <= capacity_；堆串的 capacity_ 永远 > kLocalCapacity；
    // - 不读取非活跃 union 成员。

    static constexpr std::size_t kLocalCapacity = 15;

    [[nodiscard]] bool uses_local_buffer() const noexcept;

    // 从 const char* 赋值，允许内嵌 '\0'
    // 前置：src != nullptr
    // 范围：[src, src + n)
    // 允许 src 指向自身数据
    void assign_from(const char* src, std::size_t n);

    // 精确重分配缓冲 max(new_capacity, kLocalCapacity) + 1 字节
    // 拷贝 min(size(), max(new_capacity, kLocalCapacity)) 字节，并补 '\0'
    // 后置：capacity() == max(new_capacity, kLocalCapacity)
    // 异常：超上限抛 std::length_error；失败时对象不变
    void reallocate(std::size_t new_capacity);

    // 追加 [src, src + n)；src 可以指向本对象的活跃缓冲；
    // 超上限抛 std::length_error；强异常保证。
    void append_impl(const char* src, std::size_t n);

    // 检查输入位置偏移，超出 size() 抛 out_of_range
    void check_offset(std::size_t offset);

private:
    union {
        char* heap_buf_;                      // 堆缓冲
        char local_buf_[kLocalCapacity + 1];  // 本地缓冲
    };
    std::size_t size_;      // 字符数，不含 '\0'
    std::size_t capacity_;  // 可容纳字符数，不含 '\0'
};

// ---- 比较运算符 ----
// 全部非成员：让 "abc" == s 与 s == "abc" 都能通过隐式转换工作。
// 只提供 String/String 重载；C 字符串实参会构造临时 String（M6 接受这次分配）。
// String/String 比较不分配，可标 noexcept；字面量转换发生在进入函数前，可能抛。
[[nodiscard]] bool operator==(const String& lhs, const String& rhs) noexcept;

[[nodiscard]] inline bool operator!=(const String& lhs, const String& rhs) noexcept
{
    return !(lhs == rhs);
}

[[nodiscard]] inline bool operator<(const String& lhs, const String& rhs) noexcept
{
    return lhs.compare(rhs) < 0;
}

[[nodiscard]] inline bool operator<=(const String& lhs, const String& rhs) noexcept
{
    return lhs.compare(rhs) <= 0;
}

[[nodiscard]] inline bool operator>(const String& lhs, const String& rhs) noexcept
{
    return lhs.compare(rhs) > 0;
}

[[nodiscard]] inline bool operator>=(const String& lhs, const String& rhs) noexcept
{
    return lhs.compare(rhs) >= 0;
}

// ---- 拼接 ----
// 非成员；lhs 按值接收：左值复制、右值移动，a + b + c 链式时中间结果可移动。
// s + s 会复制 lhs，rhs 指向原对象，结果是内容翻倍，两个原对象不变。
// 只提供 String/String；C 字符串通过隐式转换（可能多一次临时分配）。
// 不标 noexcept：复制和 append 都可能分配；失败时原操作数不变（强保证）。
[[nodiscard]] String operator+(String lhs, const String& rhs);

// ---- 输出 ----
// 非成员，不 friend。
// M6 只写字节：写出恰好 size() 个字符，不写结尾 '\0'；内嵌 '\0' 原样输出。
// 不构造 ostream::sentry，不支持 width/fill 填充；写失败由 os.write 置流状态。
// 返回 os，支持 os << a << b；不标 noexcept。
std::ostream& operator<<(std::ostream& os, const String& s);

// ---- 输入 ----
// 非成员，不 friend。
// 用 istream::sentry 跳过前导空白并检查流状态；空白分隔符不消费，保证 is >> a >> b 正确。
// 先读入临时 String，成功后才替换目标：成功是覆盖，不是追加。
// 无 token：置 failbit，目标保持原值；读到字符后遇 EOF：置 eofbit，目标更新。
// 分配失败 / badbit：目标不变；流可能已消费字符，不回滚（强目标保证）。
// 内嵌 '\0' 是普通字符，不是空白；M6 不支持 width 限制。
// 返回 is，支持 is >> a >> b；不标 noexcept。
std::istream& operator>>(std::istream& is, String& s);

// ---- 字面量 ----
// 按字面量长度构造，保留内嵌 '\0'
// 使用：using namespace stl::string_literals;  auto s = "a\0b"_s;
inline namespace string_literals {
inline String operator""_s(const char* str, std::size_t n)
{
    return String(str, n);
}
}  // namespace string_literals

}  // namespace stl

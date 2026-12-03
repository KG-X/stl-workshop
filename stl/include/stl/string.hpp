#pragma once

#include <cstddef>
#include <iosfwd>
#include <iterator>  // std::reverse_iterator

namespace stl {

// 手写 STL 风格字符串
//
// 类不变量（任何时刻都成立，违反其一即为 bug）：
//   1. data_ != nullptr；缓冲字节数 == capacity_ + 1（至少 1 个字节）
//   2. data_[size_] == '\0'
//   3. size_ <= capacity_     // 满了（size == capacity）是合法状态
//   4. capacity_ 表示可容纳字符数（不含 '\0'），与 std::string 同口径
class String {
public:
    // 构造
    String();
    String(const char* str);  // [str, '\0')，str != nullptr

    // 析构
    ~String();

    // 拷贝
    String(const String& other);
    String& operator=(const String& other);
    String& operator=(const char* str);  // [str, '\0')，str != nullptr

    // 移动
    // 契约：移动后源对象变为空串
    // 空串：size()==0，capacity() 不保证，c_str() 可安全当 C 字符串，整个对象可复用
    // 自移动赋值为 no-op
    String(String&&) noexcept;  // 当前设计：含一次 1 字节分配，若 OOM 则 terminate
    String& operator=(String&&) noexcept;

    // 容量管理
    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] bool empty() const noexcept;
    [[nodiscard]] std::size_t capacity() const noexcept;  // 可容纳字符数（不含 '\0'）
    void reserve(std::size_t n);  // n 为字符数，n <= capacity_ 时为 no-op；否则精确分配
    void shrink_to_fit();         // capacity_ > size_ 时收缩到 capacity_ = size_

    // 原始缓冲
    // c_str() == data()，data()[size()] == '\0'。
    // 仅 [0, size()) 可写；写 data()[size()] 会破坏不变量，属 UB。
    [[nodiscard]] const char* c_str() const noexcept;
    [[nodiscard]] char* data() noexcept;
    [[nodiscard]] const char* data() const noexcept;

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

private:
    // 精确重分配：缓冲 new_capacity + 1 字节，拷贝 size_ + 1 字节（含 '\0'）；
    // 前置条件：new_capacity >= size_；
    // 异常等级：强异常保证，先分配后释放
    void reallocate(std::size_t new_capacity);

    // 把 [src, src + n) 追加到末尾，统一处理“容量足够/需扩容”两条路径
    void append_impl(const char* src, std::size_t n);

private:
    char* data_;            // 堆上数据（至少 1 byte）
    std::size_t size_;      // 字符串长度（不含 '\0'）
    std::size_t capacity_;  // 可容纳字符数（不含 '\0'）；缓冲字节数 = capacity_ + 1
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

}  // namespace stl

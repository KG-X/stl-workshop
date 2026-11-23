#pragma once

#include <cstddef>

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
    String(const char* s);  // 规定：s != nullptr

    // 析构
    ~String();

    // 拷贝
    String(const String& other);
    String& operator=(const String& other);
    String& operator=(const char* s);

    // 移动
    // 契约：移动后源对象变为空串
    // 空串：size()==0，capacity() 不保证，c_str() 可安全当 C 字符串，整个对象可复用
    // 自移动赋值为 no-op
    String(String&&) noexcept;  // 当前设计：含一次 1 字节分配，若 OOM 则 terminate
    String& operator=(String&&) noexcept;

    // 容量管理
    std::size_t size() const noexcept;
    bool empty() const noexcept;
    std::size_t capacity() const noexcept;  // 可容纳字符数（不含 '\0'）
    void reserve(std::size_t n);            // n 为字符数，n <= capacity_ 时为 no-op；否则精确分配
    void shrink_to_fit();                   // capacity_ > size_ 时收缩到 capacity_ = size_

    const char* c_str() const noexcept;

    void swap(String& other) noexcept;

    void push_back(char ch);

private:
    // 精确重分配：缓冲 new_capacity + 1 字节，拷贝 size_ + 1 字节（含 '\0'）；
    // 前置条件：new_capacity >= size_；
    // 异常等级：强异常保证，先分配后释放
    void reallocate(std::size_t new_capacity);

    // 保证 capacity_ >= target_size；不足时按增长策略扩容
    void ensure_capacity(std::size_t target_size);

private:
    char* data_;            // 堆上数据（至少 1 byte）
    std::size_t size_;      // 字符串长度（不含 '\0'）
    std::size_t capacity_;  // 可容纳字符数（不含 '\0'）；缓冲字节数 = capacity_ + 1
};

}  // namespace stl

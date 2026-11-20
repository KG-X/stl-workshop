#pragma once

#include <cstddef>

namespace stl {

// 手写 STL 风格字符串（M3 移动语义）
//
// 类不变量（任何时刻都成立，违反其一即为 bug）：
//   1. data_ != nullptr，且至少可容纳 1 个字节
//   2. data_[size_] == '\0'
//   3. size_ < capacity_      // 容量必须给 '\0' 留位
//   4. capacity_ >= 1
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
    std::size_t capacity() const noexcept;

    const char* c_str() const noexcept;

    void swap(String& other) noexcept;

private:
    char* data_;            // 堆上数据（至少 1 byte）
    std::size_t size_;      // 字符串长度（不含 '\0'）
    std::size_t capacity_;  // 缓冲区总字节数（含 '\0'）
};

}  // namespace stl

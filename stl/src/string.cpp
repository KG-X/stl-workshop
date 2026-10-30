#include <stl/string.hpp>

#include <cstring>
#include <stdexcept>

namespace stl {

String::String() : data_(new char[1]{'\0'}), size_(0), capacity_(1) {}

String::String(const char* s)
{
    std::size_t size = std::strlen(s);
    std::size_t capacity = size + 1;

    // 分配内存
    data_ = new char[capacity];

    // 拷贝字符串（不含末尾'\0'）
    std::memcpy(data_, s, size);

    // 补末尾'\0'
    data_[size] = '\0';

    // 更新容量
    size_ = size;
    capacity_ = capacity;
}

String::~String()
{
    delete[] data_;
}

std::size_t String::size() const noexcept
{
    return size_;
}

bool String::empty() const noexcept
{
    return size_ == 0;
}

std::size_t String::capacity() const noexcept
{
    return capacity_;
}

const char* String::c_str() const noexcept
{
    return data_;
}

}  // namespace stl

#include <stl/string.hpp>

#include <algorithm>
#include <cstring>
#include <limits>
#include <locale>
#include <stdexcept>

#include <istream>
#include <ostream>

namespace stl {

// 缓冲区字节数 = capacity_ + 1 <= SIZE_MAX，则 capacity_ 最多到 SIZE_MAX - 1
static constexpr std::size_t kMaxCapacity = std::numeric_limits<std::size_t>::max() - 1;

static inline std::size_t grow_capacity(std::size_t old_capacity)
{
    if (old_capacity <= kMaxCapacity - old_capacity)  // 判断 old_capacity * 2 <= kMaxCapacity
        return old_capacity * 2;
    else
        return kMaxCapacity;
}

String::String() : data_(new char[1]{'\0'}), size_(0), capacity_(0) {}

String::String(const char* str)
{
    std::size_t size = std::strlen(str);
    std::size_t capacity = size;  // 可容纳字符数（不含 '\0'）

    // 分配内存（可能抛 bad_alloc）：缓冲字节数 = capacity + 1
    data_ = new char[capacity + 1];

    // 拷贝字符串（不含末尾'\0'）
    std::memcpy(data_, str, size);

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

String::String(const String& other)
{
    std::size_t new_size = other.size_;
    std::size_t new_capacity = other.capacity_;

    data_ = new char[new_capacity + 1];  // 缓冲字节数 = 可容纳字符数 + 1

    std::memcpy(data_, other.data_, new_size + 1);

    size_ = new_size;
    capacity_ = new_capacity;
}

String& String::operator=(const String& other)
{
    if (this == &other)
        return *this;

    std::size_t new_size = other.size_;
    std::size_t new_capacity = other.capacity_;

    if (capacity_ < new_capacity) {  // 容量不足，需重新分配
        char* tmp_data =
            new char[new_capacity + 1];  // 可能抛 bad_alloc，此时保证不先修改 this->data_
        delete[] data_;
        data_ = tmp_data;
    }
    else {  // 容量足够，复用
        new_capacity = capacity_;
    }

    std::memcpy(data_, other.data_, new_size + 1);

    size_ = new_size;
    capacity_ = new_capacity;

    return *this;
}

String& String::operator=(const char* str)
{
    String tmp{str};
    *this = tmp;  // 调用拷贝赋值，按照容量感知策略进行内存分配

    return *this;
}

String::String(String&& other) noexcept : String()
{
    this->swap(other);
}

String& String::operator=(String&& other) noexcept
{
    if (this == &other)
        return *this;

    this->swap(other);

    other.size_ = 0;
    other.data_[0] = '\0';

    return *this;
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

void String::reserve(std::size_t n)
{
    if (n > capacity_)
        reallocate(n);
}

void String::shrink_to_fit()
{
    if (capacity_ > size_)
        reallocate(size_);
}

const char* String::c_str() const noexcept
{
    return data_;
}

char* String::data() noexcept
{
    return data_;
}

const char* String::data() const noexcept
{
    return data_;
}

void String::swap(String& other) noexcept
{
    // 注：自交换天然安全，无需守卫

    char* tmp_data = this->data_;
    std::size_t tmp_size = this->size_;
    std::size_t tmp_capacity = this->capacity_;

    this->data_ = other.data_;
    this->size_ = other.size_;
    this->capacity_ = other.capacity_;

    other.data_ = tmp_data;
    other.size_ = tmp_size;
    other.capacity_ = tmp_capacity;
}

char& String::operator[](std::size_t pos)
{
    return data_[pos];
}

const char& String::operator[](std::size_t pos) const
{
    return data_[pos];
}

char& String::at(std::size_t pos)
{
    if (pos < size_)
        return data_[pos];
    throw std::out_of_range("pos >= size_");
}

const char& String::at(std::size_t pos) const
{
    if (pos < size_)
        return data_[pos];
    throw std::out_of_range("pos >= size_");
}

String& String::append(const char* str)
{
    append_impl(str, std::strlen(str));
    return *this;
}

String& String::append(const String& other)
{
    append_impl(other.data_, other.size_);
    return *this;
}

void String::push_back(char ch)
{
    if (size_ >= kMaxCapacity)  // 防 size_ + 1 超限
        throw std::length_error("String capacity exceeds max size");

    if (size_ == capacity_)
        reallocate(std::max(grow_capacity(capacity_), size_ + 1));

    data_[size_] = ch;
    ++size_;
    data_[size_] = '\0';
}

void String::pop_back() noexcept
{
    --size_;
    data_[size_] = '\0';
}

int String::compare(const String& other) const noexcept
{
    // 比较前缀
    int res = memcmp(data_, other.data_, std::min(size_, other.size_));

    if (res != 0)
        return res;

    if (size_ < other.size_)
        return -1;
    else if (size_ == other.size_)
        return 0;
    else
        return 1;
}

String::iterator String::begin() noexcept
{
    return data_;
}

String::const_iterator String::begin() const noexcept
{
    return data_;
}

String::const_iterator String::cbegin() const noexcept
{
    return data_;
}

String::iterator String::end() noexcept
{
    return data_ + size_;
}

String::const_iterator String::end() const noexcept
{
    return data_ + size_;
}

String::const_iterator String::cend() const noexcept
{
    return data_ + size_;
}

String::reverse_iterator String::rbegin() noexcept
{
    return reverse_iterator(end());
}

String::const_reverse_iterator String::rbegin() const noexcept
{
    return const_reverse_iterator(end());
}

String::const_reverse_iterator String::crbegin() const noexcept
{
    return const_reverse_iterator(cend());
}

String::reverse_iterator String::rend() noexcept
{
    return reverse_iterator(begin());
}

String::const_reverse_iterator String::rend() const noexcept
{
    return const_reverse_iterator(begin());
}

String::const_reverse_iterator String::crend() const noexcept
{
    return const_reverse_iterator(cbegin());
}

char& String::front() noexcept
{
    return data_[0];
}

const char& String::front() const noexcept
{
    return data_[0];
}

char& String::back() noexcept
{
    return data_[size_ - 1];
}

const char& String::back() const noexcept
{
    return data_[size_ - 1];
}

void String::reallocate(std::size_t new_capacity)
{
    if (new_capacity > kMaxCapacity)
        throw std::length_error("String capacity exceeds max size");

    char* tmp_data = new char[new_capacity + 1];
    std::memcpy(tmp_data, data_, size_ + 1);
    delete[] data_;

    data_ = tmp_data;
    capacity_ = new_capacity;
}

void String::append_impl(const char* src, std::size_t n)
{
    if (n == 0)
        return;

    if (n > kMaxCapacity - size_)
        throw std::length_error("String capacity exceeds max size");

    std::size_t new_size = size_ + n;

    if (new_size <= capacity_) {  // 无需扩容
        // memcpy 安全性说明：合法自引用下，src + (n - 1) <= data_ + (size_ - 1)，
        // data_ + size_ 是 '\0'，从 data_ + size_ 写入不会与 [src, src + (n - 1)] 重合
        std::memcpy(data_ + size_, src, n);
        data_[new_size] = '\0';
        size_ = new_size;
    }
    else {  // 需要扩容
        std::size_t new_capacity = std::max(grow_capacity(capacity_), new_size);
        char* tmp_data = new char[new_capacity + 1];

        std::memcpy(tmp_data, data_, size_);
        std::memcpy(tmp_data + size_, src, n);
        tmp_data[new_size] = '\0';

        delete[] data_;

        data_ = tmp_data;
        size_ = new_size;
        capacity_ = new_capacity;
    }
}

bool operator==(const String& lhs, const String& rhs) noexcept
{
    if (lhs.size() != rhs.size())
        return false;

    return (std::memcmp(lhs.c_str(), rhs.c_str(), lhs.size()) == 0);
}

String operator+(String lhs, const String& rhs)
{
    lhs += rhs;
    return lhs;  // 返回右值，触发移动
}

std::ostream& operator<<(std::ostream& os, const String& s)
{
    return os.write(s.c_str(), static_cast<std::streamsize>(s.size()));
}

std::istream& operator>>(std::istream& is, String& s)
{
    // 1. 构造 std::istream::sentry；失败直接返回 is（目标不变）
    std::istream::sentry sentry(is);
    if (!sentry)
        return is;

    // 2. 准备空的临时字符串
    String tmp;

    // 3. 循环：peek 看下一个字符
    //    - EOF：退出
    //    - 空白：退出，且不消费这个分隔符
    //    - 非空白：get 取出，push_back 到 tmp
    for (;;) {
        std::char_traits<char>::int_type peek_res = is.peek();
        if (peek_res == std::char_traits<char>::eof()) {
            break;
        }
        // sentry 用的是流的 locale，这里也须保持一致
        else if (std::isspace(static_cast<char>(peek_res), is.getloc())) {
            break;
        }
        else {
            char c;
            is.get(c);
            if (is.fail())  // failbit 或 badbit：c 不可信，不 push
                break;
            tmp.push_back(c);
        }
    }

    // 4. 根据提取状态处理结果
    if (!is.bad()) {
        if (tmp.empty())                          // tmp.empty() 说明无 token
            is.setstate(std::ios_base::failbit);  // 规定要置 failbit
        else if (!is.fail())                      // !is.fail() 说明成功读取所有，否则是读一半失败
            s.swap(tmp);                          // 成功才替换
    }

    return is;
}

}  // namespace stl

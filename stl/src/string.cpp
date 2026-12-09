#include <stl/string.hpp>

#include <algorithm>
#include <cstring>
#include <functional>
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

String::String() noexcept : size_(0), capacity_(kLocalCapacity)
{
    local_buf_[0] = '\0';
}

String::String(const char* str) : String()
{
    assign_from(str, std::strlen(str));
}

String::String(const char* ptr, std::size_t n) : String()
{
    if (n > 0)
        assign_from(ptr, n);
}

String::String(std::size_t n, char ch) : String()
{
    if (n > 0) {
        reserve(n);
        char* ptr = data();
        std::memset(ptr, ch, n);
        ptr[n] = '\0';
        size_ = n;
    }
}

String::~String() noexcept
{
    if (!uses_local_buffer())
        delete[] heap_buf_;
}

String::String(const String& other) : String()
{
    assign_from(other.c_str(), other.size_);
}

String& String::operator=(const String& other)
{
    if (this != &other)
        assign_from(other.c_str(), other.size_);

    return *this;
}

String& String::operator=(const char* str)
{
    assign_from(str, std::strlen(str));
    return *this;
}

String::String(String&& other) noexcept
{
    if (other.uses_local_buffer())
        std::memcpy(local_buf_, other.local_buf_, other.size_ + 1);
    else
        heap_buf_ = other.heap_buf_;

    size_ = other.size_;
    capacity_ = other.capacity_;

    other.local_buf_[0] = '\0';
    other.size_ = 0;
    other.capacity_ = kLocalCapacity;
}

String& String::operator=(String&& other) noexcept
{
    if (this == &other)
        return *this;

    if (!uses_local_buffer())
        delete[] heap_buf_;

    if (other.uses_local_buffer())
        std::memcpy(local_buf_, other.local_buf_, other.size_ + 1);
    else
        heap_buf_ = other.heap_buf_;

    size_ = other.size_;
    capacity_ = other.capacity_;

    other.local_buf_[0] = '\0';
    other.size_ = 0;
    other.capacity_ = kLocalCapacity;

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
    if (uses_local_buffer())
        return local_buf_;
    else
        return heap_buf_;
}

char* String::data() noexcept
{
    if (uses_local_buffer())
        return local_buf_;
    else
        return heap_buf_;
}

const char* String::data() const noexcept
{
    if (uses_local_buffer())
        return local_buf_;
    else
        return heap_buf_;
}

void String::swap(String& other) noexcept
{
    if (this == &other)
        return;

    if (this->uses_local_buffer()) {
        // 情况1：this 本地缓冲，other 本地缓冲
        if (other.uses_local_buffer()) {
            char tmp_data[kLocalCapacity + 1];
            // this → 临时
            std::memcpy(tmp_data, this->local_buf_, this->size_ + 1);
            // other → this
            std::memcpy(this->local_buf_, other.local_buf_, other.size_ + 1);
            // 临时（this） → other
            std::memcpy(other.local_buf_, tmp_data, this->size_ + 1);
        }
        // 情况2：this 本地缓冲，other 堆缓冲
        else {
            // other → 临时
            char* tmp_heap = other.heap_buf_;
            // this → other
            std::memcpy(other.local_buf_, this->local_buf_, this->size_ + 1);
            // 临时（other） → this
            this->heap_buf_ = tmp_heap;
        }
    }
    else {
        // 情况3：this 堆缓冲，other 本地缓冲
        if (other.uses_local_buffer()) {
            // this → 临时
            char* tmp_heap = this->heap_buf_;
            // other → this
            std::memcpy(this->local_buf_, other.local_buf_, other.size_ + 1);
            // 临时（this） → other
            other.heap_buf_ = tmp_heap;
        }
        // 情况4：this 堆缓冲，other 堆缓冲
        else {
            char* tmp_heap = this->heap_buf_;
            this->heap_buf_ = other.heap_buf_;
            other.heap_buf_ = tmp_heap;
        }
    }

    std::size_t tmp_size = this->size_;
    std::size_t tmp_capacity = this->capacity_;

    this->size_ = other.size_;
    this->capacity_ = other.capacity_;

    other.size_ = tmp_size;
    other.capacity_ = tmp_capacity;
}

char& String::operator[](std::size_t pos)
{
    return data()[pos];
}

const char& String::operator[](std::size_t pos) const
{
    return data()[pos];
}

char& String::at(std::size_t pos)
{
    if (pos < size_)
        return data()[pos];
    throw std::out_of_range("pos >= size_");
}

const char& String::at(std::size_t pos) const
{
    if (pos < size_)
        return data()[pos];
    throw std::out_of_range("pos >= size_");
}

String& String::append(const char* str)
{
    append_impl(str, std::strlen(str));
    return *this;
}

String& String::append(const String& other)
{
    append_impl(other.data(), other.size_);
    return *this;
}

void String::push_back(char ch)
{
    if (size_ >= kMaxCapacity)  // 防 size_ + 1 超限
        throw std::length_error("String capacity exceeds max size");

    if (size_ >= capacity_)
        reallocate(std::max(grow_capacity(capacity_), size_ + 1));

    char* ptr = data();

    ptr[size_] = ch;
    ++size_;
    ptr[size_] = '\0';
}

void String::pop_back() noexcept
{
    --size_;
    data()[size_] = '\0';
}

int String::compare(const String& other) const noexcept
{
    // 比较前缀
    int res = memcmp(data(), other.data(), std::min(size_, other.size_));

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
    return data();
}

String::const_iterator String::begin() const noexcept
{
    return data();
}

String::const_iterator String::cbegin() const noexcept
{
    return data();
}

String::iterator String::end() noexcept
{
    return data() + size_;
}

String::const_iterator String::end() const noexcept
{
    return data() + size_;
}

String::const_iterator String::cend() const noexcept
{
    return data() + size_;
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
    return data()[0];
}

const char& String::front() const noexcept
{
    return data()[0];
}

char& String::back() noexcept
{
    return data()[size_ - 1];
}

const char& String::back() const noexcept
{
    return data()[size_ - 1];
}

String& String::erase(std::size_t offset /* = 0*/, std::size_t count /* = npos*/)
{
    check_offset(offset);

    count = std::min(size_ - offset, count);

    iterator first = data() + offset;
    std::memmove(first, first + count, size_ - offset - count + 1);

    size_ -= count;

    return *this;
}

String::iterator String::erase(const_iterator where)
{
    auto offset = static_cast<std::size_t>(where - data());
    erase(offset, 1);
    return data() + offset;
}

String::iterator String::erase(const_iterator first, const_iterator last)
{
    auto offset = static_cast<std::size_t>(first - data());
    auto count = static_cast<std::size_t>(last - first);
    erase(offset, count);
    return data() + offset;
}

String& String::insert(std::size_t offset, const String& s)
{
    return insert(offset, s.data(), s.size());
}

String& String::insert(std::size_t offset, const char* str)
{
    return insert(offset, str, std::strlen(str));
}

String& String::insert(std::size_t offset, const char* ptr, std::size_t count)
{
    check_offset(offset);

    if (count == 0)
        return *this;

    if (count > kMaxCapacity - size_)
        throw std::length_error("String capacity exceeds max size");

    std::size_t new_size = size_ + count;

    // 无需扩容
    if (count <= capacity_ - size_) {
        char* my_ptr = data();
        char* insert_ptr = my_ptr + offset;

        // 检查待插入数据是否与将改动的数据重叠（自引用）
        // 待插数据：[ptr, ptr + count)
        // 改动区间：[my_ptr + offset, my_ptr + new_size]
        std::less<const char*> less;
        bool no_overlaps = !less(insert_ptr, ptr + count) ||  // ptr + count <= my_ptr + offset
                           less(my_ptr + new_size, ptr);      // my_ptr + new_size < ptr

        // 非自引用
        if (no_overlaps) {
            std::memmove(insert_ptr + count, insert_ptr, size_ - offset + 1);  // 含原末尾 '\0'
            std::memcpy(insert_ptr, ptr, count);
        }
        // 自引用
        else {
            String tmp(ptr, count);  // 必须先构造临时对象，再移动数据
            std::memmove(insert_ptr + count, insert_ptr, size_ - offset + 1);  // 含原末尾 '\0'
            std::memcpy(insert_ptr, tmp.data(), count);
        }
    }
    // 需要扩容
    else {
        // 注：new 前不能改 capacity_，不能在此处先赋值
        std::size_t new_capacity = std::max(grow_capacity(capacity_), new_size);

        char* tmp_heap = new char[new_capacity + 1];

        char* origin_ptr = data();

        std::memcpy(tmp_heap, origin_ptr, offset);
        std::memcpy(tmp_heap + offset, ptr, count);
        std::memcpy(tmp_heap + offset + count, origin_ptr + offset,
                    size_ - offset + 1);  // 含原末尾 '\0'

        if (!uses_local_buffer())
            delete[] heap_buf_;

        heap_buf_ = tmp_heap;
        capacity_ = new_capacity;
    }

    size_ = new_size;

    return *this;
}

String::iterator String::insert(const_iterator where, char ch)
{
    auto offset = static_cast<std::size_t>(where - data());
    check_offset(offset);

    char tmp[1] = {ch};
    insert(offset, tmp, 1);

    return data() + offset;
}

bool String::uses_local_buffer() const noexcept
{
    return capacity_ == kLocalCapacity;
}

void String::assign_from(const char* src, std::size_t n)
{
    if (n > kMaxCapacity)
        throw std::length_error("String capacity exceeds max size");

    if (n <= capacity_) {
        char* ptr = data();
        std::memmove(ptr, src, n);  // 拷贝区域可能重叠
        ptr[n] = '\0';
    }
    else {  // n > capacity_ >= kLocalCapacity，要创建在堆缓冲
        char* tmp_heap = new char[n + 1];

        std::memcpy(tmp_heap, src, n);  // src 即使指向自身数据也是安全的
        tmp_heap[n] = '\0';

        if (!uses_local_buffer())
            delete[] heap_buf_;

        heap_buf_ = tmp_heap;
        capacity_ = n;
    }

    size_ = n;
}

void String::reallocate(std::size_t new_capacity)
{
    if (new_capacity > kMaxCapacity)
        throw std::length_error("String capacity exceeds max size");

    new_capacity = std::max(new_capacity, kLocalCapacity);

    if (new_capacity == capacity_)
        return;

    // 注：new 前不能改 size_，不能在此处先赋值
    std::size_t new_size = std::min(size_, new_capacity);

    if (new_capacity > kLocalCapacity) {
        char* tmp_heap = new char[new_capacity + 1];

        if (uses_local_buffer()) {
            std::memcpy(tmp_heap, local_buf_, new_size);
        }
        else {
            std::memcpy(tmp_heap, heap_buf_, new_size);
            delete[] heap_buf_;
        }

        tmp_heap[new_size] = '\0';

        heap_buf_ = tmp_heap;
    }
    // new_capacity == kLocalCapacity
    else {
        // 若原本使用 local_buf_，则 new_capacity == capacity_，已提前返回
        // 因此这里只可能是原本使用 heap_buf_
        char* ptr = heap_buf_;

        std::memcpy(local_buf_, ptr, new_size);
        local_buf_[new_size] = '\0';

        delete[] ptr;
    }

    size_ = new_size;
    capacity_ = new_capacity;
}

void String::append_impl(const char* src, std::size_t n)
{
    if (n == 0)
        return;

    if (n <= capacity_ - size_) {  // 无需扩容
        char* ptr = data();

        // memcpy 安全性说明：合法自引用下，src + (n - 1) <= data() + (size_ - 1)，
        // data() + size_ 是 '\0'，从 data() + size_ 写入不会与 [src, src + (n - 1)] 重合
        std::memcpy(ptr + size_, src, n);

        size_ += n;

        ptr[size_] = '\0';
    }
    else {  // 需要扩容
        if (n > kMaxCapacity - size_)
            throw std::length_error("String capacity exceeds max size");

        // 注：new 前不能改 size_、capacity_，不能在此处先赋值
        std::size_t new_size = size_ + n;
        std::size_t new_capacity = std::max(grow_capacity(capacity_), new_size);

        char* tmp_heap = new char[new_capacity + 1];

        std::memcpy(tmp_heap, data(), size_);
        std::memcpy(tmp_heap + size_, src, n);
        tmp_heap[new_size] = '\0';

        if (!uses_local_buffer())
            delete[] heap_buf_;

        heap_buf_ = tmp_heap;
        size_ = new_size;
        capacity_ = new_capacity;
    }
}

void String::check_offset(std::size_t offset)
{
    if (offset > size_)
        throw std::out_of_range("offset > size_");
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

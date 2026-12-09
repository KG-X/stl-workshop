// tests/test_string.cpp
// M1-M8：构造/析构、拷贝/移动、容量管理、访问/追加、比较/拼接、I/O、迭代器、SSO、带长度构造、字面量、erase/insert
#include <algorithm>
#include <cstddef>
#include <cstring>
#include <iterator>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include <stl/string.hpp>

#include "mini_test.hpp"

// 用于测试的字符串常量
constexpr char kShortRawStr[] = "hello";
constexpr unsigned kShortRawStrLength = sizeof(kShortRawStr) - 1;
constexpr char kLongRawStr[] =
    "Life is like the ocean; only those with a strong will can reach the other shore.";
constexpr unsigned kLongRawStrLength = sizeof(kLongRawStr) - 1;

// 白盒：SSO，默认构造容量为本地容量
const std::size_t kLocalCapacity = stl::String{}.capacity();

static void check_bytes(const std::vector<char>& actual, const std::vector<char>& expected)
{
    CHECK_EQ(actual.size(), expected.size());
    if (actual.size() == expected.size() && !expected.empty())
        CHECK(std::memcmp(actual.data(), expected.data(), expected.size()) == 0);
}

// 同时检查长度、字节内容和结尾 '\0'；expected 可以包含内嵌 '\0'
static void check_string_bytes(const stl::String& s, const char* expected, std::size_t n)
{
    CHECK_EQ(s.size(), n);
    if (s.size() == n)
        CHECK(std::memcmp(s.c_str(), expected, n) == 0);
    CHECK_EQ(s.c_str()[s.size()], '\0');
}

// 示例用例 1：默认构造应得到空串，且 c_str() 可用
static void test_default_constructed_is_empty()
{
    stl::String s;
    CHECK_EQ(s.size(), 0U);
    CHECK(s.empty());
    CHECK(s.c_str() != nullptr);
    CHECK_EQ(std::strlen(s.c_str()), 0U);
}

// 示例用例 2：由 C 字符串构造，必须是深拷贝
static void test_from_c_string_copies_content()
{
    stl::String s("hello");
    CHECK_EQ(s.size(), 5U);
    CHECK(!s.empty());
    CHECK(s.c_str() != nullptr);
    CHECK_EQ(std::strlen(s.c_str()), 5U);
    CHECK(std::strcmp(s.c_str(), "hello") == 0);

    // 改源数组（栈上），不应影响 String 内部
    char raw[] = "abc";
    stl::String t(raw);
    raw[0] = 'X';
    CHECK(std::strcmp(t.c_str(), "abc") == 0);
}

// 用例 1：默认构造后 capacity() >= 1（SSO）
static void test_default_constructed_capacity_bigger_than_zero()
{
    stl::String s;
    CHECK(s.capacity() >= 1);
}

// 用例 2：默认构造后 c_str()[0] == '\0'
static void test_default_constructed_content_of_index_zero_is_zero()
{
    stl::String s;
    CHECK(s.c_str() != nullptr);
    CHECK_EQ(s.c_str()[0], '\0');
}

// 用例 3：String("hello") 后 size() == 5
static void test_constructed_from_c_string_size_is_correct()
{
    stl::String s(kShortRawStr);
    CHECK_EQ(s.size(), kShortRawStrLength);
}

// 用例 4：两种构造方式下 size() <= capacity() 均成立（size == capacity 是合法的“满”状态）
static void test_size_is_never_greater_than_capacity()
{
    stl::String s1;
    CHECK(s1.size() <= s1.capacity());

    stl::String s2(kShortRawStr);
    CHECK(s2.size() <= s2.capacity());
}

// 用例 5：String("") 与默认构造行为一致（空 C 字符串也是合法输入）
static void test_default_and_empty_c_string_are_same()
{
    stl::String s1;
    stl::String s2("");

    CHECK_EQ(s1.size(), s2.size());
    CHECK_EQ(s1.capacity(), s2.capacity());
    CHECK_EQ(s1.empty(), s2.empty());

    CHECK(s1.c_str() != nullptr);
    CHECK(s2.c_str() != nullptr);

    CHECK_EQ(std::strlen(s1.c_str()), 0U);
    CHECK_EQ(std::strlen(s2.c_str()), 0U);

    CHECK(std::strcmp(s1.c_str(), s2.c_str()) == 0);
}

// 用例 6：长串构造：kLongRawStr 的长度与内容都正确
static void test_constructed_from_long_c_string()
{
    stl::String s(kLongRawStr);

    CHECK_EQ(s.size(), kLongRawStrLength);
    CHECK(s.size() <= s.capacity());
    CHECK(!s.empty());

    CHECK(s.c_str() != nullptr);

    CHECK(std::strcmp(s.c_str(), kLongRawStr) == 0);
}

// 用例 7：从任意 C 风格字符串构造（显式与隐式）
static void test_constructed_from_any_c_string(const char* raw)
{
    // 显式构造
    stl::String s1(raw);

    CHECK_EQ(s1.size(), std::strlen(raw));
    CHECK(s1.size() <= s1.capacity());

    if (raw[0] != '\0')
        CHECK(!s1.empty());
    else
        CHECK(s1.empty());

    CHECK(s1.c_str() != nullptr);

    CHECK(std::strcmp(s1.c_str(), raw) == 0);

    // 隐式转换构造
    static_assert(std::is_convertible_v<const char*, stl::String>);
    stl::String s2 = raw;

    CHECK_EQ(s2.size(), std::strlen(raw));
    CHECK(s2.size() <= s2.capacity());

    if (raw[0] != '\0')
        CHECK(!s2.empty());
    else
        CHECK(s2.empty());

    CHECK(s2.c_str() != nullptr);

    CHECK(std::strcmp(s2.c_str(), raw) == 0);
}

// 测试拷贝构造
static void test_copy_constructor(const char* raw)
{
    stl::String* s0_ptr = new stl::String(raw);
    stl::String& s0 = *s0_ptr;

    stl::String s1(s0);

    CHECK(s1.c_str() != s0.c_str());  // 检查深拷贝
    CHECK_EQ(s1.size(), s0.size());
    CHECK(s1.size() <= s1.capacity());
    CHECK(std::strcmp(s1.c_str(), raw) == 0);

    // 进一步验证深拷贝：s0 析构后 s1内容正常
    delete s0_ptr;  // 此后不可使用s0!!!
    s0_ptr = nullptr;
    CHECK(std::strcmp(s1.c_str(), raw) == 0);
}

static void test_copy_assignment(const char* raw, const char* raw_initial = "")
{
    stl::String* s0_ptr = new stl::String(raw);
    stl::String& s0 = *s0_ptr;
    auto capacity = s0.capacity();

    // 从 stl::String 赋值
    stl::String s1(raw_initial);  // 先初始化为 raw_initial
    auto initial_capacity1 = s1.capacity();

    s1 = s0;
    CHECK(s1.c_str() != s0.c_str());  // 检查深拷贝
    CHECK_EQ(s1.size(), s0.size());
    CHECK(s1.size() <= s1.capacity());
    CHECK(std::strcmp(s1.c_str(), raw) == 0);

    // 检查容量策略
    if (initial_capacity1 <= capacity)
        CHECK_EQ(s1.capacity(), capacity);
    else
        CHECK_EQ(s1.capacity(), initial_capacity1);

    // 从 const char* 赋值
    stl::String s2(raw_initial);  // 先初始化为 raw_initial
    auto initial_capacity2 = s2.capacity();

    s2 = raw;
    CHECK(s2.c_str() != raw);  // 检查深拷贝
    CHECK_EQ(s2.size(), s0.size());
    CHECK(s2.size() <= s2.capacity());
    CHECK(std::strcmp(s2.c_str(), raw) == 0);

    // 检查容量策略
    if (initial_capacity2 <= capacity)
        CHECK_EQ(s2.capacity(), capacity);
    else
        CHECK_EQ(s2.capacity(), initial_capacity2);

    // 进一步验证深拷贝：s0 析构后 s1 和 s2 内容正常
    delete s0_ptr;  // 此后不可使用s0!!!
    s0_ptr = nullptr;
    CHECK(std::strcmp(s1.c_str(), raw) == 0);
    CHECK(std::strcmp(s2.c_str(), raw) == 0);
}

static void test_self_copy_assignment(const char* raw)
{
    // 自赋值，no-op
    {
        stl::String s(raw);
        CHECK(std::strcmp(s.c_str(), raw) == 0);  // 确保内容已更新为 raw

        auto size = s.size();
        auto capacity = s.capacity();
        auto ptr = s.c_str();

        s = s;
        CHECK_EQ(s.size(), size);
        CHECK_EQ(s.capacity(), capacity);
        CHECK_EQ(s.c_str(), ptr);
        CHECK(std::strcmp(s.c_str(), raw) == 0);
    }

    // 从自身指针赋值，内存重叠，验证安全
    {
        stl::String s(raw);
        CHECK(std::strcmp(s.c_str(), raw) == 0);  // 确保内容已更新为 raw

        auto size = s.size();
        auto capacity = s.capacity();
        auto ptr = s.c_str();

        s = s.c_str();
        CHECK_EQ(s.size(), size);

        // 白盒：容量足够时复用缓冲
        CHECK_EQ(s.capacity(), capacity);
        CHECK_EQ(s.c_str(), ptr);

        CHECK(std::strcmp(s.c_str(), raw) == 0);
    }

    // 试图通过指向后 2/3 内容的指针提取内容赋值到自身，这时内存存在重叠，必须验证安全
    {
        stl::String s(raw);
        CHECK(std::strcmp(s.c_str(), raw) == 0);  // 确保内容已更新为 raw

        auto size = s.size();
        auto capacity = s.capacity();
        auto ptr = s.c_str();

        // 长度不小于 3 才可验证
        if (size >= 3) {
            auto k = size / 3;

            s = (s.c_str() + k);

            CHECK_EQ(s.size(), size - k);

            // 白盒：容量足够时复用缓冲
            CHECK_EQ(s.capacity(), capacity);
            CHECK_EQ(s.c_str(), ptr);

            CHECK(std::strcmp(s.c_str(), raw + k) == 0);
        }
        // 长度小于 3 需额外构造验证
        else {
            s = "123456789";
            CHECK(std::strcmp(s.c_str(), "123456789") == 0);

            capacity = s.capacity();
            ptr = s.c_str();

            s = (s.c_str() + 3);

            CHECK_EQ(s.size(), 9 - 3);

            // 白盒：容量足够时复用缓冲
            CHECK_EQ(s.capacity(), capacity);
            CHECK_EQ(s.c_str(), ptr);

            CHECK(std::strcmp(s.c_str(), "456789") == 0);
        }
    }
}

static void test_chained_copy_assignment(const char* raw)
{
    stl::String s0(raw);
    CHECK(std::strcmp(s0.c_str(), raw) == 0);  // 确保内容已更新为 raw

    stl::String s1, s2;
    CHECK_EQ(s1.size(), 0);
    CHECK_EQ(s2.size(), 0);

    s2 = s1 = s0;
    CHECK_EQ(s1.size(), s0.size());
    CHECK_EQ(s2.size(), s0.size());
    CHECK(std::strcmp(s1.c_str(), raw) == 0);
    CHECK(std::strcmp(s2.c_str(), raw) == 0);
}

static void test_empty_copy_construction_and_assignment()
{
    stl::String s0("");
    CHECK_EQ(s0.size(), 0);
    CHECK(s0.empty());
    CHECK(s0.c_str()[0] == '\0');

    // 空串拷贝构造
    stl::String s1(s0);
    CHECK_EQ(s1.size(), 0);
    CHECK(s1.empty());
    CHECK(s1.c_str()[0] == '\0');

    // 空串拷贝赋值（用 stl::String）
    stl::String s2;
    s2 = s0;
    CHECK_EQ(s2.size(), 0);
    CHECK(s2.empty());
    CHECK(s2.c_str()[0] == '\0');

    // 空串赋值（用 const char*）
    stl::String s3;
    s3 = "";
    CHECK_EQ(s3.size(), 0);
    CHECK(s3.empty());
    CHECK(s3.c_str()[0] == '\0');
}

static void test_swap()
{
    auto f = [](const char* raw1, const char* raw2) {
        stl::String s1(raw1);
        auto size1 = s1.size();
        auto capacity1 = s1.capacity();
        auto ptr1 = s1.c_str();

        stl::String s2(raw2);
        auto size2 = s2.size();
        auto capacity2 = s2.capacity();
        auto ptr2 = s2.c_str();

        s1.swap(s2);

        CHECK_EQ(s1.size(), size2);
        CHECK_EQ(s1.capacity(), capacity2);
        CHECK(std::strcmp(s1.c_str(), raw2) == 0);
        CHECK_EQ(s2.size(), size1);
        CHECK_EQ(s2.capacity(), capacity1);
        CHECK(std::strcmp(s2.c_str(), raw1) == 0);

        // 检查指针
        // 白盒：堆缓冲易主/本地缓冲地址稳定
        if (capacity1 <= kLocalCapacity) {
            if (capacity2 <= kLocalCapacity) {
                CHECK_EQ(s1.c_str(), ptr1);
                CHECK_EQ(s2.c_str(), ptr2);
            }
            else {
                CHECK_EQ(s1.c_str(), ptr2);
                CHECK(s2.c_str() != ptr2);
            }
        }
        else {
            if (capacity2 <= kLocalCapacity) {
                CHECK_EQ(s2.c_str(), ptr1);
                CHECK(s1.c_str() != ptr1);
            }
            else {
                CHECK_EQ(s1.c_str(), ptr2);
                CHECK_EQ(s2.c_str(), ptr1);
            }
        }
    };

    // swap 四象限测试
    f("123456", "abcdefgh");
    f(kShortRawStr, kLongRawStr);
    f(kLongRawStr, kShortRawStr);
    f("012345678901234567890123456789012345678901234567890123456789",
      "abcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyz");

    // 空/非空测试
    f("", kShortRawStr);
    f(kShortRawStr, "");

    // 自交换
    stl::String s1(kShortRawStr);
    auto size1 = s1.size();
    auto capacity1 = s1.capacity();
    s1.swap(s1);
    CHECK_EQ(s1.size(), size1);
    CHECK_EQ(s1.capacity(), capacity1);
    CHECK(std::strcmp(s1.c_str(), kShortRawStr) == 0);

    stl::String s2(kLongRawStr);
    auto size2 = s2.size();
    auto capacity2 = s2.capacity();
    s2.swap(s2);
    CHECK_EQ(s2.size(), size2);
    CHECK_EQ(s2.capacity(), capacity2);
    CHECK(std::strcmp(s2.c_str(), kLongRawStr) == 0);
}

static_assert(std::is_nothrow_move_constructible_v<stl::String>);
static void test_move_constructor(const char* raw)
{
    stl::String src(raw);
    auto size = src.size();
    auto capacity = src.capacity();
    auto ptr = src.c_str();

    // 移动构造
    stl::String dst(std::move(src));

    // 检查移动后的目标
    if (capacity > kLocalCapacity)  // 白盒：原本为堆缓冲时，dst 直接接管源的堆缓冲
        CHECK_EQ(dst.c_str(), ptr);
    CHECK_EQ(dst.capacity(), capacity);
    CHECK_EQ(dst.size(), size);
    CHECK(dst.size() <= dst.capacity());
    CHECK(std::strcmp(dst.c_str(), raw) == 0);

    // 检查移动后的源
    CHECK(src.c_str() != nullptr);
    if (capacity > kLocalCapacity)  // 白盒：原本为堆缓冲时，空串不再指向原缓冲区
        CHECK(src.c_str() != ptr);
    CHECK(src.empty());
    CHECK(src.size() == 0);
    CHECK(src.size() <= src.capacity());
    CHECK(src.c_str()[0] == '\0');

    // 检查移动后的源可复用
    src = kShortRawStr;
    CHECK(src.size() == kShortRawStrLength);
    CHECK(src.size() <= src.capacity());
    CHECK(std::strcmp(src.c_str(), kShortRawStr) == 0);
    src = kLongRawStr;
    CHECK(src.size() == kLongRawStrLength);
    CHECK(src.size() <= src.capacity());
    CHECK(std::strcmp(src.c_str(), kLongRawStr) == 0);
}

static_assert(std::is_nothrow_move_assignable_v<stl::String>);
static void test_move_assignment(const char* raw, const char* raw_initial = "")
{
    stl::String src(raw);
    auto size = src.size();
    auto capacity = src.capacity();
    auto ptr = src.c_str();

    // 移动赋值
    stl::String dst(raw_initial);
    dst = std::move(src);

    // 检查移动后的目标
    if (capacity > kLocalCapacity)  // 白盒：源原本为堆缓冲时，目标指向原本的堆
        CHECK_EQ(dst.c_str(), ptr);
    CHECK_EQ(dst.capacity(), capacity);
    CHECK_EQ(dst.size(), size);
    CHECK(dst.size() <= dst.capacity());
    CHECK(std::strcmp(dst.c_str(), raw) == 0);

    // 检查移动后的源
    CHECK(src.c_str() != nullptr);
    if (capacity > kLocalCapacity)  // 白盒：源原本为堆缓冲时，空串不再指向原缓冲区
        CHECK(src.c_str() != ptr);
    CHECK(src.empty());
    CHECK(src.size() == 0);
    CHECK(src.size() <= src.capacity());
    CHECK(src.c_str()[0] == '\0');

    // 检查移动后的源可复用
    src = kShortRawStr;
    CHECK(src.size() == kShortRawStrLength);
    CHECK(src.size() <= src.capacity());
    CHECK(std::strcmp(src.c_str(), kShortRawStr) == 0);
    src = kLongRawStr;
    CHECK(src.size() == kLongRawStrLength);
    CHECK(src.size() <= src.capacity());
    CHECK(std::strcmp(src.c_str(), kLongRawStr) == 0);
}

static void test_self_move_assignment(const char* raw)
{
    stl::String s(raw);
    CHECK(std::strcmp(s.c_str(), raw) == 0);  // 确保内容已更新为 raw

    auto size = s.size();
    auto capacity = s.capacity();
    auto ptr = s.c_str();

    s = std::move(s);

    CHECK_EQ(s.size(), size);
    CHECK_EQ(s.capacity(), capacity);
    CHECK_EQ(s.c_str(), ptr);
    CHECK(std::strcmp(s.c_str(), raw) == 0);

    auto f = [](stl::String& a, stl::String& b) { b = std::move(a); };
    f(s, s);

    CHECK_EQ(s.size(), size);
    CHECK_EQ(s.capacity(), capacity);
    CHECK_EQ(s.c_str(), ptr);
    CHECK(std::strcmp(s.c_str(), raw) == 0);
}

static void test_chained_move_assignment(const char* raw)
{
    stl::String s0(raw);
    CHECK(std::strcmp(s0.c_str(), raw) == 0);  // 确保内容已更新为 raw

    auto size = s0.size();

    stl::String s1("test");
    CHECK_EQ(s1.size(), 4U);

    stl::String s2;
    CHECK_EQ(s2.size(), 0);

    s2 = std::move(s1 = std::move(s0));
    CHECK_EQ(s2.size(), size);
    CHECK(std::strcmp(s2.c_str(), raw) == 0);
    CHECK(s0.empty());
    CHECK_EQ(s0.size(), 0);
    CHECK(s0.c_str()[0] == '\0');
    CHECK(s1.empty());
    CHECK_EQ(s1.size(), 0);
    CHECK(s1.c_str()[0] == '\0');
}

static void test_vector_string()
{
    std::vector<stl::String> v;
    stl::String s1(kShortRawStr);
    stl::String s2(kLongRawStr);

    v.reserve(1);

    v.push_back(kShortRawStr);
    v.push_back(kLongRawStr);
    v.push_back("abcdefghijklmnopqrstuvwxyz");
    v.push_back("12345678987654321");
    v.push_back(std::move(s1));
    v.push_back(std::move(s2));

    CHECK_EQ(v.size(), 6U);

    CHECK(std::strcmp(v[0].c_str(), kShortRawStr) == 0);
    CHECK(std::strcmp(v[1].c_str(), kLongRawStr) == 0);
    CHECK(std::strcmp(v[2].c_str(), "abcdefghijklmnopqrstuvwxyz") == 0);
    CHECK(std::strcmp(v[3].c_str(), "12345678987654321") == 0);
    CHECK(std::strcmp(v[4].c_str(), kShortRawStr) == 0);
    CHECK(std::strcmp(v[5].c_str(), kLongRawStr) == 0);

    CHECK(s1.empty());
    CHECK(s2.empty());
    CHECK(s1.c_str()[0] == '\0');
    CHECK(s2.c_str()[0] == '\0');
}

static void test_std_swap()
{
    stl::String s1(kShortRawStr);
    auto size1 = s1.size();
    auto capacity1 = s1.capacity();

    stl::String s2(kLongRawStr);
    auto size2 = s2.size();
    auto capacity2 = s2.capacity();

    std::swap(s1, s2);

    CHECK_EQ(s1.size(), size2);
    CHECK_EQ(s2.size(), size1);
    CHECK_EQ(s1.capacity(), capacity2);
    CHECK_EQ(s2.capacity(), capacity1);
    CHECK(std::strcmp(s1.c_str(), kLongRawStr) == 0);
    CHECK(std::strcmp(s2.c_str(), kShortRawStr) == 0);
}

static void test_push_back()
{
    // 构造 't' 与 '\0' 交替的内存串
    constexpr int n = 10000;
    char raw[n];
    for (int i = 0; i < n; ++i) {
        raw[i] = (i & 0b1 ? '\0' : 't');
    }

    // 逐个追加，并依次验证整串
    stl::String s;
    for (int i = 0; i < n; ++i) {
        s.push_back(i & 0b1 ? '\0' : 't');
        CHECK_EQ(s.size(), static_cast<std::size_t>(i + 1));
        if (s.size() == static_cast<std::size_t>(i + 1)) {
            CHECK(std::memcmp(s.c_str(), raw, i + 1) == 0);
            CHECK(s.c_str()[s.size()] == '\0');
        }
    }
}

static void test_pop_back()
{
    stl::String s("abc");
    const std::size_t capacity = s.capacity();

    s.pop_back();
    CHECK_EQ(s.size(), 2U);
    CHECK(s == "ab");
    CHECK_EQ(s.capacity(), capacity);
    CHECK_EQ(s.data()[s.size()], '\0');
    CHECK_EQ(s.back(), 'b');
    CHECK_EQ(s.end() - s.begin(), static_cast<std::ptrdiff_t>(s.size()));

    s.pop_back();
    s.pop_back();
    CHECK(s.empty());
    CHECK(s.begin() == s.end());
    CHECK_EQ(s.data()[0], '\0');
    CHECK_EQ(s.capacity(), capacity);

    stl::String one("x");
    one.pop_back();
    CHECK(one.empty());
    CHECK_EQ(one.data()[0], '\0');

    stl::String z("a");
    z.push_back('\0');
    z.push_back('b');
    z.pop_back();
    CHECK_EQ(z.size(), 2U);
    CHECK(std::memcmp(z.c_str(), "a\0", 3U) == 0);
    z.pop_back();
    CHECK_EQ(z.size(), 1U);
    CHECK(z == "a");

    z.push_back('!');
    CHECK(z == "a!");

    stl::String long_s(kLongRawStr);
    const std::size_t long_capacity = long_s.capacity();
    long_s.pop_back();
    CHECK_EQ(long_s.size(), static_cast<std::size_t>(kLongRawStrLength - 1));
    CHECK_EQ(long_s.capacity(), long_capacity);
    CHECK(std::memcmp(long_s.c_str(), kLongRawStr, kLongRawStrLength - 1) == 0);
    CHECK_EQ(long_s.c_str()[long_s.size()], '\0');
    CHECK_EQ(long_s.back(), kLongRawStr[kLongRawStrLength - 2]);
}

static void test_expansion()
{
    constexpr int n = 10000;
    char raw1[n + 1];
    std::memset(raw1, 'x', n);
    raw1[n] = '\0';
    char raw2[4 * n + 1];
    std::memset(raw2, 'y', 4 * n);
    raw2[4 * n] = '\0';

    stl::String s1;
    std::size_t reallocs_n = 0;
    std::size_t last_cap_n = s1.capacity();
    for (int i = 0; i < n; ++i) {
        s1.push_back('x');
        if (s1.capacity() != last_cap_n) {
            ++reallocs_n;
            last_cap_n = s1.capacity();
        }
    }

    CHECK_EQ(s1.size(), n);
    CHECK(std::strcmp(s1.c_str(), raw1) == 0);

    stl::String s2;
    std::size_t reallocs_4n = 0;
    std::size_t last_cap_4n = s2.capacity();
    for (int i = 0; i < 4 * n; ++i) {
        s2.push_back('y');
        if (s2.capacity() != last_cap_4n) {
            ++reallocs_4n;
            last_cap_4n = s2.capacity();
        }
    }

    CHECK_EQ(s2.size(), 4 * n);
    CHECK(std::strcmp(s2.c_str(), raw2) == 0);

    // 检查倍增扩容策略 （扩容因子 <= 2 下适用）
    CHECK(reallocs_4n - reallocs_n <= 4);
}

static void test_reserve(const char* initial_raw)
{
    stl::String s(initial_raw);
    auto old_capacity = s.capacity();
    auto old_size = s.size();

    s.reserve(old_size + 95);  // + 95，保证跳出 SSO 栈内存，触发 capacity 改变

    CHECK(s.capacity() > old_capacity);

    auto capacity = s.capacity();
    auto ptr = s.c_str();

    // 连续追加 95 个字符（从 ' ' 到 '~'），预期 s.capacity()，s.c_str() 不变
    char test_chars[96] =
        " !\"#$%&'()*+,-./"
        "0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~";
    for (int i = 0; i < 95; ++i) {
        s.push_back(test_chars[i]);
        CHECK_EQ(s.capacity(), capacity);
        CHECK_EQ(s.c_str(), ptr);
    }

    // 再追加一个，预期 s.capacity()，s.c_str() 都发生改变
    s.push_back('1');
    CHECK(s.capacity() > capacity);
    CHECK(s.c_str() != ptr);  // ptr 已悬垂

    // 检查内容
    std::vector<char> target(old_size + 95 + 1 + 1);
    std::memcpy(target.data(), initial_raw, old_size);
    std::memcpy(target.data() + old_size, test_chars, 95);
    std::memcpy(target.data() + old_size + 95, "1", 1 + 1);
    CHECK(std::strcmp(s.c_str(), target.data()) == 0);

    // no-op 测试
    capacity = s.capacity();
    ptr = s.c_str();
    s.reserve(old_capacity);
    CHECK_EQ(s.capacity(), capacity);
    CHECK_EQ(s.c_str(), ptr);
    if (old_capacity > 0) {
        s.reserve(old_capacity - 1);
        CHECK_EQ(s.capacity(), capacity);
        CHECK_EQ(s.c_str(), ptr);
    }
}

static void test_reserve_overflow()
{
    stl::String s("abc");
    auto cap = s.capacity();

    bool threw = false;
    try {
        s.reserve(std::numeric_limits<std::size_t>::max());
    }
    catch (const std::length_error&) {
        threw = true;
    }

    CHECK(threw);
    CHECK_EQ(s.size(), 3U);
    CHECK(std::strcmp(s.c_str(), "abc") == 0);
    CHECK_EQ(s.capacity(), cap);  // 失败后对象不变（强异常保证）
}

static void test_shrink_to_fit(const char* raw)
{
    stl::String s(raw);
    const std::size_t size = s.size();

    // 暂存
    std::vector<char> v(size + 1);
    std::memcpy(v.data(), raw, size + 1);

    // 扩容
    s.reserve(s.capacity() + 100);
    const std::size_t old_cap = s.capacity();

    // 压缩
    s.shrink_to_fit();
    CHECK_EQ(s.size(), size);
    CHECK(s.capacity() >= s.size());
    CHECK(s.capacity() < old_cap);
    CHECK(std::memcmp(s.c_str(), v.data(), size + 1) == 0);

    // 二次调用必须是 no-op
    const std::size_t cap2 = s.capacity();
    const char* ptr2 = s.c_str();
    s.shrink_to_fit();
    CHECK_EQ(s.capacity(), cap2);
    CHECK_EQ(s.c_str(), ptr2);  // 白盒：no-op 时指针稳定

    // 长串额外断言（白盒：kLongRawStr 长度 > 本地容量）
    if (size > kLocalCapacity)
        CHECK_EQ(s.capacity(), s.size());
}

static void test_sso_boundary()
{
    auto f1 = [](std::size_t n) {
        // 构造测试串
        std::vector<char> str(n + 1, 'a');
        str[n] = '\0';

        // 定义检查函数：根据 kLocalCapacity 边界检查构造后的内容
        auto check_construction = [&str, &n](const stl::String& s) {
            if (n <= kLocalCapacity)
                CHECK_EQ(s.capacity(), kLocalCapacity);
            else
                CHECK_EQ(s.capacity(), n);

            CHECK_EQ(s.size(), n);
            CHECK_EQ(s.c_str()[s.size()], '\0');
            CHECK(std::memcmp(s.c_str(), str.data(), s.size()) == 0);
        };

        // 从 C-String 构造
        stl::String s1(str.data());
        check_construction(s1);

        // 拷贝构造
        stl::String s2(s1);
        check_construction(s2);

        // 拷贝赋值到默认对象
        stl::String s3;
        s3 = s1;
        check_construction(s3);

        // 移动构造
        stl::String src1(str.data());
        stl::String dst1(std::move(src1));
        check_construction(dst1);
        CHECK_EQ(src1.capacity(), kLocalCapacity);
        CHECK_EQ(src1.size(), 0U);
        CHECK_EQ(src1.c_str()[0], '\0');

        // 移动赋值
        stl::String src2(str.data());
        stl::String dst2;
        dst2 = std::move(src2);
        check_construction(dst2);
        CHECK_EQ(src2.capacity(), kLocalCapacity);
        CHECK_EQ(src2.size(), 0U);
        CHECK_EQ(src2.c_str()[0], '\0');

        // reserve
        stl::String s_empty;
        const char* ptr_empty = s_empty.c_str();
        CHECK_EQ(s_empty.capacity(), kLocalCapacity);
        s_empty.reserve(n);
        if (n <= kLocalCapacity) {  // no-op
            CHECK_EQ(s_empty.capacity(), kLocalCapacity);
            CHECK(s_empty.c_str() == ptr_empty);
        }
        else {  // 精确分配
            CHECK_EQ(s_empty.capacity(), n);
            CHECK(s_empty.c_str() != ptr_empty);
        }

        // shrink_to_fit
        stl::String s;
        const char* local_ptr = s.c_str();  // 记录本地缓冲的地址
        s = str.data();
        s.reserve(std::max(n, kLocalCapacity) + 1);  // 构造堆串
        const char* heap_ptr = s.c_str();
        s.shrink_to_fit();
        CHECK(s.c_str() != heap_ptr);
        if (n <= kLocalCapacity) {  // 迁移到本地
            CHECK_EQ(s.capacity(), kLocalCapacity);
            CHECK(s.c_str() == local_ptr);
        }
        else {  // 保持堆
            CHECK_EQ(s.capacity(), n);
            CHECK(s.c_str() != local_ptr);
        }
        CHECK_EQ(s.size(), n);
        CHECK_EQ(s.c_str()[s.size()], '\0');
        CHECK(std::memcmp(s.c_str(), str.data(), n) == 0);
    };

    // 测试 构造、赋值、reserve、shrink_to_fit 边界
    f1(kLocalCapacity - 1);
    f1(kLocalCapacity);
    f1(kLocalCapacity + 1);
    f1(kLocalCapacity + 2);

    // 测试 swap 边界
    {
        std::vector<char> local_str(kLocalCapacity + 1, 'a');
        local_str[kLocalCapacity] = '\0';
        std::vector<char> heap_str(kLocalCapacity + 1 + 1, 'a');
        heap_str[kLocalCapacity + 1] = '\0';

        stl::String s1(local_str.data());
        auto size1 = s1.size();
        auto cap1 = s1.capacity();

        stl::String s2(heap_str.data());
        auto size2 = s2.size();
        auto cap2 = s2.capacity();
        auto ptr2 = s2.c_str();

        s1.swap(s2);

        CHECK_EQ(s1.c_str(), ptr2);
        CHECK_EQ(s1.capacity(), cap2);
        CHECK_EQ(s1.size(), size2);
        CHECK_EQ(s1.c_str()[s1.size()], '\0');
        CHECK(std::memcmp(s1.c_str(), heap_str.data(), s1.size()) == 0);

        CHECK(s2.c_str() != ptr2);
        CHECK_EQ(s2.capacity(), cap1);
        CHECK_EQ(s2.size(), size1);
        CHECK_EQ(s2.c_str()[s2.size()], '\0');
        CHECK(std::memcmp(s2.c_str(), local_str.data(), s2.size()) == 0);
    }

    // 构造 push_back 和 append 的检查串
    std::vector<char> check_str(kLocalCapacity + 1 + 1, 'a');
    check_str[kLocalCapacity + 1] = '\0';

    auto f2 = [&check_str](void (*op)(stl::String&)) {
        stl::String s;
        const char* local_ptr = s.c_str();
        CHECK_EQ(s.capacity(), kLocalCapacity);
        // 0 -> 1 -> ... -> kLocalCapacity，不触发堆分配
        for (std::size_t i = 0; i < kLocalCapacity; ++i) {
            op(s);
            CHECK_EQ(s.capacity(), kLocalCapacity);
            CHECK_EQ(s.c_str(), local_ptr);
            CHECK_EQ(s.size(), i + 1);
            CHECK_EQ(s.c_str()[s.size()], '\0');
            CHECK(std::memcmp(s.c_str(), check_str.data(), i + 1) == 0);
        }
        // kLocalCapacity -> kLocalCapacity + 1，触发堆分配
        op(s);
        CHECK(s.capacity() > kLocalCapacity);
        CHECK(s.c_str() != local_ptr);
        CHECK_EQ(s.size(), kLocalCapacity + 1);
        CHECK_EQ(s.c_str()[s.size()], '\0');
        CHECK(std::memcmp(s.c_str(), check_str.data(), kLocalCapacity + 1) == 0);
    };

    // 测试 push_back 边界
    f2([](stl::String& s) -> void { s.push_back('a'); });

    // 测试 append 边界
    f2([](stl::String& s) -> void { s.append("a"); });
}

static void test_sso_short_string_on_heap()
{
    stl::String src(kShortRawStr);
    CHECK(src.size() <= kLocalCapacity);
    src.reserve(kLocalCapacity + 10U);

    // 定义检查函数：检查构造后的内容
    auto check_construction = [&src](const stl::String& s) {
        CHECK_EQ(s.size(), kShortRawStrLength);
        CHECK_EQ(s.c_str()[s.size()], '\0');
        CHECK(std::memcmp(s.c_str(), src.data(), kShortRawStrLength) == 0);
    };

    // 拷贝构造
    {
        stl::String dst(src);
        CHECK(dst.capacity() == kLocalCapacity);
        CHECK(dst.capacity() < src.capacity());
        check_construction(dst);
    }

    // 拷贝赋值到本地目标
    {
        stl::String dst;
        dst = src;
        CHECK(dst.capacity() == kLocalCapacity);
        CHECK(dst.capacity() < src.capacity());
        check_construction(dst);
    }

    // 拷贝赋值到堆
    {
        stl::String dst;
        dst.reserve(kLocalCapacity + 20U);
        dst = src;
        CHECK(dst.capacity() == kLocalCapacity + 20U);
        check_construction(dst);
    }

    // 移动构造
    {
        stl::String s(kShortRawStr);
        CHECK(s.size() <= kLocalCapacity);
        s.reserve(kLocalCapacity + 10U);
        const char* ptr = s.c_str();

        stl::String dst(std::move(s));

        CHECK_EQ(dst.c_str(), ptr);  // 源是堆，目标应接管指针
        check_construction(dst);

        CHECK(s.c_str() != ptr);
        CHECK(s.size() == 0);
    }

    // 移动赋值（目标是本地缓冲）
    {
        stl::String s(kShortRawStr);
        CHECK(s.size() <= kLocalCapacity);
        s.reserve(kLocalCapacity + 10U);
        const char* ptr = s.c_str();

        stl::String dst;
        dst = std::move(s);

        CHECK_EQ(dst.c_str(), ptr);  // 源是堆，目标应接管指针
        check_construction(dst);

        CHECK(s.c_str() != ptr);
        CHECK(s.size() == 0);
    }

    // 移动赋值（目标是堆缓冲）
    {
        stl::String s(kShortRawStr);
        CHECK(s.size() <= kLocalCapacity);
        s.reserve(kLocalCapacity + 10U);
        const char* ptr = s.c_str();

        stl::String dst;
        dst.reserve(kLocalCapacity + 20U);
        dst = std::move(s);

        CHECK_EQ(dst.c_str(), ptr);  // 源是堆，目标应接管指针
        check_construction(dst);

        CHECK(s.c_str() != ptr);
        CHECK(s.size() == 0);
    }

    // short-heap 与 local 进行 swap
    {
        stl::String s1("short-heap");
        CHECK(s1.size() <= kLocalCapacity);
        const char* s1_local_ptr = s1.c_str();

        s1.reserve(kLocalCapacity + 10U);

        auto size1 = s1.size();
        auto cap1 = s1.capacity();
        const char* s1_heap_ptr = s1.c_str();

        stl::String s2("local");
        CHECK(s2.size() <= kLocalCapacity);

        auto size2 = s2.size();
        auto cap2 = s2.capacity();

        s1.swap(s2);

        CHECK_EQ(s1.size(), size2);
        CHECK_EQ(s1.capacity(), cap2);
        CHECK_EQ(s1.c_str(), s1_local_ptr);  // 恢复为本地缓冲
        CHECK(std::strcmp(s1.c_str(), "local") == 0);

        CHECK_EQ(s2.size(), size1);
        CHECK_EQ(s2.capacity(), cap1);
        CHECK_EQ(s2.c_str(), s1_heap_ptr);  // 指针易主
        CHECK(std::strcmp(s2.c_str(), "short-heap") == 0);
    }
}

// 带长度构造：恰好 n 个字符，n == 0 不读取源，源无需以 '\0' 结尾
static void test_constructed_from_ptr_and_length()
{
    // n == 0：空串（s 仍必须非空；nullptr 是违反前置的 UB，不测试）
    {
        stl::String s1("abc", 0);
        CHECK(s1.empty());
        CHECK_EQ(s1.size(), 0U);
        CHECK_EQ(s1.capacity(), kLocalCapacity);
        CHECK_EQ(s1.c_str()[0], '\0');
    }

    // 截断与完整拷贝
    {
        stl::String s1("abcdef", 3);
        CHECK_EQ(s1.size(), 3U);
        CHECK(std::memcmp(s1.c_str(), "abc", 3U) == 0);
        CHECK_EQ(s1.c_str()[3], '\0');

        stl::String s2("abcdef", 6);
        CHECK_EQ(s2.size(), 6U);
        CHECK(std::memcmp(s2.c_str(), "abcdef", sizeof("abcdef")) == 0);
    }

    // 源数组不需要结尾 '\0'
    {
        const char raw[] = {'x', 'y', 'z'};
        stl::String s(raw, sizeof(raw));
        CHECK_EQ(s.size(), sizeof(raw));
        CHECK(std::memcmp(s.c_str(), raw, sizeof(raw)) == 0);
        CHECK_EQ(s.c_str()[s.size()], '\0');
    }

    // 恰好 n 个字符：n 可以包含源数组自己的结尾 '\0'
    {
        stl::String s("abc", 4);
        CHECK_EQ(s.size(), 4U);
        CHECK(std::memcmp(s.c_str(), "abc\0", 4U) == 0);
        CHECK_EQ(s.c_str()[4], '\0');
        CHECK_EQ(std::strlen(s.c_str()), 3U);  // C 串视图在第一个 '\0' 截断
    }
}

// 带长度构造：内嵌 '\0' 按数据保留，size() 是完整长度
static void test_constructed_from_ptr_and_length_embedded_null()
{
    {
        const char raw[] = {'a', '\0', 'b', '\0', 'c'};
        stl::String s(raw, sizeof(raw));

        CHECK_EQ(s.size(), sizeof(raw));
        CHECK(std::memcmp(s.c_str(), raw, sizeof(raw)) == 0);
        CHECK_EQ(s.c_str()[s.size()], '\0');
        CHECK_EQ(s[0], 'a');
        CHECK_EQ(s[1], '\0');
        CHECK_EQ(s[2], 'b');
        CHECK_EQ(s[3], '\0');
        CHECK_EQ(s[4], 'c');
        CHECK_EQ(std::strlen(s.c_str()), 1U);
    }

    {
        const char raw[4] = {};
        stl::String s(raw, sizeof(raw));

        CHECK_EQ(s.size(), sizeof(raw));
        CHECK(std::memcmp(s.c_str(), raw, sizeof(raw)) == 0);
        CHECK_EQ(s.c_str()[s.size()], '\0');
        CHECK_EQ(std::strlen(s.c_str()), 0U);
    }

    // 空字面量的结尾 '\0' 作为唯一数据
    {
        stl::String s("", 1);
        CHECK_EQ(s.size(), 1U);
        CHECK_EQ(s.c_str()[0], '\0');
        CHECK_EQ(s.c_str()[1], '\0');
    }
}

// 带长度构造：SSO 边界，以及拷贝/移动后的容量与内容
static void test_constructed_from_ptr_and_length_sso_boundary()
{
    const std::size_t sizes[] = {
        1, kLocalCapacity - 1, kLocalCapacity, kLocalCapacity + 1, kLocalCapacity + 2, 100};

    for (std::size_t n : sizes) {
        std::vector<char> raw(n);
        for (std::size_t i = 0; i < n; ++i) raw[i] = static_cast<char>('a' + (i % 26));

        stl::String s(raw.data(), n);
        CHECK_EQ(s.size(), n);
        CHECK_EQ(s.capacity(), n <= kLocalCapacity ? kLocalCapacity : n);
        CHECK(std::memcmp(s.c_str(), raw.data(), n) == 0);
        CHECK_EQ(s.c_str()[s.size()], '\0');

        // 拷贝构造按 size 最小分配
        stl::String copy(s);
        CHECK_EQ(copy.size(), n);
        CHECK_EQ(copy.capacity(), n <= kLocalCapacity ? kLocalCapacity : n);
        CHECK(std::memcmp(copy.c_str(), raw.data(), n) == 0);
        CHECK_EQ(copy.c_str()[copy.size()], '\0');

        // 移动构造：内容保留，源回到空 SSO
        stl::String moved(std::move(s));
        CHECK_EQ(moved.size(), n);
        CHECK_EQ(moved.capacity(), n <= kLocalCapacity ? kLocalCapacity : n);
        CHECK(std::memcmp(moved.c_str(), raw.data(), n) == 0);
        CHECK(s.empty());
        CHECK_EQ(s.capacity(), kLocalCapacity);
        CHECK_EQ(s.c_str()[0], '\0');
    }
}

// 填充构造：n 个 ch，容量策略与 SSO 边界
static void test_constructed_fill()
{
    {
        stl::String s(0, 'x');
        CHECK(s.empty());
        CHECK_EQ(s.size(), 0U);
        CHECK_EQ(s.capacity(), kLocalCapacity);
        CHECK_EQ(s.c_str()[0], '\0');
    }

    const std::size_t sizes[] = {
        1, kLocalCapacity - 1, kLocalCapacity, kLocalCapacity + 1, kLocalCapacity + 2, 100};

    for (std::size_t n : sizes) {
        stl::String s(n, 'x');
        CHECK_EQ(s.size(), n);
        CHECK_EQ(s.capacity(), n <= kLocalCapacity ? kLocalCapacity : n);

        if (s.size() == n) {
            const std::vector<char> expected(n, 'x');
            CHECK(std::memcmp(s.c_str(), expected.data(), n) == 0);
            CHECK_EQ(s.c_str()[s.size()], '\0');

            // 拷贝构造应看到完整的 n 个字符
            stl::String copy(s);
            CHECK_EQ(copy.size(), n);
            CHECK(std::memcmp(copy.c_str(), expected.data(), n) == 0);
        }
    }

    // 填充 '\0'：size 为 n，内容全零，C 串视图为空
    {
        stl::String s(5, '\0');
        CHECK_EQ(s.size(), 5U);
        const char zeros[5] = {};
        CHECK(std::memcmp(s.c_str(), zeros, sizeof(zeros)) == 0);
        CHECK_EQ(s.c_str()[s.size()], '\0');
        CHECK_EQ(std::strlen(s.c_str()), 0U);
    }
}

// 带长度构造出的内嵌 '\0' 串：拷贝/移动/交换/追加/比较/容量/I/O 均按 size 处理
static void test_length_constructed_embedded_null_operations()
{
    const char raw[] = {'a', '\0', 'b', 'c', '\0', 'd'};
    const std::size_t n = sizeof(raw);

    stl::String src(raw, n);
    CHECK_EQ(src.size(), n);

    // 拷贝构造 / 拷贝赋值
    {
        stl::String copy(src);
        CHECK_EQ(copy.size(), n);
        CHECK(std::memcmp(copy.c_str(), raw, n) == 0);

        stl::String assigned;
        assigned = src;
        CHECK_EQ(assigned.size(), n);
        CHECK(std::memcmp(assigned.c_str(), raw, n) == 0);
    }

    // append(const String&) 保留内嵌 '\0'
    {
        stl::String s("x");
        s.append(src);
        const char expected[] = {'x', 'a', '\0', 'b', 'c', '\0', 'd'};
        CHECK_EQ(s.size(), sizeof(expected));
        CHECK(std::memcmp(s.c_str(), expected, sizeof(expected)) == 0);
    }

    // 比较按 size 与字节
    {
        stl::String same(raw, n);
        CHECK_EQ(src.compare(same), 0);
        CHECK(src == same);

        const char different[] = {'a', '\0', 'b', 'c', '\0', 'e'};
        stl::String other(different, n);
        CHECK(src.compare(other) < 0);
        CHECK(src != other);
        CHECK(src < other);
    }

    // 容量变化后内容不变
    {
        stl::String s(raw, n);
        s.reserve(100);
        CHECK_EQ(s.size(), n);
        CHECK(std::memcmp(s.c_str(), raw, n) == 0);

        s.shrink_to_fit();
        CHECK_EQ(s.size(), n);
        CHECK_EQ(s.capacity(), n <= kLocalCapacity ? kLocalCapacity : n);
        CHECK(std::memcmp(s.c_str(), raw, n) == 0);
    }

    // swap 保持内容与长度
    {
        stl::String lhs(raw, n);
        const char other_raw[] = {'1', '2', '3'};
        stl::String rhs(other_raw, sizeof(other_raw));

        lhs.swap(rhs);
        CHECK_EQ(lhs.size(), sizeof(other_raw));
        CHECK(std::memcmp(lhs.c_str(), other_raw, sizeof(other_raw)) == 0);
        CHECK_EQ(rhs.size(), n);
        CHECK(std::memcmp(rhs.c_str(), raw, n) == 0);
    }

    // 输出写满 size 个字节
    {
        std::ostringstream os;
        os << src;
        const std::string out = os.str();
        CHECK_EQ(out.size(), n);
        CHECK(std::memcmp(out.data(), raw, n) == 0);
    }

    // 输入把内嵌 '\0' 当普通字符
    {
        const std::string input_raw(raw, n);
        std::istringstream is(input_raw);
        stl::String s("old");
        is >> s;
        CHECK(!is.fail());
        CHECK(is.eof());
        CHECK_EQ(s.size(), n);
        CHECK(std::memcmp(s.c_str(), raw, n) == 0);
    }

    // 堆模式的长内嵌 '\0' 串：move 后内容仍完整
    {
        std::vector<char> long_raw(24, 'q');
        long_raw[3] = '\0';
        long_raw[17] = '\0';

        stl::String s(long_raw.data(), long_raw.size());
        CHECK_EQ(s.size(), long_raw.size());
        CHECK_EQ(s.capacity(), long_raw.size());
        CHECK(std::memcmp(s.c_str(), long_raw.data(), long_raw.size()) == 0);

        const char* ptr = s.c_str();
        stl::String moved(std::move(s));
        CHECK_EQ(moved.c_str(), ptr);  // 白盒：堆缓冲易主
        CHECK_EQ(moved.size(), long_raw.size());
        CHECK(std::memcmp(moved.c_str(), long_raw.data(), long_raw.size()) == 0);
        CHECK(s.empty());
        CHECK_EQ(s.capacity(), kLocalCapacity);
    }
}

static_assert(
    std::is_same_v<decltype(std::declval<const stl::String>()[std::declval<std::size_t>()]),
                   const char&>);
static_assert(
    std::is_same_v<decltype(std::declval<stl::String>()[std::declval<std::size_t>()]), char&>);
static void test_operator_subscript(const char* raw)
{
    stl::String s(raw);
    const stl::String& c_s = s;
    auto size = s.size();

    // 检查 const 版本
    for (std::size_t i = 0; i < size; ++i) {
        CHECK_EQ(c_s[i], raw[i]);
    }
    CHECK_EQ(c_s[size], '\0');
    CHECK_EQ(c_s.size(), size);  // 访问后 size 不变
    CHECK(std::memcmp(c_s.c_str(), raw, size) == 0);

    // 检查非 const 版本
    for (std::size_t i = 0; i < size; ++i) {
        CHECK_EQ(s[i], raw[i]);

        char test_ch = (raw[i] != 'x' ? 'x' : 'X');
        s[i] = test_ch;
        CHECK_EQ(s[i], test_ch);

        s[i] = raw[i];
        CHECK_EQ(s[i], raw[i]);
    }
    CHECK_EQ(s[size], '\0');
    CHECK_EQ(s.size(), size);  // 访问后 size 不变
    CHECK(std::memcmp(s.c_str(), raw, size) == 0);
}

static_assert(
    std::is_same_v<decltype(std::declval<const stl::String>().at(std::declval<std::size_t>())),
                   const char&>);
static_assert(
    std::is_same_v<decltype(std::declval<stl::String>().at(std::declval<std::size_t>())), char&>);
static void test_at(const char* raw)
{
    stl::String s(raw);
    const stl::String& c_s = s;
    auto size = s.size();

    // 检查 const 版本
    for (std::size_t i = 0; i < size; ++i) {
        CHECK_EQ(c_s.at(i), raw[i]);
    }
    CHECK_EQ(c_s.size(), size);
    CHECK_EQ(c_s[size], '\0');
    CHECK(std::memcmp(c_s.c_str(), raw, size) == 0);

    bool threw = false;
    try {
        (void)c_s.at(size);
    }
    catch (const std::out_of_range&) {
        threw = true;
    }
    CHECK(threw);
    CHECK_EQ(c_s.size(), size);
    CHECK_EQ(c_s[size], '\0');
    CHECK(std::memcmp(c_s.c_str(), raw, size) == 0);

    threw = false;
    try {
        (void)c_s.at(size + 1);
    }
    catch (const std::out_of_range&) {
        threw = true;
    }
    CHECK(threw);
    CHECK_EQ(c_s.size(), size);
    CHECK_EQ(c_s[size], '\0');
    CHECK(std::memcmp(c_s.c_str(), raw, size) == 0);

    // 检查非 const 版本
    for (std::size_t i = 0; i < size; ++i) {
        CHECK_EQ(s.at(i), raw[i]);

        char test_ch = (raw[i] != 'x' ? 'x' : 'X');
        s.at(i) = test_ch;
        CHECK_EQ(s.at(i), test_ch);

        s.at(i) = raw[i];
        CHECK_EQ(s.at(i), raw[i]);
    }
    CHECK_EQ(s.size(), size);
    CHECK_EQ(s[size], '\0');
    CHECK(std::memcmp(s.c_str(), raw, size) == 0);

    threw = false;
    try {
        (void)s.at(size);
    }
    catch (const std::out_of_range&) {
        threw = true;
    }
    CHECK(threw);
    CHECK_EQ(s.size(), size);
    CHECK_EQ(s[size], '\0');
    CHECK(std::memcmp(s.c_str(), raw, size) == 0);

    threw = false;
    try {
        (void)s.at(size + 1);
    }
    catch (const std::out_of_range&) {
        threw = true;
    }
    CHECK(threw);
    CHECK_EQ(s.size(), size);
    CHECK_EQ(s[size], '\0');
    CHECK(std::memcmp(s.c_str(), raw, size) == 0);
}

static void test_append(const char* raw_initial, const char* raw, std::size_t length)
{
    auto size_initial = std::strlen(raw_initial);

    std::vector<char> raw_cat;
    std::size_t raw_cat_length = size_initial + length;
    raw_cat.resize(raw_cat_length + 1);
    std::memcpy(raw_cat.data(), raw_initial, size_initial);
    std::memcpy(raw_cat.data() + size_initial, raw, length);
    raw_cat[raw_cat_length] = '\0';

    // append
    {
        // append(const String& other)
        // 该情况是内存串，用内存判断方法
        stl::String s1(raw_initial);
        s1.append(stl::String(raw, length));
        CHECK_EQ(s1.size(), raw_cat_length);
        CHECK(s1.size() <= s1.capacity());
        if (s1.size() == raw_cat_length)
            CHECK(std::memcmp(s1.c_str(), raw_cat.data(), raw_cat_length + 1) == 0);

        // append(const char* str)
        // 该情况是字符串，用字符串判断方法
        stl::String s2(raw_initial);
        s2.append(raw);
        CHECK_EQ(s2.size(), size_initial + std::strlen(raw));
        CHECK(s2.size() <= s2.capacity());
        if (s2.size() == size_initial + std::strlen(raw))
            CHECK(std::strcmp(s2.c_str(), raw_cat.data()) == 0);
    }

    // operator+=
    {
        // operator+=(const String& other)
        // 该情况是内存串，用内存判断方法
        stl::String s1(raw_initial);
        s1 += stl::String(raw, length);
        CHECK_EQ(s1.size(), raw_cat_length);
        CHECK(s1.size() <= s1.capacity());
        if (s1.size() == raw_cat_length)
            CHECK(std::memcmp(s1.c_str(), raw_cat.data(), raw_cat_length + 1) == 0);

        // operator+=(const char* str)
        // 该情况是字符串，用字符串判断方法
        stl::String s2(raw_initial);
        s2 += raw;
        CHECK_EQ(s2.size(), size_initial + std::strlen(raw));
        CHECK(s2.size() <= s2.capacity());
        if (s2.size() == size_initial + std::strlen(raw))
            CHECK(std::strcmp(s2.c_str(), raw_cat.data()) == 0);
    }

    // 返回值
    stl::String s(raw_initial);
    CHECK(&(s.append("test")) == &s);
    CHECK(&(s.append(stl::String{"test"})) == &s);
    CHECK(&(s += "test") == &s);
    CHECK(&(s += stl::String{"test"}) == &s);
}

static void test_append_empty_string(const char* raw_initial)
{
    stl::String s(raw_initial);
    auto size = s.size();
    auto ptr = s.c_str();

    s.append("");
    CHECK(s.size() == size);
    CHECK(s.c_str() == ptr);
    CHECK(std::strcmp(s.c_str(), raw_initial) == 0);

    s.append(stl::String{""});
    CHECK(s.size() == size);
    CHECK(s.c_str() == ptr);
    CHECK(std::strcmp(s.c_str(), raw_initial) == 0);

    s += "";
    CHECK(s.size() == size);
    CHECK(s.c_str() == ptr);
    CHECK(std::strcmp(s.c_str(), raw_initial) == 0);

    s += stl::String{""};
    CHECK(s.size() == size);
    CHECK(s.c_str() == ptr);
    CHECK(std::strcmp(s.c_str(), raw_initial) == 0);
}

static void test_append_string_with_inner_zero_char()
{
    stl::String s1("a");
    s1.push_back('\0');
    s1.push_back('b');  // size 3，内容 a \0 b
    CHECK(s1.size() == 3U);
    CHECK(std::memcmp(s1.c_str(), "a\0b", 4U) == 0);

    stl::String s2("x");
    s2.append(s1);  // String 重载：size 4，内容 x a \0 b
    CHECK(s2.size() == 4U);
    CHECK(std::memcmp(s2.c_str(), "xa\0b", 5U) == 0);

    stl::String s3("x");
    s3.append(s1.c_str());  // const char* 重载：size 2，内容 x a（C 串语义）
    CHECK(s3.size() == 2U);
    CHECK(std::memcmp(s3.c_str(), "xa", 3U) == 0);

    s1.append(s1);  // String 重载：自引用 + 内嵌 '\0'：size 6，内容 a \0 b a \0 b
    CHECK(s1.size() == 6U);
    CHECK(std::memcmp(s1.c_str(), "a\0ba\0b", 7U) == 0);

    s1.append(s1.c_str());  // const char* 重载：自引用 + 内嵌 '\0'：size 7，内容 a \0 b a \0 b a
    CHECK(s1.size() == 7U);
    CHECK(std::memcmp(s1.c_str(), "a\0ba\0ba", 8U) == 0);
}

static void test_append_after_reserve(const char* raw_initial, std::size_t raw_length)
{
    constexpr char test_str[] = "abcdefghijklmnopqrstuvwxyz0123456789";
    constexpr std::size_t test_str_length = sizeof(test_str) - 1;

    std::vector<char> raw_cat;
    std::size_t raw_cat_length = raw_length + test_str_length;
    raw_cat.resize(raw_cat_length + 1);
    std::memcpy(raw_cat.data(), raw_initial, raw_length);
    std::memcpy(raw_cat.data() + raw_length, test_str, test_str_length);
    raw_cat[raw_cat_length] = '\0';

    // 测试 append(const char* str)
    {
        stl::String s(raw_initial);
        s.reserve(raw_cat_length);
        auto ptr = s.c_str();

        s.append(test_str);
        CHECK_EQ(s.c_str(), ptr);
        CHECK_EQ(s.size(), raw_cat_length);
        CHECK(s.size() <= s.capacity());
        CHECK(std::memcmp(s.c_str(), raw_cat.data(), raw_cat_length + 1) == 0);
    }

    // 测试 append(const String& other)
    {
        stl::String s(raw_initial);
        s.reserve(raw_cat_length);
        auto ptr = s.c_str();

        s.append(stl::String(test_str, test_str_length));
        CHECK_EQ(s.c_str(), ptr);
        CHECK_EQ(s.size(), raw_cat_length);
        CHECK(s.size() <= s.capacity());
        CHECK(std::memcmp(s.c_str(), raw_cat.data(), raw_cat_length + 1) == 0);
    }

    // 测试 operator+=(const char* str)
    {
        stl::String s(raw_initial);
        s.reserve(raw_cat_length);
        auto ptr = s.c_str();

        s += test_str;
        CHECK_EQ(s.c_str(), ptr);
        CHECK_EQ(s.size(), raw_cat_length);
        CHECK(s.size() <= s.capacity());
        CHECK(std::memcmp(s.c_str(), raw_cat.data(), raw_cat_length + 1) == 0);
    }

    // 测试 operator+=(const String& other)
    {
        stl::String s(raw_initial);
        s.reserve(raw_cat_length);
        auto ptr = s.c_str();

        s += stl::String(test_str, test_str_length);
        CHECK_EQ(s.c_str(), ptr);
        CHECK_EQ(s.size(), raw_cat_length);
        CHECK(s.size() <= s.capacity());
        CHECK(std::memcmp(s.c_str(), raw_cat.data(), raw_cat_length + 1) == 0);
    }
}

static void test_self_append(const char* raw)
{
    std::size_t raw_length = std::strlen(raw);

    // 自拼接结果
    std::vector<char> raw_cat;
    std::size_t raw_cat_length = raw_length * 2;
    raw_cat.resize(raw_cat_length + 1);
    std::memcpy(raw_cat.data(), raw, raw_length);
    std::memcpy(raw_cat.data() + raw_length, raw, raw_length);
    raw_cat[raw_cat_length] = '\0';

    // s.append(s)
    {
        // 扩容情形
        stl::String s1(raw);
        s1.append(s1);
        CHECK_EQ(s1.size(), raw_cat_length);
        CHECK(s1.size() <= s1.capacity());
        CHECK(std::memcmp(s1.c_str(), raw_cat.data(), raw_cat_length + 1) == 0);

        // 不扩容情形
        stl::String s2(raw);
        s2.reserve(raw_cat_length);
        auto ptr2 = s2.c_str();
        s2.append(s2);
        CHECK_EQ(s2.c_str(), ptr2);
        CHECK_EQ(s2.size(), raw_cat_length);
        CHECK(s2.size() <= s2.capacity());
        CHECK(std::memcmp(s2.c_str(), raw_cat.data(), raw_cat_length + 1) == 0);
    }

    // s.append(s.c_str())
    {
        // 扩容情形
        stl::String s1(raw);
        s1.append(s1.c_str());
        CHECK_EQ(s1.size(), raw_cat_length);
        CHECK(s1.size() <= s1.capacity());
        CHECK(std::memcmp(s1.c_str(), raw_cat.data(), raw_cat_length + 1) == 0);

        // 不扩容情形
        stl::String s2(raw);
        s2.reserve(raw_cat_length);
        auto ptr2 = s2.c_str();
        s2.append(s2.c_str());
        CHECK_EQ(s2.c_str(), ptr2);
        CHECK_EQ(s2.size(), raw_cat_length);
        CHECK(s2.size() <= s2.capacity());
        CHECK(std::memcmp(s2.c_str(), raw_cat.data(), raw_cat_length + 1) == 0);
    }

    // s += s
    {
        // 扩容情形
        stl::String s1(raw);
        s1 += s1;
        CHECK_EQ(s1.size(), raw_cat_length);
        CHECK(s1.size() <= s1.capacity());
        CHECK(std::memcmp(s1.c_str(), raw_cat.data(), raw_cat_length + 1) == 0);

        // 不扩容情形
        stl::String s2(raw);
        s2.reserve(raw_cat_length);
        auto ptr2 = s2.c_str();
        s2 += s2;
        CHECK_EQ(s2.c_str(), ptr2);
        CHECK_EQ(s2.size(), raw_cat_length);
        CHECK(s2.size() <= s2.capacity());
        CHECK(std::memcmp(s2.c_str(), raw_cat.data(), raw_cat_length + 1) == 0);
    }

    // s += s.c_str()
    {
        // 扩容情形
        stl::String s1(raw);
        s1 += s1.c_str();
        CHECK_EQ(s1.size(), raw_cat_length);
        CHECK(s1.size() <= s1.capacity());
        CHECK(std::memcmp(s1.c_str(), raw_cat.data(), raw_cat_length + 1) == 0);

        // 不扩容情形
        stl::String s2(raw);
        s2.reserve(raw_cat_length);
        auto ptr2 = s2.c_str();
        s2 += s2.c_str();
        CHECK_EQ(s2.c_str(), ptr2);
        CHECK_EQ(s2.size(), raw_cat_length);
        CHECK(s2.size() <= s2.capacity());
        CHECK(std::memcmp(s2.c_str(), raw_cat.data(), raw_cat_length + 1) == 0);
    }

    // 拼接后 2/3 部分的结果
    std::vector<char> raw_cat2;
    std::size_t k = raw_length / 3;
    std::size_t raw_cat2_length = raw_length + raw_length - k;
    raw_cat2.resize(raw_cat2_length + 1);
    std::memcpy(raw_cat2.data(), raw, raw_length);
    std::memcpy(raw_cat2.data() + raw_length, &raw[k], raw_length - k);
    raw_cat2[raw_cat2_length] = '\0';

    // s.append(s.c_str() + k)
    {
        // 扩容情形
        stl::String s1(raw);
        s1.append(s1.c_str() + k);
        CHECK_EQ(s1.size(), raw_cat2_length);
        CHECK(s1.size() <= s1.capacity());
        CHECK(std::memcmp(s1.c_str(), raw_cat2.data(), raw_cat2_length + 1) == 0);

        // 不扩容情形
        stl::String s2(raw);
        s2.reserve(raw_cat2_length);
        auto ptr2 = s2.c_str();
        s2.append(s2.c_str() + k);
        CHECK_EQ(s2.c_str(), ptr2);
        CHECK_EQ(s2.size(), raw_cat2_length);
        CHECK(s2.size() <= s2.capacity());
        CHECK(std::memcmp(s2.c_str(), raw_cat2.data(), raw_cat2_length + 1) == 0);
    }

    // s += (s.c_str() + k)
    {
        // 扩容情形
        stl::String s1(raw);
        s1 += (s1.c_str() + k);
        CHECK_EQ(s1.size(), raw_cat2_length);
        CHECK(s1.size() <= s1.capacity());
        CHECK(std::memcmp(s1.c_str(), raw_cat2.data(), raw_cat2_length + 1) == 0);

        // 不扩容情形
        stl::String s2(raw);
        s2.reserve(raw_cat2_length);
        auto ptr2 = s2.c_str();
        s2 += s2.c_str() + k;
        CHECK_EQ(s2.c_str(), ptr2);
        CHECK_EQ(s2.size(), raw_cat2_length);
        CHECK(s2.size() <= s2.capacity());
        CHECK(std::memcmp(s2.c_str(), raw_cat2.data(), raw_cat2_length + 1) == 0);
    }
}

static void test_chain_append()
{
    stl::String s("test_");
    s.append("123")
        .append(stl::String{"456"})
        .append("789")
        .append(stl::String{"abc"})
        .append("<=>")
        .append(stl::String{"test"});

    constexpr char test_str[] = "test_123456789abc<=>test";

    CHECK_EQ(s.size(), sizeof(test_str) - 1);
    CHECK(s.size() <= s.capacity());
    CHECK(std::memcmp(s.c_str(), test_str, sizeof(test_str)) == 0);
}

static_assert(std::is_same_v<decltype(std::declval<const stl::String&>().compare(
                                 std::declval<const stl::String&>())),
                             int>);
static_assert(
    noexcept(std::declval<const stl::String&>().compare(std::declval<const stl::String&>())));

static_assert(
    std::is_same_v<
        decltype(std::declval<const stl::String&>() == std::declval<const stl::String&>()), bool>);
static_assert(noexcept(std::declval<const stl::String&>() == std::declval<const stl::String&>()));
static_assert(noexcept(std::declval<const stl::String&>() != std::declval<const stl::String&>()));
static_assert(noexcept(std::declval<const stl::String&>() < std::declval<const stl::String&>()));
static_assert(noexcept(std::declval<const stl::String&>() <= std::declval<const stl::String&>()));
static_assert(noexcept(std::declval<const stl::String&>() > std::declval<const stl::String&>()));
static_assert(noexcept(std::declval<const stl::String&>() >= std::declval<const stl::String&>()));

static_assert(std::is_same_v<decltype(std::declval<const stl::String&>() +
                                      std::declval<const stl::String&>()),
                             stl::String>);
static_assert(!noexcept(std::declval<const stl::String&>() + std::declval<const stl::String&>()));

static_assert(
    std::is_same_v<decltype(std::declval<std::ostream&>() << std::declval<const stl::String&>()),
                   std::ostream&>);
static_assert(!noexcept(std::declval<std::ostream&>() << std::declval<const stl::String&>()));
static_assert(
    std::is_same_v<decltype(std::declval<std::istream&>() >> std::declval<stl::String&>()),
                   std::istream&>);
static_assert(!noexcept(std::declval<std::istream&>() >> std::declval<stl::String&>()));

// 验证一对字符串的全部六种关系：expected < 0 / == 0 / > 0。
static void check_relation(const stl::String& lhs, const stl::String& rhs, int expected)
{
    const int cmp = lhs.compare(rhs);
    CHECK_EQ(cmp < 0, expected < 0);
    CHECK_EQ(cmp == 0, expected == 0);
    CHECK_EQ(cmp > 0, expected > 0);

    CHECK_EQ(lhs == rhs, expected == 0);
    CHECK_EQ(lhs != rhs, expected != 0);
    CHECK_EQ(lhs < rhs, expected < 0);
    CHECK_EQ(lhs <= rhs, expected <= 0);
    CHECK_EQ(lhs > rhs, expected > 0);
    CHECK_EQ(lhs >= rhs, expected >= 0);

    // 反向关系也检查，顺便覆盖两个操作数倒置。
    CHECK_EQ(rhs == lhs, expected == 0);
    CHECK_EQ(rhs != lhs, expected != 0);
    CHECK_EQ(rhs < lhs, expected > 0);
    CHECK_EQ(rhs <= lhs, expected >= 0);
    CHECK_EQ(rhs > lhs, expected < 0);
    CHECK_EQ(rhs >= lhs, expected <= 0);
}

static void test_compare()
{
    stl::String a("abc");
    stl::String b("abd");
    stl::String prefix("ab");
    stl::String same("abc");
    stl::String empty;

    CHECK_EQ(a.compare(same), 0);
    CHECK_EQ(a.compare(a), 0);
    CHECK(a.compare(b) < 0);
    CHECK(b.compare(a) > 0);
    CHECK(prefix.compare(a) < 0);
    CHECK(a.compare(prefix) > 0);
    CHECK_EQ(empty.compare(empty), 0);
    CHECK(empty.compare(a) < 0);
    CHECK(a.compare(empty) > 0);

    // C 字符串通过隐式 String 转换参与比较。
    CHECK_EQ(a.compare("abc"), 0);
    CHECK(a.compare("abd") < 0);
    CHECK(a.compare("abb") > 0);
    CHECK(a.compare("ab") > 0);
    CHECK(a.compare("abcd") < 0);
    CHECK_EQ(empty.compare(""), 0);

    // 内嵌 '\0' 参与比较。
    stl::String z1("a");
    z1.push_back('\0');
    z1.push_back('b');
    stl::String z2 = z1;
    stl::String z3("a");
    z3.push_back('\0');
    z3.push_back('c');
    stl::String plain("a");

    CHECK_EQ(z1.compare(z2), 0);
    CHECK(z1.compare(z3) < 0);
    CHECK(z3.compare(z1) > 0);
    CHECK(plain.compare(z1) < 0);
    CHECK(z1.compare(plain) > 0);
    CHECK(z1.compare("a") > 0);
    CHECK(z1.compare("ab") < 0);

    // compare 不应修改操作数。
    CHECK(a == "abc");
    CHECK_EQ(a.size(), 3U);
}

static void test_relational_operators()
{
    stl::String a("abc");
    stl::String b("abd");
    stl::String prefix("ab");
    stl::String longer("abcd");
    stl::String same("abc");
    stl::String empty;

    check_relation(a, same, 0);
    check_relation(a, b, -1);
    check_relation(prefix, a, -1);
    check_relation(a, longer, -1);
    check_relation(empty, empty, 0);
    check_relation(empty, a, -1);
    check_relation(a, empty, 1);

    // 自身关系。
    CHECK(a == a);
    CHECK(!(a != a));
    CHECK(!(a < a));
    CHECK(a <= a);
    CHECK(!(a > a));
    CHECK(a >= a);

    // C 字符串在左右两侧都要能工作。
    CHECK(a == "abc");
    CHECK("abc" == a);
    CHECK(!(a != "abc"));
    CHECK(!("abc" != a));
    CHECK(a != "abd");
    CHECK("abd" != a);
    CHECK(a < "abd");
    CHECK("abb" < a);
    CHECK(a <= "abc");
    CHECK("abc" <= a);
    CHECK(b > "abc");
    CHECK("abd" > a);
    CHECK(a >= "abc");
    CHECK("abc" >= a);

    CHECK(empty == "");
    CHECK("" == empty);
    CHECK(!(empty != ""));
    CHECK(empty < "a");
    CHECK("a" > empty);
    CHECK(empty <= "a");
    CHECK("a" >= empty);

    // 内嵌 '\0'：大小和字节都必须参与比较。
    stl::String z1("a");
    z1.push_back('\0');
    z1.push_back('b');
    stl::String z2 = z1;
    stl::String z3("a");
    z3.push_back('\0');
    z3.push_back('c');
    stl::String plain("a");

    check_relation(z1, z2, 0);
    check_relation(z1, z3, -1);
    check_relation(z3, z1, 1);
    check_relation(plain, z1, -1);
    check_relation(z1, plain, 1);

    CHECK(z1 == z2);
    CHECK(z1 != z3);
    CHECK(plain < z1);
    CHECK(z1 > plain);

    CHECK(z1 != "a");
    CHECK(!(z1 == "a"));
    CHECK("a" != z1);
    CHECK("a" < z1);
    CHECK(z1 > "a");
    CHECK(z1 < "ab");
    CHECK("ab" > z1);
    CHECK(z1 <= "ab");
    CHECK("ab" >= z1);
}

static void test_operator_plus()
{
    stl::String a("abc");
    stl::String b("def");
    stl::String empty;

    stl::String c = a + b;
    CHECK_EQ(c.size(), 6U);
    CHECK(c == "abcdef");
    CHECK(a == "abc");
    CHECK(b == "def");

    CHECK((a + empty) == a);
    CHECK((empty + a) == a);
    CHECK((empty + empty).empty());
    CHECK((empty + "x") == "x");
    CHECK(("x" + empty) == "x");

    CHECK((a + "def") == "abcdef");
    CHECK(("abc" + b) == "abcdef");

    stl::String self = a + a;
    CHECK(self == "abcabc");
    CHECK(a == "abc");

    stl::String chain = a + b + a;
    CHECK(chain == "abcdefabc");

    stl::String moved_src("abc");
    stl::String moved = std::move(moved_src) + b;
    CHECK(moved == "abcdef");
    CHECK(moved_src.empty());

    // C 字符串中的内嵌 '\0' 按 C 串语义截断。
    stl::String cstr = stl::String("x") + "a\0b";
    CHECK_EQ(cstr.size(), 2U);
    CHECK(cstr == "xa");

    // String 中的内嵌 '\0' 按 size_ 完整保留。
    stl::String lhs("a");
    lhs.push_back('\0');
    lhs.push_back('b');
    stl::String rhs("c");
    rhs.push_back('\0');
    rhs.push_back('d');

    stl::String combined = lhs + rhs;
    const char expected_combined[] = {'a', '\0', 'b', 'c', '\0', 'd', '\0'};
    CHECK_EQ(combined.size(), 6U);
    CHECK(std::memcmp(combined.c_str(), expected_combined, sizeof(expected_combined)) == 0);
    CHECK_EQ(lhs.size(), 3U);
    CHECK(std::memcmp(lhs.c_str(), "a\0b", 4U) == 0);
    CHECK_EQ(rhs.size(), 3U);
    CHECK(std::memcmp(rhs.c_str(), "c\0d", 4U) == 0);

    stl::String doubled = lhs + lhs;
    const char expected_doubled[] = {'a', '\0', 'b', 'a', '\0', 'b', '\0'};
    CHECK_EQ(doubled.size(), 6U);
    CHECK(std::memcmp(doubled.c_str(), expected_doubled, sizeof(expected_doubled)) == 0);
    CHECK_EQ(lhs.size(), 3U);
}

static void test_operator_output()
{
    stl::String s("abc");
    std::ostringstream os;
    CHECK(&(os << s) == &os);
    const std::string out = os.str();
    CHECK_EQ(out.size(), s.size());
    CHECK(std::memcmp(out.data(), "abc", 3U) == 0);

    stl::String empty;
    std::ostringstream os_empty;
    os_empty << empty;
    CHECK(os_empty.str().empty());

    stl::String t("a");
    t.push_back('\0');
    t.push_back('b');
    std::ostringstream os_inner;
    os_inner << t;
    const std::string out_inner = os_inner.str();
    CHECK_EQ(out_inner.size(), t.size());
    CHECK(std::memcmp(out_inner.data(), t.c_str(), t.size()) == 0);

    std::ostringstream os_chain;
    os_chain << s << t;
    const std::string out_chain = os_chain.str();
    const char expected_chain[] = {'a', 'b', 'c', 'a', '\0', 'b'};
    CHECK_EQ(out_chain.size(), sizeof(expected_chain));
    CHECK(std::memcmp(out_chain.data(), expected_chain, sizeof(expected_chain)) == 0);
}

static void test_operator_input()
{
    std::istringstream is("  abc  def");
    stl::String a("old");
    stl::String b("old2");

    CHECK(&(is >> a) == &is);
    CHECK(a == "abc");
    CHECK_EQ(a.size(), 3U);
    CHECK_EQ(is.peek(), ' ');  // 分隔符未被消费

    is >> b;
    CHECK(b == "def");
    CHECK(!is.fail());  // 读到 token 后遇 EOF，只置 eofbit
    CHECK(is.eof());

    std::istringstream is_tabs("\t\nabc\tdef");
    stl::String ta("old");
    stl::String tb("old");
    is_tabs >> ta >> tb;
    CHECK(ta == "abc");
    CHECK(tb == "def");
    CHECK(!is_tabs.fail());

    std::istringstream is_space("abc   ");
    stl::String space_target("old");
    is_space >> space_target;
    CHECK(space_target == "abc");
    CHECK(!is_space.fail());
    CHECK(!is_space.eof());
    CHECK_EQ(is_space.peek(), ' ');

    std::istringstream is_eof("abc");
    stl::String eof_target("old");
    is_eof >> eof_target;
    CHECK(eof_target == "abc");
    CHECK(!is_eof.fail());
    CHECK(is_eof.eof());
}

static void test_operator_input_failure()
{
    // 空输入：无 token，目标保持原值。
    std::istringstream empty("");
    stl::String s("old");
    empty >> s;
    CHECK(empty.fail());
    CHECK(s == "old");

    // 只有空白：仍无 token。
    std::istringstream spaces(" \t\n");
    stl::String t("old");
    spaces >> t;
    CHECK(spaces.fail());
    CHECK(t == "old");

    // 第二个 token 缺失：第一个替换成功，第二个目标不变。
    std::istringstream trailing("abc   ");
    stl::String a("oldA");
    stl::String b("oldB");
    trailing >> a;
    CHECK(a == "abc");
    trailing >> b;
    CHECK(trailing.fail());
    CHECK(b == "oldB");

    // noskipws：前导空白不被跳过，无 token。
    std::istringstream no_skip("  abc");
    no_skip >> std::noskipws;
    stl::String n("old");
    no_skip >> n;
    CHECK(no_skip.fail());
    CHECK(n == "old");

    // 预置 failbit：sentry 失败，目标不变。
    std::istringstream pre("abc");
    pre.setstate(std::ios_base::failbit);
    stl::String p("old");
    pre >> p;
    CHECK(pre.fail());
    CHECK(p == "old");

    // 预置 badbit：目标不变，badbit 保留。
    std::istringstream bad("abc");
    bad.setstate(std::ios_base::badbit);
    stl::String bt("old");
    bad >> bt;
    CHECK(bad.bad());
    CHECK(bt == "old");

    // 失败时目标即使含内嵌 '\0' 也保持原值。
    stl::String z("x");
    z.push_back('\0');
    z.push_back('y');
    std::istringstream empty_for_z("");
    empty_for_z >> z;
    CHECK(empty_for_z.fail());
    CHECK_EQ(z.size(), 3U);
    CHECK(std::memcmp(z.c_str(), "x\0y", 4U) == 0);
}

static void test_operator_input_inner_zero()
{
    const std::string raw("a\0b", 3);
    std::istringstream is(raw);
    stl::String s("old");
    is >> s;
    CHECK(!is.fail());
    CHECK(is.eof());
    CHECK_EQ(s.size(), raw.size());
    CHECK(std::memcmp(s.c_str(), raw.data(), raw.size()) == 0);

    const std::string raw_with_space("a\0b ", 4);
    std::istringstream is_space(raw_with_space);
    stl::String t("old");
    is_space >> t;
    CHECK(!is_space.fail());
    CHECK(!is_space.eof());
    CHECK_EQ(t.size(), 3U);
    CHECK(std::memcmp(t.c_str(), raw_with_space.data(), 3U) == 0);
    CHECK_EQ(is_space.peek(), ' ');
}

static_assert(std::is_same_v<stl::String::value_type, char>);
static_assert(std::is_same_v<stl::String::size_type, std::size_t>);
static_assert(std::is_same_v<stl::String::difference_type, std::ptrdiff_t>);
static_assert(std::is_same_v<stl::String::reference, char&>);
static_assert(std::is_same_v<stl::String::const_reference, const char&>);
static_assert(std::is_same_v<stl::String::pointer, char*>);
static_assert(std::is_same_v<stl::String::const_pointer, const char*>);
static_assert(std::is_same_v<stl::String::iterator, char*>);
static_assert(std::is_same_v<stl::String::const_iterator, const char*>);
static_assert(std::is_same_v<stl::String::reverse_iterator, std::reverse_iterator<char*>>);
static_assert(
    std::is_same_v<stl::String::const_reverse_iterator, std::reverse_iterator<const char*>>);

static_assert(std::is_convertible_v<stl::String::iterator, stl::String::const_iterator>);
static_assert(!std::is_convertible_v<stl::String::const_iterator, stl::String::iterator>);

static_assert(std::is_same_v<std::iterator_traits<stl::String::iterator>::iterator_category,
                             std::random_access_iterator_tag>);
static_assert(std::is_same_v<std::iterator_traits<stl::String::iterator>::value_type, char>);
static_assert(
    std::is_same_v<std::iterator_traits<stl::String::iterator>::difference_type, std::ptrdiff_t>);

static_assert(
    std::is_same_v<decltype(std::declval<stl::String&>().begin()), stl::String::iterator>);
static_assert(std::is_same_v<decltype(std::declval<const stl::String&>().begin()),
                             stl::String::const_iterator>);
static_assert(
    std::is_same_v<decltype(std::declval<stl::String&>().cbegin()), stl::String::const_iterator>);
static_assert(
    std::is_same_v<decltype(std::declval<stl::String&>().rbegin()), stl::String::reverse_iterator>);
static_assert(std::is_same_v<decltype(std::declval<const stl::String&>().rbegin()),
                             stl::String::const_reverse_iterator>);
static_assert(std::is_same_v<decltype(std::declval<stl::String&>().data()), char*>);
static_assert(std::is_same_v<decltype(std::declval<const stl::String&>().data()), const char*>);
static_assert(std::is_same_v<decltype(std::declval<stl::String&>().front()), char&>);
static_assert(std::is_same_v<decltype(std::declval<const stl::String&>().front()), const char&>);
static_assert(std::is_same_v<decltype(std::declval<stl::String&>().back()), char&>);
static_assert(std::is_same_v<decltype(std::declval<const stl::String&>().back()), const char&>);

static_assert(noexcept(std::declval<stl::String&>().begin()));
static_assert(noexcept(std::declval<const stl::String&>().begin()));
static_assert(noexcept(std::declval<stl::String&>().end()));
static_assert(noexcept(std::declval<const stl::String&>().end()));
static_assert(noexcept(std::declval<stl::String&>().rbegin()));
static_assert(noexcept(std::declval<const stl::String&>().rbegin()));
static_assert(noexcept(std::declval<stl::String&>().rend()));
static_assert(noexcept(std::declval<const stl::String&>().rend()));
static_assert(noexcept(std::declval<stl::String&>().data()));
static_assert(noexcept(std::declval<const stl::String&>().data()));
static_assert(noexcept(std::declval<stl::String&>().front()));
static_assert(noexcept(std::declval<stl::String&>().back()));
static_assert(noexcept(std::declval<stl::String&>().pop_back()));

static void test_iterator_roundtrip(const char* raw)
{
    stl::String s(raw);

    CHECK_EQ(s.begin(), s.data());
    CHECK_EQ(s.end(), s.data() + s.size());
    CHECK_EQ(s.end() - s.begin(), static_cast<std::ptrdiff_t>(s.size()));
    CHECK(std::equal(s.begin(), s.end(), raw));

    for (std::size_t i = 0; i < s.size(); ++i) {
        CHECK_EQ(*(s.rbegin() + static_cast<std::ptrdiff_t>(i)), raw[s.size() - 1 - i]);
    }
    CHECK_EQ(*s.rbegin(), raw[s.size() - 1]);
    CHECK_EQ(*(s.end() - 1), raw[s.size() - 1]);
}

static void test_iterator_forward()
{
    stl::String s("abc");

    CHECK_EQ(s.begin(), s.data());
    CHECK_EQ(s.end(), s.data() + s.size());
    CHECK_EQ(s.end(), s.c_str() + s.size());
    CHECK_EQ(s.begin() + 1, s.data() + 1);
    CHECK_EQ(s.begin()[1], 'b');
    CHECK_EQ(*(s.end() - 1), 'c');
    CHECK_EQ(s.end() - s.begin(), static_cast<std::ptrdiff_t>(s.size()));
    CHECK_EQ(std::distance(s.begin(), s.end()), static_cast<std::ptrdiff_t>(s.size()));
    CHECK(s.begin() < s.end());
    CHECK(s.begin() != s.end());

    CHECK_EQ(s.cbegin(), s.begin());
    CHECK_EQ(s.cend(), s.end());

    const stl::String& cs = s;
    CHECK_EQ(cs.begin(), s.c_str());
    CHECK_EQ(cs.end(), s.c_str() + s.size());
    CHECK_EQ(cs.cbegin(), cs.begin());
    CHECK_EQ(cs.cend(), cs.end());

    stl::String empty;
    CHECK(empty.begin() == empty.end());
    CHECK(empty.cbegin() == empty.cend());
    CHECK(empty.rbegin() == empty.rend());
    CHECK(empty.crbegin() == empty.crend());
    CHECK_EQ(empty.end() - empty.begin(), 0);
    CHECK_EQ(std::distance(empty.begin(), empty.end()), 0);
    CHECK_EQ(empty.data()[0], '\0');
    CHECK_EQ(empty.data(), empty.begin());
}

static void test_range_for()
{
    stl::String s("abc");
    for (char& c : s) {
        c = static_cast<char>(c - 'a' + 'A');
    }
    CHECK(s == "ABC");

    const stl::String& cs = s;
    std::size_t count = 0;
    for (const char& c : cs) {
        CHECK(c >= 'A' && c <= 'C');
        ++count;
    }
    CHECK_EQ(count, 3U);

    count = 0;
    for (char c : s) {
        (void)c;
        ++count;
    }
    CHECK_EQ(count, 3U);

    stl::String empty;
    count = 0;
    for (char c : empty) {
        (void)c;
        ++count;
    }
    CHECK_EQ(count, 0U);
}

static void test_iterator_reverse()
{
    stl::String s("abc");

    CHECK_EQ(*s.rbegin(), 'c');
    CHECK_EQ(*(s.rbegin() + 1), 'b');
    CHECK_EQ(s.rbegin().base(), s.end());
    CHECK_EQ(s.rend().base(), s.begin());
    CHECK_EQ(std::distance(s.rbegin(), s.rend()), static_cast<std::ptrdiff_t>(s.size()));

    const std::vector<char> reversed(s.rbegin(), s.rend());
    check_bytes(reversed, {'c', 'b', 'a'});

    std::vector<char> looped;
    for (auto it = s.rbegin(); it != s.rend(); ++it) {
        looped.push_back(*it);
    }
    check_bytes(looped, {'c', 'b', 'a'});

    const stl::String& cs = s;
    CHECK_EQ(*cs.rbegin(), 'c');
    CHECK_EQ(cs.crbegin(), cs.rbegin());
    CHECK_EQ(cs.crend(), cs.rend());

    stl::String empty;
    CHECK(empty.rbegin() == empty.rend());
    CHECK(empty.crbegin() == empty.crend());

    stl::String z("a");
    z.push_back('\0');
    z.push_back('b');
    const std::vector<char> zr(z.rbegin(), z.rend());
    check_bytes(zr, {'b', '\0', 'a'});
}

static void test_std_iterator_helpers()
{
    stl::String s("abc");

    CHECK_EQ(std::begin(s), s.begin());
    CHECK_EQ(std::end(s), s.end());
    CHECK_EQ(std::cbegin(s), s.cbegin());
    CHECK_EQ(std::cend(s), s.cend());
    CHECK_EQ(std::rbegin(s), s.rbegin());
    CHECK_EQ(std::rend(s), s.rend());
    CHECK_EQ(std::crbegin(s), s.crbegin());
    CHECK_EQ(std::crend(s), s.crend());
    CHECK_EQ(std::size(s), s.size());
    CHECK_EQ(std::data(s), s.data());
    CHECK(!std::empty(s));
    CHECK(std::empty(stl::String{}));

    const stl::String& cs = s;
    CHECK_EQ(std::begin(cs), cs.begin());
    CHECK_EQ(std::end(cs), cs.end());
    CHECK_EQ(std::cbegin(cs), cs.cbegin());
    CHECK_EQ(std::cend(cs), cs.cend());
    CHECK_EQ(std::rbegin(cs), cs.rbegin());
    CHECK_EQ(std::crbegin(cs), cs.crbegin());
    CHECK_EQ(std::data(cs), cs.data());
    CHECK_EQ(std::size(cs), cs.size());
}

static void test_iterator_algorithms()
{
    stl::String s("cba");

    std::sort(s.begin(), s.end());
    CHECK(s == "abc");

    std::reverse(s.begin(), s.end());
    CHECK(s == "cba");

    auto it = std::find(s.begin(), s.end(), 'b');
    CHECK(it != s.end());
    CHECK_EQ(*it, 'b');
    CHECK_EQ(it - s.begin(), static_cast<std::ptrdiff_t>(1));
    CHECK_EQ(std::distance(s.begin(), s.end()), static_cast<std::ptrdiff_t>(s.size()));

    std::vector<char> copied(s.size());
    std::copy(s.begin(), s.end(), copied.begin());
    CHECK(std::memcmp(copied.data(), s.c_str(), s.size()) == 0);

    std::vector<char> reversed;
    std::reverse_copy(s.begin(), s.end(), std::back_inserter(reversed));
    CHECK_EQ(reversed.size(), 3U);
    CHECK_EQ(reversed[0], 'a');
    CHECK_EQ(reversed[1], 'b');
    CHECK_EQ(reversed[2], 'c');

    // 算法必须看到内嵌 '\0'，不能把它当字符串结尾。
    stl::String z("b");
    z.push_back('\0');
    z.push_back('a');
    auto zero = std::find(z.begin(), z.end(), '\0');
    CHECK(zero != z.end());
    CHECK_EQ(zero - z.begin(), static_cast<std::ptrdiff_t>(1));
    CHECK_EQ(std::distance(z.begin(), z.end()), static_cast<std::ptrdiff_t>(3));

    std::sort(z.begin(), z.end());
    CHECK_EQ(z.size(), 3U);
    CHECK_EQ(z.data()[0], '\0');
    CHECK_EQ(z.data()[1], 'a');
    CHECK_EQ(z.data()[2], 'b');
    CHECK_EQ(z.data()[3], '\0');

    std::vector<char> zcopied(z.size());
    std::copy(z.begin(), z.end(), zcopied.begin());
    CHECK(std::memcmp(zcopied.data(), z.data(), z.size()) == 0);
}

static void test_data_front_back()
{
    stl::String s("abc");

    CHECK_EQ(s.data(), s.c_str());
    CHECK_EQ(s.data(), s.begin());
    CHECK_EQ(s.data()[s.size()], '\0');
    CHECK_EQ(s.front(), 'a');
    CHECK_EQ(s.back(), 'c');
    CHECK_EQ(&s.front(), &s[0]);
    CHECK_EQ(&s.back(), &s[s.size() - 1]);

    s.data()[1] = 'X';
    CHECK(s == "aXc");
    s.front() = 'A';
    s.back() = 'C';
    CHECK(s == "AXC");

    const stl::String& cs = s;
    CHECK_EQ(cs.data(), cs.c_str());
    CHECK_EQ(cs.data()[cs.size()], '\0');
    CHECK_EQ(cs.front(), 'A');
    CHECK_EQ(cs.back(), 'C');
    CHECK_EQ(&cs.front(), &cs[0]);
    CHECK_EQ(&cs.back(), &cs[cs.size() - 1]);

    stl::String empty;
    CHECK(empty.data() != nullptr);
    CHECK_EQ(empty.data()[0], '\0');

    stl::String long_s(kLongRawStr);
    CHECK_EQ(long_s.data()[long_s.size()], '\0');
    CHECK_EQ(long_s.front(), kLongRawStr[0]);
    CHECK_EQ(long_s.back(), kLongRawStr[kLongRawStrLength - 1]);
    CHECK_EQ(&long_s.front(), &long_s[0]);
    CHECK_EQ(&long_s.back(), &long_s[long_s.size() - 1]);
}

static void test_string_npos()
{
    static_assert(stl::String::npos == static_cast<std::size_t>(-1));
    static_assert(stl::String::npos == std::numeric_limits<std::size_t>::max());
}

static void test_string_literals()
{
    using namespace stl::string_literals;

    static_assert(std::is_same_v<decltype("abc"_s), stl::String>);
    static_assert(std::is_same_v<decltype("a\0b"_s), stl::String>);

    {
        using namespace std::string_literals;
        static_assert(std::is_same_v<decltype("abc"s), std::string>);
        const std::string std_s = "abc"s;
        CHECK_EQ(std_s.size(), 3U);
    }

    stl::String empty = ""_s;
    CHECK(empty.empty());
    CHECK_EQ(empty.capacity(), kLocalCapacity);
    CHECK_EQ(empty.c_str()[0], '\0');

    stl::String s = "abc"_s;
    check_string_bytes(s, "abc", 3U);
    CHECK_EQ(s.capacity(), kLocalCapacity);

    stl::String z = "a\0b"_s;
    const char z_bytes[] = {'a', '\0', 'b'};
    check_string_bytes(z, z_bytes, sizeof(z_bytes));
    CHECK_EQ(z[1], '\0');
    CHECK_EQ(std::strlen(z.c_str()), 1U);

    stl::String long_s = "0123456789abcdef"_s;
    CHECK_EQ(long_s.size(), 16U);
    CHECK_EQ(long_s.capacity(), 16U);  // 长度构造：n > N 时精确分配
    check_string_bytes(long_s, "0123456789abcdef", 16U);

    stl::String copy(z);
    check_string_bytes(copy, z_bytes, sizeof(z_bytes));

    stl::String moved(std::move(copy));
    check_string_bytes(moved, z_bytes, sizeof(z_bytes));
    CHECK(copy.empty());
}

static void test_erase_index()
{
    {
        stl::String s("abcdef");
        const std::size_t cap = s.capacity();
        const char* ptr = s.c_str();
        stl::String& ret = s.erase(0, 2);
        CHECK(&ret == &s);
        check_string_bytes(s, "cdef", 4U);
        CHECK_EQ(s.capacity(), cap);
        CHECK_EQ(s.c_str(), ptr);  // 白盒：erase 不分配
    }
    {
        stl::String s("abcdef");
        s.erase(2, 2);
        check_string_bytes(s, "abef", 4U);
    }
    {
        stl::String s("abcdef");
        const std::size_t cap = s.capacity();
        const char* ptr = s.c_str();
        s.erase(1, 0);  // 用非零字面量，避免 erase(0, 0) 二义
        check_string_bytes(s, "abcdef", 6U);
        CHECK_EQ(s.capacity(), cap);
        CHECK_EQ(s.c_str(), ptr);  // 白盒：count == 0 不搬移、不失效
    }
    {
        stl::String s("abcdef");
        s.erase(3, 100);  // count 超过剩余长度，截断到末尾
        check_string_bytes(s, "abc", 3U);
    }
    {
        stl::String s("abcdef");
        s.erase(2, stl::String::npos);
        check_string_bytes(s, "ab", 2U);
    }
    {
        stl::String s("abcdef");
        s.erase();
        CHECK(s.empty());
        CHECK_EQ(s.c_str()[0], '\0');
    }
    {
        stl::String s("abcdef");
        s.erase(0, stl::String::npos);
        CHECK(s.empty());
        CHECK_EQ(s.c_str()[0], '\0');
    }
    {
        stl::String s("abc");
        s.erase(3, 1);  // offset == size()：no-op
        check_string_bytes(s, "abc", 3U);
    }
    {
        stl::String s;
        s.erase();
        CHECK(s.empty());
        CHECK_EQ(s.c_str()[0], '\0');
        s.erase(0, stl::String::npos);
        CHECK(s.empty());
        CHECK_EQ(s.c_str()[0], '\0');
    }
    {
        stl::String s("abc");
        const std::size_t cap = s.capacity();
        const char* ptr = s.c_str();
        bool threw = false;
        try {
            s.erase(4);
        }
        catch (const std::out_of_range&) {
            threw = true;
        }
        CHECK(threw);
        check_string_bytes(s, "abc", 3U);
        CHECK_EQ(s.capacity(), cap);
        CHECK_EQ(s.c_str(), ptr);
    }
    {
        stl::String s("abc");
        bool threw = false;
        try {
            s.erase(4, 0);
        }
        catch (const std::out_of_range&) {
            threw = true;
        }
        CHECK(threw);
        check_string_bytes(s, "abc", 3U);
    }
    {
        // 内嵌 '\0'
        const char raw[] = {'a', '\0', 'b', '\0', 'c'};
        stl::String s(raw, sizeof(raw));
        s.erase(1, 2);
        const char expected[] = {'a', '\0', 'c'};
        check_string_bytes(s, expected, sizeof(expected));
    }
    {
        // 堆串
        stl::String s(kLongRawStr);
        const std::size_t cap = s.capacity();
        const char* ptr = s.c_str();
        s.erase(10, 5);
        CHECK_EQ(s.size(), static_cast<std::size_t>(kLongRawStrLength) - 5);
        CHECK_EQ(s.capacity(), cap);
        CHECK_EQ(s.c_str(), ptr);  // 白盒：erase 不分配

        std::vector<char> expected;
        expected.insert(expected.end(), kLongRawStr, kLongRawStr + 10);
        expected.insert(expected.end(), kLongRawStr + 15, kLongRawStr + kLongRawStrLength);
        check_string_bytes(s, expected.data(), expected.size());
    }
}

static void test_erase_iterators()
{
    {
        stl::String s("abcdef");
        auto it = s.erase(s.begin() + 1);
        check_string_bytes(s, "acdef", 5U);
        CHECK_EQ(it, s.begin() + 1);
        CHECK_EQ(*it, 'c');
    }
    {
        stl::String s("abcdef");
        auto it = s.erase(s.end() - 1);
        check_string_bytes(s, "abcde", 5U);
        CHECK(it == s.end());
    }
    {
        stl::String s("abcdef");
        auto it = s.erase(s.begin() + 1, s.begin() + 4);
        check_string_bytes(s, "aef", 3U);
        CHECK_EQ(it, s.begin() + 1);
        CHECK_EQ(*it, 'e');
    }
    {
        stl::String s("abcdef");
        auto it = s.erase(s.begin() + 2, s.end());
        check_string_bytes(s, "ab", 2U);
        CHECK(it == s.end());
    }
    {
        stl::String s("abcdef");
        auto it = s.erase(s.begin() + 2, s.begin() + 2);
        check_string_bytes(s, "abcdef", 6U);
        CHECK_EQ(it, s.begin() + 2);
    }
    {
        stl::String s("abcdef");
        auto it = s.erase(s.begin(), s.end());
        CHECK(s.empty());
        CHECK_EQ(s.c_str()[0], '\0');
        CHECK(it == s.end());
    }
    {
        stl::String s("abcdef");
        auto it = s.erase(s.begin());
        check_string_bytes(s, "bcdef", 5U);
        CHECK_EQ(it, s.begin());
        CHECK_EQ(*it, 'b');
    }
    {
        const char raw[] = {'a', '\0', 'b', '\0', 'c'};
        stl::String s(raw, sizeof(raw));
        auto it = s.erase(s.begin() + 1, s.begin() + 3);
        const char expected[] = {'a', '\0', 'c'};
        check_string_bytes(s, expected, sizeof(expected));
        CHECK_EQ(it, s.begin() + 1);
        CHECK_EQ(*it, '\0');
    }
}

static void test_insert_index()
{
    {
        stl::String s("abc");
        stl::String& ret = s.insert(1, stl::String("XY"));
        CHECK(&ret == &s);
        check_string_bytes(s, "aXYbc", 5U);
        CHECK_EQ(s.capacity(), kLocalCapacity);
    }
    {
        stl::String s("abc");
        s.insert(0, "XY");
        check_string_bytes(s, "XYabc", 5U);
    }
    {
        stl::String s("abc");
        s.insert(s.size(), "XY");
        check_string_bytes(s, "abcXY", 5U);
    }
    {
        stl::String s;
        s.insert(0, "XY");
        check_string_bytes(s, "XY", 2U);
    }
    {
        stl::String s;
        const char raw[] = {'x', '\0', 'y'};
        s.insert(0, raw, sizeof(raw));
        const char expected[] = {'x', '\0', 'y'};
        check_string_bytes(s, expected, sizeof(expected));
    }
    {
        stl::String s("abc");
        const std::size_t cap = s.capacity();
        const char* ptr = s.c_str();
        s.insert(1, "");
        check_string_bytes(s, "abc", 3U);
        CHECK_EQ(s.capacity(), cap);
        CHECK_EQ(s.c_str(), ptr);
    }
    {
        stl::String s("abc");
        s.insert(1, stl::String(""));
        check_string_bytes(s, "abc", 3U);
    }
    {
        // 长度感知重载：源不需要 '\0' 结尾
        const char raw[] = {'x', 'y', 'z'};
        stl::String s("abc");
        s.insert(1, raw, sizeof(raw));
        check_string_bytes(s, "axyzbc", 6U);
    }
    {
        // 长度感知重载：允许内嵌 '\0'
        const char raw[] = {'a', '\0', 'b'};
        stl::String s("xy");
        s.insert(1, raw, sizeof(raw));
        const char expected[] = {'x', 'a', '\0', 'b', 'y'};
        check_string_bytes(s, expected, sizeof(expected));
    }
    {
        // String 重载按 size 保留内嵌 '\0'；const char* 重载按 C 串截断
        const char raw[] = {'a', '\0', 'b'};
        stl::String src(raw, sizeof(raw));

        stl::String s1("xy");
        s1.insert(1, src);
        const char expected[] = {'x', 'a', '\0', 'b', 'y'};
        check_string_bytes(s1, expected, sizeof(expected));

        stl::String s2("xy");
        s2.insert(1, "a\0b");
        check_string_bytes(s2, "xay", 3U);
    }
    {
        // count == 0 no-op
        stl::String s("abc");
        const std::size_t cap = s.capacity();
        const char* ptr = s.c_str();
        s.insert(1, "xyz", 0);
        check_string_bytes(s, "abc", 3U);
        CHECK_EQ(s.capacity(), cap);
        CHECK_EQ(s.c_str(), ptr);
    }
    {
        // 扩容路径：SSO -> heap
        stl::String s(15, 'a');
        CHECK_EQ(s.size(), 15U);
        CHECK_EQ(s.capacity(), 15U);
        const char* ptr = s.c_str();
        s.insert(1, "XYZ");
        CHECK_EQ(s.size(), 18U);
        CHECK(s.capacity() >= s.size());
        CHECK(s.c_str() != ptr);  // 白盒：扩容换缓冲

        std::vector<char> expected(18, 'a');
        expected[1] = 'X';
        expected[2] = 'Y';
        expected[3] = 'Z';
        check_string_bytes(s, expected.data(), expected.size());
    }
    {
        // 末尾插入触发扩容
        stl::String s(15, 'a');
        const char* ptr = s.c_str();
        s.insert(s.size(), "X");
        CHECK_EQ(s.size(), 16U);
        CHECK(s.capacity() >= s.size());
        CHECK(s.c_str() != ptr);  // 白盒：扩容换缓冲

        std::vector<char> expected(16, 'a');
        expected[15] = 'X';
        check_string_bytes(s, expected.data(), expected.size());
    }
    {
        // 容量足够：原地插入，指针和 capacity 不变
        stl::String s("abc");
        s.reserve(100);
        const std::size_t cap = s.capacity();
        const char* ptr = s.c_str();
        s.insert(1, "XY");
        check_string_bytes(s, "aXYbc", 5U);
        CHECK_EQ(s.capacity(), cap);
        CHECK_EQ(s.c_str(), ptr);
    }
    {
        // 长源扩容，源对象不受影响
        stl::String s("abc");
        stl::String src(20, 'x');
        s.insert(1, src);
        CHECK_EQ(s.size(), 23U);
        CHECK(s.capacity() >= s.size());
        CHECK_EQ(src.size(), 20U);

        std::vector<char> expected;
        expected.push_back('a');
        expected.insert(expected.end(), 20, 'x');
        expected.push_back('b');
        expected.push_back('c');
        check_string_bytes(s, expected.data(), expected.size());
    }
}

static void test_insert_self_alias()
{
    {
        // 全串自插入；容量足够，原地 + 临时源
        stl::String s("abcdef");
        const std::size_t cap = s.capacity();
        const char* ptr = s.c_str();
        s.insert(2, s);
        check_string_bytes(s, "ababcdefcdef", 12U);
        CHECK_EQ(s.capacity(), cap);
        CHECK_EQ(s.c_str(), ptr);  // 白盒：原地插入不换缓冲
    }
    {
        // 末尾自插入：源区间结束在 gap 起点，可以不用临时
        stl::String s("abc");
        s.insert(s.size(), s);
        check_string_bytes(s, "abcabc", 6U);
    }
    {
        // 前缀源结束于插入点之前
        stl::String s("abcdef");
        s.reserve(100);
        const char* ptr = s.c_str();
        s.insert(4, s.c_str(), 2);  // "ab"
        check_string_bytes(s, "abcdabef", 8U);
        CHECK_EQ(s.c_str(), ptr);  // 白盒：原地
    }
    {
        // 前缀源正好结束于插入点
        stl::String s("abcdef");
        s.reserve(100);
        s.insert(4, s.c_str(), 4);  // "abcd"
        check_string_bytes(s, "abcdabcdef", 10U);
    }
    {
        // 源跨过插入点
        stl::String s("abcdef");
        s.reserve(100);
        s.insert(2, s.c_str(), 4);  // "abcd"
        check_string_bytes(s, "ababcdcdef", 10U);
    }
    {
        // 尾部源
        stl::String s("abcdef");
        s.reserve(100);
        s.insert(2, s.c_str() + 4, 2);  // "ef"
        check_string_bytes(s, "abefcdef", 8U);
    }
    {
        // C 串重载 + 内嵌 '\0'：C 串语义只插入 "a"
        const char raw[] = {'a', '\0', 'b'};
        stl::String s(raw, sizeof(raw));
        s.insert(1, s.c_str());
        const char expected[] = {'a', 'a', '\0', 'b'};
        check_string_bytes(s, expected, sizeof(expected));
    }
    {
        // C 串重载 + 尾部指针：只插入 "b"
        const char raw[] = {'a', '\0', 'b'};
        stl::String s(raw, sizeof(raw));
        s.insert(1, s.c_str() + 2);
        const char expected[] = {'a', 'b', '\0', 'b'};
        check_string_bytes(s, expected, sizeof(expected));
    }
    {
        // 长串自插入：扩容路径
        stl::String s(kLongRawStr);
        const std::size_t n = s.size();
        CHECK(s.capacity() > kLocalCapacity);
        const char* old_ptr = s.c_str();
        s.insert(1, s);
        CHECK_EQ(s.size(), 2 * n);
        CHECK(s.capacity() >= s.size());
        CHECK(s.c_str() != old_ptr);  // 白盒：扩容换缓冲

        std::vector<char> expected;
        expected.push_back(kLongRawStr[0]);
        expected.insert(expected.end(), kLongRawStr, kLongRawStr + n);
        expected.insert(expected.end(), kLongRawStr + 1, kLongRawStr + n);
        check_string_bytes(s, expected.data(), expected.size());
    }
    {
        // C 串重载的长串自插入：strlen 在修改前完成，扩容路径别名安全
        stl::String s(kLongRawStr);
        const std::size_t n = s.size();
        s.insert(1, s.c_str());
        CHECK_EQ(s.size(), 2 * n);

        std::vector<char> expected;
        expected.push_back(kLongRawStr[0]);
        expected.insert(expected.end(), kLongRawStr, kLongRawStr + n);
        expected.insert(expected.end(), kLongRawStr + 1, kLongRawStr + n);
        check_string_bytes(s, expected.data(), expected.size());
    }
}

static void test_insert_iterator()
{
    {
        stl::String s("abc");
        auto it = s.insert(s.begin() + 1, 'X');
        check_string_bytes(s, "aXbc", 4U);
        CHECK_EQ(it, s.begin() + 1);
        CHECK_EQ(*it, 'X');
    }
    {
        stl::String s("abc");
        auto it = s.insert(s.begin(), 'X');
        check_string_bytes(s, "Xabc", 4U);
        CHECK_EQ(it, s.begin());
    }
    {
        stl::String s("abc");
        auto it = s.insert(s.end(), 'X');
        check_string_bytes(s, "abcX", 4U);
        CHECK(it == s.end() - 1);
        CHECK_EQ(*it, 'X');
    }
    {
        stl::String s("abc");
        auto it = s.insert(s.begin() + 2, '\0');
        const char expected[] = {'a', 'b', '\0', 'c'};
        check_string_bytes(s, expected, sizeof(expected));
        CHECK_EQ(it, s.begin() + 2);
        CHECK_EQ(*it, '\0');
    }
    {
        stl::String s(15, 'a');
        const char* ptr = s.c_str();
        auto it = s.insert(s.begin() + 7, 'X');
        CHECK_EQ(s.size(), 16U);
        CHECK(s.capacity() >= s.size());
        CHECK(s.c_str() != ptr);  // 白盒：扩容

        CHECK_EQ(it, s.begin() + 7);
        CHECK_EQ(*it, 'X');
        std::vector<char> expected(16, 'a');
        expected[7] = 'X';
        check_string_bytes(s, expected.data(), expected.size());
    }
    {
        // 末尾插入触发扩容
        stl::String s(15, 'a');
        const char* ptr = s.c_str();
        auto it = s.insert(s.end(), 'X');
        CHECK_EQ(s.size(), 16U);
        CHECK(s.capacity() >= s.size());
        CHECK(s.c_str() != ptr);  // 白盒：扩容换缓冲

        CHECK(it == s.end() - 1);
        CHECK_EQ(*it, 'X');
        std::vector<char> expected(16, 'a');
        expected[15] = 'X';
        check_string_bytes(s, expected.data(), expected.size());
    }
    {
        stl::String s("abc");
        s.reserve(100);
        const std::size_t cap = s.capacity();
        const char* ptr = s.c_str();
        auto it = s.insert(s.begin() + 2, 'X');
        check_string_bytes(s, "abXc", 4U);
        CHECK_EQ(s.capacity(), cap);
        CHECK_EQ(s.c_str(), ptr);
        CHECK_EQ(it, s.begin() + 2);
    }
}

static void test_insert_errors()
{
    {
        stl::String s("abc");
        const std::size_t cap = s.capacity();
        const char* ptr = s.c_str();
        bool threw = false;
        try {
            s.insert(4, "x");
        }
        catch (const std::out_of_range&) {
            threw = true;
        }
        CHECK(threw);
        check_string_bytes(s, "abc", 3U);
        CHECK_EQ(s.capacity(), cap);
        CHECK_EQ(s.c_str(), ptr);
    }
    {
        stl::String s("abc");
        bool threw = false;
        try {
            s.insert(0, "x", std::numeric_limits<std::size_t>::max());
        }
        catch (const std::length_error&) {
            threw = true;
        }
        CHECK(threw);
        check_string_bytes(s, "abc", 3U);
    }
    {
        stl::String s("abc");
        bool threw = false;
        try {
            s.insert(s.size() + 1, s);
        }
        catch (const std::out_of_range&) {
            threw = true;
        }
        CHECK(threw);
        check_string_bytes(s, "abc", 3U);
    }
    {
        stl::String s("abc");
        bool threw = false;
        try {
            s.insert(s.size() + 1, s.c_str());
        }
        catch (const std::out_of_range&) {
            threw = true;
        }
        CHECK(threw);
        check_string_bytes(s, "abc", 3U);
    }
}

int main()
{
    // SSO 测试前提
    CHECK(kLocalCapacity > 0);
    CHECK(kShortRawStrLength <= kLocalCapacity);
    CHECK(kLongRawStrLength > kLocalCapacity);

    // 测试示例
    test_default_constructed_is_empty();
    test_from_c_string_copies_content();

    // 测试构造
    test_default_constructed_capacity_bigger_than_zero();
    test_default_constructed_content_of_index_zero_is_zero();
    test_constructed_from_c_string_size_is_correct();
    test_size_is_never_greater_than_capacity();
    test_default_and_empty_c_string_are_same();
    test_constructed_from_long_c_string();

    test_constructed_from_any_c_string("hello world");
    test_constructed_from_any_c_string("");
    // test_constructed_from_any_c_string(nullptr); // 理论上将报错

    // 测试拷贝
    test_copy_constructor(kShortRawStr);
    test_copy_constructor(kLongRawStr);

    test_copy_assignment(kShortRawStr, kShortRawStr);  // 本地→本地
    test_copy_assignment(kLongRawStr, kLongRawStr);    // 堆→堆
    test_copy_assignment(kLongRawStr, kShortRawStr);   // 短→长
    test_copy_assignment(kShortRawStr, kLongRawStr);   // 长→短

    test_self_copy_assignment("ab");
    test_self_copy_assignment(kShortRawStr);
    test_self_copy_assignment(kLongRawStr);

    test_chained_copy_assignment(kShortRawStr);
    test_chained_copy_assignment(kLongRawStr);

    test_empty_copy_construction_and_assignment();

    // 测试交换
    test_swap();

    // 测试移动
    test_move_constructor(kShortRawStr);
    test_move_constructor(kLongRawStr);
    test_move_constructor("");

    test_move_assignment(kLongRawStr, kShortRawStr);  // 短→长
    test_move_assignment(kShortRawStr, kLongRawStr);  // 长→短
    test_move_assignment(kShortRawStr, "");           // 空→非空（短）
    test_move_assignment(kLongRawStr, "");            // 空→非空（长）
    test_move_assignment("", kShortRawStr);           // 非空（短）→空
    test_move_assignment("", kLongRawStr);            // 非空（长）→空
    test_move_assignment(kLongRawStr, kLongRawStr);   // 堆→堆

    test_self_move_assignment(kShortRawStr);
    test_self_move_assignment(kLongRawStr);

    test_chained_move_assignment(kShortRawStr);
    test_chained_move_assignment(kLongRawStr);

    test_vector_string();

    test_std_swap();

    test_push_back();
    test_pop_back();

    // 测试容量管理
    test_expansion();

    test_reserve(kShortRawStr);
    test_reserve(kLongRawStr);
    test_reserve("");

    test_reserve_overflow();

    test_shrink_to_fit(kShortRawStr);
    test_shrink_to_fit(kLongRawStr);
    test_shrink_to_fit("");

    // SSO 补充测试
    test_sso_boundary();
    test_sso_short_string_on_heap();

    // 带长度构造 / 填充构造
    test_constructed_from_ptr_and_length();
    test_constructed_from_ptr_and_length_embedded_null();
    test_constructed_from_ptr_and_length_sso_boundary();
    test_constructed_fill();
    test_length_constructed_embedded_null_operations();

    // 测试下标访问与修改
    test_operator_subscript(kShortRawStr);
    test_operator_subscript(kLongRawStr);
    test_operator_subscript("");

    test_at(kShortRawStr);
    test_at(kLongRawStr);
    test_at("");

    // 测试追加字符串
    test_append("", "", 0);
    test_append("", kShortRawStr, kShortRawStrLength);
    test_append("", kLongRawStr, kLongRawStrLength);
    test_append(kShortRawStr, "", 0);
    test_append(kLongRawStr, "", 0);
    test_append(kShortRawStr, kLongRawStr, kLongRawStrLength);
    test_append(kLongRawStr, kShortRawStr, kShortRawStrLength);

    test_append_empty_string(kShortRawStr);
    test_append_empty_string(kLongRawStr);

    test_append_string_with_inner_zero_char();

    test_append_after_reserve("", 0);
    test_append_after_reserve(kShortRawStr, kShortRawStrLength);
    test_append_after_reserve(kLongRawStr, kLongRawStrLength);

    test_self_append(kShortRawStr);
    test_self_append(kLongRawStr);

    test_chain_append();

    // 测试比较、拼接
    test_compare();
    test_relational_operators();
    test_operator_plus();

    // 测试流 I/O
    test_operator_output();
    test_operator_input();
    test_operator_input_failure();
    test_operator_input_inner_zero();

    // 测试迭代器、data/front/back
    test_iterator_forward();
    test_iterator_roundtrip(kShortRawStr);
    test_iterator_roundtrip(kLongRawStr);
    test_range_for();
    test_iterator_reverse();
    test_std_iterator_helpers();
    test_iterator_algorithms();
    test_data_front_back();

    // 字面量、erase/insert
    test_string_npos();
    test_string_literals();
    test_erase_index();
    test_erase_iterators();
    test_insert_index();
    test_insert_self_alias();
    test_insert_iterator();
    test_insert_errors();

    return mini_test::failure_count();  // 0 = 全绿；CTest 以此判红绿
}

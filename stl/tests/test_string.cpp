// tests/test_string.cpp
// M1-M5：构造/析构、深拷贝与容量策略感知的赋值、移动语义、容量管理、访问、追加
#include <cstring>
#include <limits>
#include <stdexcept>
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

// 用例 2：默认构造后 c_str()[0] == '\0'
static void test_default_constructed_capacity_zero_byte_is_zero()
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
static void test_the_behavior_of_default_constructed_and_constructed_from_null_c_string_is_same()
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

// 用例 6：长串构造：100 个字符的字符串，长度与内容都正确
static void test_constructed_from_100_bytes_c_string()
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
    stl::String s(raw);
    CHECK(std::strcmp(s.c_str(), raw) == 0);  // 确保内容已更新为 raw

    auto size = s.size();
    auto capacity = s.capacity();
    auto ptr = s.c_str();

    s = s;
    CHECK_EQ(s.size(), size);
    CHECK_EQ(s.capacity(), capacity);
    CHECK_EQ(s.c_str(), ptr);
    CHECK(std::strcmp(s.c_str(), raw) == 0);  // 内容不变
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
    // 长短交换
    stl::String s1(kShortRawStr);
    auto size1 = s1.size();
    auto capacity1 = s1.capacity();

    stl::String s2(kLongRawStr);
    auto size2 = s2.size();
    auto capacity2 = s2.capacity();

    s1.swap(s2);
    CHECK_EQ(s1.size(), size2);
    CHECK_EQ(s1.capacity(), capacity2);
    CHECK(std::strcmp(s1.c_str(), kLongRawStr) == 0);
    CHECK_EQ(s2.size(), size1);
    CHECK_EQ(s2.capacity(), capacity1);
    CHECK(std::strcmp(s2.c_str(), kShortRawStr) == 0);

    // 自交换
    stl::String s("abcdefg");
    auto size = s.size();
    auto capacity = s.capacity();
    s.swap(s);
    CHECK_EQ(s.size(), size);
    CHECK_EQ(s.capacity(), capacity);
    CHECK(std::strcmp(s.c_str(), "abcdefg") == 0);
}

// 注：移动用例中的 c_str() 指针断言是白盒验证——证明“缓冲区易主、零拷贝”。
// M8 引入 SSO 后，短串移动不再有堆指针易主（dst.c_str() == ptr 仅在源串使用堆缓冲时成立）；
// 届时按“源是否走堆”分支改写或删除指针断言，size()/empty()/内容等契约断言保持不变。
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
    CHECK_EQ(dst.c_str(), ptr);  // 白盒：dst 直接接管源的堆缓冲
    CHECK_EQ(dst.capacity(), capacity);
    CHECK_EQ(dst.size(), size);
    CHECK(dst.size() <= dst.capacity());
    CHECK(std::strcmp(dst.c_str(), raw) == 0);

    // 检查移动后的源：空串且不再指向原缓冲区
    CHECK(src.c_str() != nullptr);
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
    CHECK_EQ(dst.c_str(), ptr);  // 白盒：dst 直接接管源的堆缓冲
    CHECK_EQ(dst.capacity(), capacity);
    CHECK_EQ(dst.size(), size);
    CHECK(dst.size() <= dst.capacity());
    CHECK(std::strcmp(dst.c_str(), raw) == 0);

    // 检查移动后的源：空串且不再指向原缓冲区
    CHECK(src.c_str() != nullptr);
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

    s.reserve(old_size + 95);  // + 95，保证若今后做了 SSO 则必跳出 SSO 栈内存，触发 capacity 改变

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
    char* target_raw = new char[old_size + 95 + 1 + 1];
    std::memcpy(target_raw, initial_raw, old_size);
    std::memcpy(target_raw + old_size, test_chars, 95);
    std::memcpy(target_raw + old_size + 95, "1", 1 + 1);
    CHECK(std::strcmp(s.c_str(), target_raw) == 0);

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

    delete[] target_raw;
}

static void test_reserve_overflow()
{
    stl::String s("abc");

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
    CHECK_EQ(s.capacity(), 3U);  // 失败后对象不变（强异常保证）
}

static void test_shrink_to_fit(const char* raw)
{
    stl::String s(raw);
    auto size = s.size();

    s.reserve(s.capacity() + 100);
    CHECK(s.size() == size);
    CHECK(s.size() < s.capacity());
    CHECK(std::strcmp(s.c_str(), raw) == 0);

    // 压缩
    s.shrink_to_fit();
    CHECK(s.size() == size);
    CHECK(s.size() == s.capacity());
    CHECK(std::strcmp(s.c_str(), raw) == 0);

    // no-op
    s.shrink_to_fit();
    CHECK(s.size() == size);
    CHECK(s.size() == s.capacity());
    CHECK(std::strcmp(s.c_str(), raw) == 0);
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
        c_s.at(size);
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
        c_s.at(size + 1);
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
        s.at(size);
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
        s.at(size + 1);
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
        s1.append(stl::String{
            raw});  // TODO：新增带长度构造后改 stl::String(raw, length)，以测试中间带 '\0' 情形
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
        s1 += stl::String{
            raw};  // TODO：新增带长度构造后改 stl::String(raw, length)，以测试中间带 '\0' 情形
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

    // TODO：新增带长度构造后，构造方式改为 stl::String(raw, length)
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

        s.append(stl::String{test_str});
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

        s += stl::String{test_str};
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

int main()
{
    // 测试示例
    test_default_constructed_is_empty();
    test_from_c_string_copies_content();

    // 测试构造
    test_default_constructed_capacity_zero_byte_is_zero();
    test_constructed_from_c_string_size_is_correct();
    test_size_is_never_greater_than_capacity();
    test_the_behavior_of_default_constructed_and_constructed_from_null_c_string_is_same();
    test_constructed_from_100_bytes_c_string();

    test_constructed_from_any_c_string("hello world");
    test_constructed_from_any_c_string("");
    // test_constructed_from_any_c_string(nullptr); // 理论上将报错

    // 测试拷贝
    test_copy_constructor(kShortRawStr);
    test_copy_constructor(kLongRawStr);

    test_copy_assignment(kLongRawStr, kShortRawStr);  // 短→长
    test_copy_assignment(kShortRawStr, kLongRawStr);  // 长→短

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

    test_self_move_assignment(kShortRawStr);
    test_self_move_assignment(kLongRawStr);

    test_chained_move_assignment(kShortRawStr);
    test_chained_move_assignment(kLongRawStr);

    test_vector_string();

    test_std_swap();

    test_push_back();

    // 测试容量管理
    test_expansion();

    test_reserve(kShortRawStr);
    test_reserve(kLongRawStr);
    test_reserve("");

    test_reserve_overflow();

    test_shrink_to_fit(kShortRawStr);
    test_shrink_to_fit(kLongRawStr);
    test_shrink_to_fit("");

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

    return mini_test::failure_count();  // 0 = 全绿；CTest 以此判红绿
}

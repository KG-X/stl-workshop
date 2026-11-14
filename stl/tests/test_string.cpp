// tests/test_string.cpp —— M1-M2：构造/析构、深拷贝与容量策略感知的赋值
#include <cstring>
#include <type_traits>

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

// 用例 1：默认构造后 capacity() >= 1
static void test_default_constructed_capacity_bigger_than_zero()
{
    stl::String s;
    CHECK(s.capacity() >= 1);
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

// 用例 4：两种构造方式下 size() < capacity() 均成立
static void test_size_is_always_smaller_than_capacity()
{
    stl::String s1;
    CHECK(s1.size() < s1.capacity());

    stl::String s2(kShortRawStr);
    CHECK(s2.size() < s2.capacity());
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
    CHECK(s.capacity() > s.size());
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
    CHECK(s1.capacity() > s1.size());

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
    CHECK(s2.capacity() > s2.size());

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
    CHECK(s1.capacity() > s1.size());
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
    CHECK(s1.capacity() > s1.size());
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
    CHECK(s2.capacity() > s2.size());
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

static void test_self_assignment(const char* raw)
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

static void test_chained_assignment(const char* raw)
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
    CHECK(std::strcmp(s0.c_str(), raw) == 0);
}

static void test_empty_copy_and_assignment()
{
    stl::String s0("");
    CHECK_EQ(s0.size(), 0);
    CHECK(s0.empty());
    CHECK(s0.c_str()[0] == '\0');

    // 空串拷贝
    stl::String s1(s0);
    CHECK_EQ(s1.size(), 0);
    CHECK(s1.empty());
    CHECK(s1.c_str()[0] == '\0');

    // 空串赋值（用 stl::String）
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

int main()
{
    // 测试示例
    test_default_constructed_is_empty();
    test_from_c_string_copies_content();

    // 测试构造
    test_default_constructed_capacity_bigger_than_zero();
    test_default_constructed_capacity_zero_byte_is_zero();
    test_constructed_from_c_string_size_is_correct();
    test_size_is_always_smaller_than_capacity();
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

    test_self_assignment(kShortRawStr);
    test_self_assignment(kLongRawStr);

    test_chained_assignment(kShortRawStr);
    test_chained_assignment(kLongRawStr);

    test_empty_copy_and_assignment();

    // 测试交换
    test_swap();

    return mini_test::failure_count();  // 0 = 全绿；CTest 以此判红绿
}

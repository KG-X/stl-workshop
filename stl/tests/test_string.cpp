// tests/test_string.cpp —— M1：数据成员与生命周期
#include <cstring>

#include <stl/string.hpp>

#include "mini_test.hpp"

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
    stl::String s("hello");
    CHECK_EQ(s.size(), 5U);
}

// 用例 4：两种构造方式下 size() < capacity() 均成立
static void test_size_is_always_smaller_than_capacity()
{
    stl::String s1;
    CHECK(s1.size() < s1.capacity());

    stl::String s2("hello");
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
    char raw[] =
        "012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789"
        "0123456789";

    stl::String s(raw);

    CHECK_EQ(s.size(), 100);
    CHECK(s.capacity() >= s.size());
    CHECK(!s.empty());

    CHECK(s.c_str() != nullptr);

    CHECK(std::strcmp(s.c_str(), raw) == 0);
}

// 用例 7：从任意 C 风格字符串构造
static void test_constructed_from_any_c_string(const char* raw)
{
    stl::String s(raw);

    CHECK_EQ(s.size(), std::strlen(raw));
    CHECK(s.capacity() >= s.size());

    if (raw[0] != '\0')
        CHECK(!s.empty());
    else
        CHECK(s.empty());

    CHECK(s.c_str() != nullptr);

    CHECK(std::strcmp(s.c_str(), raw) == 0);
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

int main()
{
    test_default_constructed_capacity_bigger_than_zero();
    test_default_constructed_capacity_zero_byte_is_zero();
    test_constructed_from_c_string_size_is_correct();
    test_size_is_always_smaller_than_capacity();
    test_the_behavior_of_default_constructed_and_constructed_from_null_c_string_is_same();
    test_constructed_from_100_bytes_c_string();

    test_constructed_from_any_c_string("hello world");
    test_constructed_from_any_c_string("");
    // test_constructed_from_any_c_string(nullptr); // 理论上将报错

    test_default_constructed_is_empty();
    test_from_c_string_copies_content();

    return mini_test::failure_count();  // 0 = 全绿；CTest 以此判红绿
}

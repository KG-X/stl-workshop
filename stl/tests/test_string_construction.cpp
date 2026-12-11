// tests/test_string_construction.cpp
// C2-0：String 构造契约测试（Catch2 数据驱动 pilot，与旧 mini_test 测试双跑）
#include <cstddef>
#include <cstring>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include <stl/string.hpp>

#include "support/string_samples.hpp"

TEST_CASE("String construction: default", "[string][construction][contract]")
{
    stl::String s;
    CHECK(s.empty());
    CHECK(s.size() == 0);
    REQUIRE(s.c_str() != nullptr);
    CHECK(s.c_str()[0] == '\0');
}

TEST_CASE("String construction: from c-string", "[string][construction][contract][c-string]")
{
    auto sample = GENERATE(from_range(stl_test::c_string_samples()));
    INFO("sample: " << sample->label);

    stl::String s(sample->data);
    stl_test::check_string_bytes(s, sample);
}

TEST_CASE("String construction: from bytes", "[string][construction][contract]")
{
    auto sample = GENERATE(from_range(stl_test::kSamples));
    INFO("sample: " << sample.label);

    stl::String s(sample.data, sample.size);
    stl_test::check_string_bytes(s, sample);
}

TEST_CASE("String construction: c-string stops at embedded null",
          "[string][construction][contract][embedded-null]")
{
    constexpr char raw[] = "a\0b";
    constexpr std::size_t raw_size = sizeof(raw) - 1;

    stl::String from_c_string(raw);
    CHECK(from_c_string.size() == 1);
    stl_test::check_string_bytes(from_c_string, "a");

    stl::String from_bytes(raw, raw_size);
    CHECK(from_bytes.size() == raw_size);
    stl_test::check_string_bytes(from_bytes, std::string_view(raw, raw_size));
}

TEST_CASE("String construction: fill", "[string][construction][contract]")
{
    constexpr std::size_t sizes[] = {0, 1, 5, 100};
    for (std::size_t n : sizes) {
        INFO("n: " << n);

        stl::String s(n, 'x');
        const std::string expected(n, 'x');
        stl_test::check_string_bytes(s, expected);
    }
}

TEST_CASE("String construction: fill with null", "[string][construction][contract][embedded-null]")
{
    stl::String s(5, '\0');
    const std::string expected(5, '\0');

    stl_test::check_string_bytes(s, expected);
    CHECK(std::strlen(s.c_str()) == 0);
}

TEST_CASE("String construction: c-string deep copy", "[string][construction][contract][c-string]")
{
    char raw[] = "abc";
    stl::String s(raw);

    raw[0] = 'X';
    stl_test::check_string_bytes(s, "abc");
}

TEST_CASE("String construction: from bytes edge cases", "[string][construction][contract]")
{
    constexpr char raw[] = "abcdef";

    {
        stl::String s(raw, 0);
        CHECK(s.empty());
        stl_test::check_string_bytes(s, "");
    }
    {
        stl::String s(raw, 3);
        stl_test::check_string_bytes(s, "abc");
    }
    {
        // n 包含源数组自己的结尾 '\0'
        stl::String s(raw, sizeof(raw));
        CHECK(s.size() == sizeof(raw));
        stl_test::check_string_bytes(s, std::string_view(raw, sizeof(raw)));
        CHECK(std::strlen(s.c_str()) == 6);
    }
    {
        // 源不需要以 '\0' 结尾
        constexpr char no_terminator[] = {'x', 'y', 'z'};
        stl::String s(no_terminator, sizeof(no_terminator));
        stl_test::check_string_bytes(s,
                                    std::string_view(no_terminator, sizeof(no_terminator)));
    }
}

TEST_CASE("String construction: literal suffix", "[string][construction][contract][literal]")
{
    using namespace stl::string_literals;

    static_assert(std::is_same_v<decltype("abc"_s), stl::String>);

    stl::String empty = ""_s;
    CHECK(empty.empty());
    stl_test::check_string_bytes(empty, "");

    stl::String s = "a\0b"_s;
    stl_test::check_string_bytes(s, std::string_view("a\0b", 3));

    stl::String long_s = "0123456789abcdef"_s;
    CHECK(long_s.size() == 16);
    stl_test::check_string_bytes(long_s, "0123456789abcdef");

    stl::String copy(s);
    stl_test::check_string_bytes(copy, std::string_view("a\0b", 3));

    stl::String moved(std::move(copy));
    stl_test::check_string_bytes(moved, std::string_view("a\0b", 3));
    CHECK(copy.empty());
}

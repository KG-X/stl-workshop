// tests/test_string_construction.cpp
// C2-0：String 构造契约测试（Catch2 数据驱动 pilot，与旧 mini_test 测试双跑）
#include <cstddef>
#include <cstring>
#include <string>
#include <string_view>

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

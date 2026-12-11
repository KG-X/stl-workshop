#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <cstddef>
#include <cstring>

#include <stl/string.hpp>

TEST_CASE("Catch2 smoke", "[smoke]")
{
    stl::String s;
    REQUIRE(s.empty());
}

// 学习：TEST_CASE、REQUIRE/CHECK
TEST_CASE("default construction", "[string][construction]")
{
    stl::String s;
    REQUIRE(s.empty());
    CHECK(s.capacity() > 0);  // 白盒：SSO
    REQUIRE(s.c_str() != nullptr);
    CHECK(s.c_str()[0] == '\0');
}

// 学习：SECTION
TEST_CASE("constructed from c-string", "[string][construction]")
{
    constexpr char kShortRawStr[] = "hello";
    constexpr std::size_t kShortRawStrLength = sizeof(kShortRawStr) - 1;
    constexpr char kLongRawStr[] =
        "Life is like the ocean; only those with a strong will can reach the other shore.";
    constexpr std::size_t kLongRawStrLength = sizeof(kLongRawStr) - 1;

    SECTION("short string")
    {
        stl::String s(kShortRawStr);
        REQUIRE(s.size() == kShortRawStrLength);
        CHECK(s.size() <= s.capacity());  // 不变量
        REQUIRE(s.c_str() != nullptr);
        CHECK(std::strcmp(s.c_str(), kShortRawStr) == 0);
    }

    SECTION("long string")
    {
        stl::String s(kLongRawStr);
        REQUIRE(s.size() == kLongRawStrLength);
        CHECK(s.size() <= s.capacity());  // 不变量
        REQUIRE(s.c_str() != nullptr);
        CHECK(std::strcmp(s.c_str(), kLongRawStr) == 0);
    }
}

// 学习：GENERATE、INFO/CAPTURE
TEST_CASE("constructed from ptr and length", "[string][construction]")
{
    INFO("constructed from ptr and length");

    struct StringSample {
        const char* ptr;
        std::size_t length;
        const char* name;
    };
    auto sample = GENERATE(
        (StringSample{"a\0b", 3U, "short-embedded-null"}),
        (StringSample{"abcdefghigklmn\0opqrstuvwxy", 26U, "long-embedded-null"}),
        (StringSample{"abc\0def\0ghig\0klmn\0opqr\0stuv\0wxy", 31U, "many-embedded-nulls"}));

    CAPTURE(sample.name);

    stl::String s(sample.ptr, sample.length);

    REQUIRE(s.size() == sample.length);
    CHECK(s.size() <= s.capacity());  // 不变量
    CHECK(std::memcmp(s.data(), sample.ptr, sample.length) == 0);
    REQUIRE(s.c_str() != nullptr);
    CHECK(s.c_str()[s.size()] == '\0');
}

// 学习：CHECK_THROWS_AS
TEST_CASE("at() error", "[string][at]")
{
    auto sample = GENERATE("abc", "0123456789", "y73yh1yf78717h1fc13fc2g6v54gv`12``cx");
    CAPTURE(sample);

    stl::String s(sample);
    CHECK_THROWS_AS(s.at(s.size()), std::out_of_range);
}

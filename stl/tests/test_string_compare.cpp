// tests/test_string_compare.cpp
// C2-1：String 比较与关系运算符测试
#include <cstddef>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include <stl/string.hpp>

#include "support/string_samples.hpp"

static_assert(
    std::is_same_v<decltype(std::declval<const stl::String&>().compare(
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
TEST_CASE("String compare: compare values", "[string][compare][contract]")
{
    for (const auto& lhs_sample : stl_test::kSamples) {
        for (const auto& rhs_sample : stl_test::kSamples) {
            INFO("lhs: " << lhs_sample.label << ", rhs: " << rhs_sample.label);

            const std::string lhs_bytes = stl_test::as_string(lhs_sample);
            const std::string rhs_bytes = stl_test::as_string(rhs_sample);
            const int expected = lhs_bytes.compare(rhs_bytes);

            stl::String lhs = stl_test::make_string(lhs_sample);
            stl::String rhs = stl_test::make_string(rhs_sample);
            const int actual = lhs.compare(rhs);

            CHECK((actual < 0) == (expected < 0));
            CHECK((actual == 0) == (expected == 0));
            CHECK((actual > 0) == (expected > 0));
            stl_test::check_string_bytes(lhs, lhs_sample);
            stl_test::check_string_bytes(rhs, rhs_sample);
        }
    }
}

TEST_CASE("String compare: relational operators", "[string][compare][contract]")
{
    for (const auto& lhs_sample : stl_test::kSamples) {
        for (const auto& rhs_sample : stl_test::kSamples) {
            INFO("lhs: " << lhs_sample.label << ", rhs: " << rhs_sample.label);

            const int expected = stl_test::as_string(lhs_sample)
                                     .compare(stl_test::as_string(rhs_sample));
            stl::String lhs = stl_test::make_string(lhs_sample);
            stl::String rhs = stl_test::make_string(rhs_sample);

            const bool equal = expected == 0;
            const bool less = expected < 0;

            CHECK((lhs == rhs) == equal);
            CHECK((lhs != rhs) == !equal);
            CHECK((lhs < rhs) == less);
            CHECK((lhs <= rhs) == (less || equal));
            CHECK((lhs > rhs) == (!less && !equal));
            CHECK((lhs >= rhs) == (!less));

            CHECK((rhs == lhs) == equal);
            CHECK((rhs != lhs) == !equal);
            CHECK((rhs < lhs) == (!less && !equal));
            CHECK((rhs <= lhs) == (!less));
            CHECK((rhs > lhs) == less);
            CHECK((rhs >= lhs) == (less || equal));
        }
    }
}

TEST_CASE("String compare: c-string operands", "[string][compare][contract][c-string]")
{
    for (const auto& lhs_sample : stl_test::c_string_samples()) {
        for (const auto& rhs_sample : stl_test::c_string_samples()) {
            INFO("lhs: " << lhs_sample->label << ", rhs: " << rhs_sample->label);

            stl::String lhs = stl_test::make_string(*lhs_sample);
            stl::String rhs = stl_test::make_string(*rhs_sample);
            const int expected = stl_test::as_string(*lhs_sample)
                                     .compare(stl_test::as_string(*rhs_sample));

            CHECK((lhs.compare(rhs_sample->data) < 0) == (expected < 0));
            CHECK((lhs.compare(rhs_sample->data) == 0) == (expected == 0));
            CHECK((lhs.compare(rhs_sample->data) > 0) == (expected > 0));

            CHECK((lhs == rhs_sample->data) == (expected == 0));
            CHECK((rhs_sample->data == lhs) == (expected == 0));
            CHECK((lhs < rhs_sample->data) == (expected < 0));
            CHECK((rhs_sample->data < lhs) == (expected > 0));
            CHECK((lhs <= rhs_sample->data) == (expected <= 0));
            CHECK((rhs_sample->data <= lhs) == (expected >= 0));
            CHECK((lhs > rhs_sample->data) == (expected > 0));
            CHECK((rhs_sample->data > lhs) == (expected < 0));
            CHECK((lhs >= rhs_sample->data) == (expected >= 0));
            CHECK((rhs_sample->data >= lhs) == (expected <= 0));
        }
    }
}

TEST_CASE("String compare: self relations", "[string][compare][contract]")
{
    auto sample = GENERATE(from_range(stl_test::kSamples));
    INFO("sample: " << sample.label);

    stl::String s = stl_test::make_string(sample);

    CHECK(s.compare(s) == 0);
    CHECK(s == s);
    CHECK(!(s != s));
    CHECK(!(s < s));
    CHECK(s <= s);
    CHECK(!(s > s));
    CHECK(s >= s);
}


// tests/test_string_access.cpp
// C2-1：String 访问（operator[]/at）测试
#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <utility>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include <stl/string.hpp>

#include "support/string_samples.hpp"

static_assert(
    std::is_same_v<decltype(std::declval<stl::String>()[std::declval<std::size_t>()]), char&>);
static_assert(std::is_same_v<
              decltype(std::declval<const stl::String>()[std::declval<std::size_t>()]),
              const char&>);
static_assert(
    std::is_same_v<decltype(std::declval<stl::String>().at(std::declval<std::size_t>())), char&>);
static_assert(std::is_same_v<
              decltype(std::declval<const stl::String>().at(std::declval<std::size_t>())),
              const char&>);

TEST_CASE("String access: operator[]", "[string][access][contract]")
{
    auto sample = GENERATE(from_range(stl_test::kSamples));
    INFO("sample: " << sample.label);

    stl::String s = stl_test::make_string(sample);
    const stl::String& cs = s;
    const std::size_t size = s.size();

    for (std::size_t i = 0; i < size; ++i) {
        CHECK(cs[i] == sample.data[i]);
        CHECK(s[i] == sample.data[i]);

        s[i] = 'X';
        CHECK(s[i] == 'X');
        s[i] = sample.data[i];
    }

    CHECK(cs[size] == '\0');
    CHECK(s[size] == '\0');
    CHECK(s.size() == size);
    stl_test::check_string_bytes(s, sample);
}

TEST_CASE("String access: at", "[string][access][contract]")
{
    auto sample = GENERATE(from_range(stl_test::kSamples));
    INFO("sample: " << sample.label);

    stl::String s = stl_test::make_string(sample);
    const stl::String& cs = s;
    const std::size_t size = s.size();

    for (std::size_t i = 0; i < size; ++i) {
        CHECK(cs.at(i) == sample.data[i]);
        CHECK(s.at(i) == sample.data[i]);

        s.at(i) = 'X';
        CHECK(s.at(i) == 'X');
        s.at(i) = sample.data[i];
    }

    CHECK_THROWS_AS(cs.at(size), std::out_of_range);
    CHECK_THROWS_AS(s.at(size), std::out_of_range);
    CHECK_THROWS_AS(cs.at(size + 1), std::out_of_range);
    CHECK_THROWS_AS(s.at(size + 1), std::out_of_range);

    CHECK(s.size() == size);
    stl_test::check_string_bytes(s, sample);
}


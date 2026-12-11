// tests/test_string_iterator.cpp
// C2-1：String 迭代器、data/front/back 与标准算法测试
#include <algorithm>
#include <cstddef>
#include <cstring>
#include <iterator>
#include <limits>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include <stl/string.hpp>

#include "support/string_samples.hpp"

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

TEST_CASE("String iterator: forward and const", "[string][iterator][contract]")
{
    auto sample = GENERATE(from_range(stl_test::kSamples));
    INFO("sample: " << sample.label);

    stl::String s = stl_test::make_string(sample);
    const stl::String& cs = s;

    CHECK(s.begin() == s.data());
    CHECK(s.end() == s.data() + s.size());
    CHECK(s.end() - s.begin() == static_cast<std::ptrdiff_t>(s.size()));
    CHECK(std::distance(s.begin(), s.end()) == static_cast<std::ptrdiff_t>(s.size()));
    CHECK(std::equal(s.begin(), s.end(), sample.data));

    CHECK(s.cbegin() == s.begin());
    CHECK(s.cend() == s.end());
    CHECK(cs.begin() == s.cbegin());
    CHECK(cs.end() == s.cend());
    CHECK(cs.cbegin() == cs.begin());
    CHECK(cs.cend() == cs.end());
    CHECK(cs.begin() == s.c_str());
    CHECK(cs.end() == s.c_str() + s.size());
}

TEST_CASE("String iterator: empty string", "[string][iterator][contract]")
{
    stl::String empty;

    CHECK(empty.begin() == empty.end());
    CHECK(empty.cbegin() == empty.cend());
    CHECK(empty.rbegin() == empty.rend());
    CHECK(empty.crbegin() == empty.crend());
    CHECK(empty.end() - empty.begin() == 0);
    CHECK(std::distance(empty.begin(), empty.end()) == 0);
    CHECK(empty.data() != nullptr);
    CHECK(empty.data()[0] == '\0');
    CHECK(empty.data() == empty.begin());
}

TEST_CASE("String iterator: reverse", "[string][iterator][contract]")
{
    auto sample = GENERATE(from_range(stl_test::kSamples));
    INFO("sample: " << sample.label);

    stl::String s = stl_test::make_string(sample);
    const stl::String& cs = s;

    std::vector<char> expected(sample.data, sample.data + sample.size);
    std::reverse(expected.begin(), expected.end());
    std::vector<char> actual(s.rbegin(), s.rend());

    CHECK(actual == expected);
    CHECK(s.rbegin().base() == s.end());
    CHECK(s.rend().base() == s.begin());
    CHECK(cs.crbegin() == cs.rbegin());
    CHECK(cs.crend() == cs.rend());
    CHECK(std::distance(s.rbegin(), s.rend()) == static_cast<std::ptrdiff_t>(s.size()));

    if (!s.empty()) {
        CHECK(*s.rbegin() == sample.data[s.size() - 1]);
        CHECK(*(s.rend() - 1) == sample.data[0]);
    }
}

TEST_CASE("String iterator: range-for", "[string][iterator][contract]")
{
    auto sample = GENERATE(from_range(stl_test::kSamples));
    INFO("sample: " << sample.label);

    stl::String s = stl_test::make_string(sample);
    std::size_t count = 0;
    for (char c : s) {
        CHECK(c == sample.data[count]);
        ++count;
    }
    CHECK(count == s.size());

    for (char& c : s) {
        c = 'A';
    }
    const std::string expected(s.size(), 'A');
    stl_test::check_string_bytes(s, expected);

    count = 0;
    for (const char& c : static_cast<const stl::String&>(s)) {
        CHECK(c == 'A');
        ++count;
    }
    CHECK(count == s.size());
}

TEST_CASE("String iterator: std helpers", "[string][iterator][contract]")
{
    auto sample = GENERATE(from_range(stl_test::kSamples));
    INFO("sample: " << sample.label);

    stl::String s = stl_test::make_string(sample);
    const stl::String& cs = s;

    CHECK(std::begin(s) == s.begin());
    CHECK(std::end(s) == s.end());
    CHECK(std::cbegin(s) == s.cbegin());
    CHECK(std::cend(s) == s.cend());
    CHECK(std::rbegin(s) == s.rbegin());
    CHECK(std::rend(s) == s.rend());
    CHECK(std::crbegin(s) == s.crbegin());
    CHECK(std::crend(s) == s.crend());
    CHECK(std::size(s) == s.size());
    CHECK(std::data(s) == s.data());
    CHECK(std::empty(s) == s.empty());

    CHECK(std::begin(cs) == cs.begin());
    CHECK(std::end(cs) == cs.end());
    CHECK(std::cbegin(cs) == cs.cbegin());
    CHECK(std::cend(cs) == cs.cend());
    CHECK(std::rbegin(cs) == cs.rbegin());
    CHECK(std::rend(cs) == cs.rend());
    CHECK(std::data(cs) == cs.data());
    CHECK(std::size(cs) == cs.size());
}

TEST_CASE("String iterator: algorithms", "[string][iterator][contract]")
{
    stl::String s("cba");

    std::sort(s.begin(), s.end());
    CHECK(s == "abc");

    std::reverse(s.begin(), s.end());
    CHECK(s == "cba");

    auto it = std::find(s.begin(), s.end(), 'b');
    REQUIRE(it != s.end());
    CHECK(*it == 'b');
    CHECK(it - s.begin() == 1);

    std::vector<char> copied(s.size());
    std::copy(s.begin(), s.end(), copied.begin());
    CHECK(std::memcmp(copied.data(), s.c_str(), s.size()) == 0);

    std::vector<char> reversed;
    std::reverse_copy(s.begin(), s.end(), std::back_inserter(reversed));
    CHECK(reversed.size() == 3);
    CHECK(reversed[0] == 'a');
    CHECK(reversed[1] == 'b');
    CHECK(reversed[2] == 'c');

    stl::String z("b");
    z.push_back('\0');
    z.push_back('a');
    auto zero = std::find(z.begin(), z.end(), '\0');
    REQUIRE(zero != z.end());
    CHECK(zero - z.begin() == 1);

    std::sort(z.begin(), z.end());
    CHECK(z.size() == 3);
    CHECK(z.data()[0] == '\0');
    CHECK(z.data()[1] == 'a');
    CHECK(z.data()[2] == 'b');
    CHECK(z.data()[3] == '\0');
}

TEST_CASE("String data/front/back", "[string][access][contract]")
{
    auto sample = GENERATE(from_range(stl_test::kSamples));
    INFO("sample: " << sample.label);

    stl::String s = stl_test::make_string(sample);
    const stl::String& cs = s;

    CHECK(s.data() == s.c_str());
    CHECK(cs.data() == cs.c_str());
    CHECK(s.data()[s.size()] == '\0');
    CHECK(cs.data()[cs.size()] == '\0');

    if (!s.empty()) {
        CHECK(s.front() == sample.data[0]);
        CHECK(s.back() == sample.data[s.size() - 1]);
        CHECK(&s.front() == &s[0]);
        CHECK(&s.back() == &s[s.size() - 1]);
        CHECK(&cs.front() == &cs[0]);
        CHECK(&cs.back() == &cs[cs.size() - 1]);

        std::string expected = stl_test::as_string(sample);
        expected.front() = 'F';
        expected.back() = 'B';

        s.front() = 'F';
        s.back() = 'B';
        CHECK(s.front() == expected.front());
        CHECK(s.back() == expected.back());
        stl_test::check_string_bytes(s, expected);
    }
}

TEST_CASE("String data: writable range", "[string][access][contract]")
{
    stl::String s("abc");

    s.data()[1] = 'X';
    CHECK(s == "aXc");

    s.front() = 'A';
    s.back() = 'C';
    CHECK(s == "AXC");

    const stl::String& cs = s;
    CHECK(cs.data()[cs.size()] == '\0');
    CHECK(cs.front() == 'A');
    CHECK(cs.back() == 'C');
}

TEST_CASE("String: npos value", "[string][compile-time][contract]")
{
    static_assert(stl::String::npos == static_cast<std::size_t>(-1));
    static_assert(stl::String::npos == std::numeric_limits<std::size_t>::max());
    CHECK(stl::String::npos == static_cast<std::size_t>(-1));
}

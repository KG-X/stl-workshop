// tests/test_string_append.cpp
// C2-1：String append / operator+= / operator+ 测试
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

namespace {

std::string c_string_prefix(const stl_test::StringSample& sample)
{
    return std::string(sample.data);
}

}  // namespace

TEST_CASE("String append: append and operator+= overloads", "[string][append][contract]")
{
    for (const auto& initial : stl_test::kSamples) {
        for (const auto& appended : stl_test::kSamples) {
            INFO("initial: " << initial.label << ", appended: " << appended.label);

            const std::string expected =
                stl_test::as_string(initial) + stl_test::as_string(appended);

            {
                stl::String s = stl_test::make_string(initial);
                stl::String suffix = stl_test::make_string(appended);
                stl::String& result = s.append(suffix);
                CHECK(&result == &s);
                stl_test::check_string_bytes(s, expected);
            }
            {
                stl::String s = stl_test::make_string(initial);
                stl::String suffix = stl_test::make_string(appended);
                stl::String& result = s += suffix;
                CHECK(&result == &s);
                stl_test::check_string_bytes(s, expected);
            }
            if (!stl_test::has_embedded_null(appended)) {
                const std::string c_expected =
                    stl_test::as_string(initial) + c_string_prefix(appended);

                {
                    stl::String s = stl_test::make_string(initial);
                    stl::String& result = s.append(appended.data);
                    CHECK(&result == &s);
                    stl_test::check_string_bytes(s, c_expected);
                }
                {
                    stl::String s = stl_test::make_string(initial);
                    stl::String& result = s += appended.data;
                    CHECK(&result == &s);
                    stl_test::check_string_bytes(s, c_expected);
                }
            }
        }
    }
}

TEST_CASE("String append: empty append is a no-op", "[string][append][contract]")
{
    stl::String s("abc");
    const std::size_t size = s.size();

    s.append("");
    s.append(stl::String(""));
    s += "";
    s += stl::String("");

    CHECK(s.size() == size);
    stl_test::check_string_bytes(s, "abc");
}

TEST_CASE("String append: embedded null semantics",
          "[string][append][contract][embedded-null]")
{
    stl::String s1("a");
    s1.push_back('\0');
    s1.push_back('b');
    stl_test::check_string_bytes(s1, std::string_view("a\0b", 3));

    stl::String s2("x");
    s2.append(s1);
    stl_test::check_string_bytes(s2, std::string_view("xa\0b", 4));

    stl::String s3("x");
    s3.append(s1.c_str());
    stl_test::check_string_bytes(s3, "xa");

    s1.append(s1);
    stl_test::check_string_bytes(s1, std::string_view("a\0ba\0b", 6));

    s1.append(s1.c_str());
    stl_test::check_string_bytes(s1, std::string_view("a\0ba\0ba", 7));
}

TEST_CASE("String append: self append", "[string][append][contract][self-ref]")
{
    auto sample = GENERATE(from_range(stl_test::kSamples));
    INFO("sample: " << sample.label);

    const std::string bytes = stl_test::as_string(sample);
    const std::string doubled = bytes + bytes;
    const std::string prefix = c_string_prefix(sample);
    const std::string c_doubled = bytes + prefix;

    {
        stl::String s = stl_test::make_string(sample);
        s.append(s);
        stl_test::check_string_bytes(s, doubled);
    }
    {
        stl::String s = stl_test::make_string(sample);
        s += s;
        stl_test::check_string_bytes(s, doubled);
    }
    {
        stl::String s = stl_test::make_string(sample);
        s.append(s.c_str());
        stl_test::check_string_bytes(s, c_doubled);
    }
    {
        stl::String s = stl_test::make_string(sample);
        s += s.c_str();
        stl_test::check_string_bytes(s, c_doubled);
    }
}

TEST_CASE("String append: self append after reserve",
          "[string][append][contract][self-ref]")
{
    auto sample = GENERATE(from_range(stl_test::kSamples));
    INFO("sample: " << sample.label);

    const std::string bytes = stl_test::as_string(sample);
    const std::string doubled = bytes + bytes;

    stl::String s = stl_test::make_string(sample);
    s.reserve(doubled.size());

    s.append(s);

    stl_test::check_string_bytes(s, doubled);
}

TEST_CASE("String append: self append with offset",
          "[string][append][contract][self-ref]")
{
    const std::string bytes(stl_test::kLongStr);
    const std::size_t size = bytes.size();
    const std::size_t offset = size / 3;
    const std::string expected = bytes + bytes.substr(offset);

    stl::String s(stl_test::kLongStr);
    s.reserve(expected.size());

    s.append(s.c_str() + offset);

    stl_test::check_string_bytes(s, expected);
}

TEST_CASE("String append: after reserve keeps buffer", "[string][append][white-box]")
{
    constexpr char suffix[] = "abcdefghijklmnopqrstuvwxyz0123456789";

    for (const auto& sample : stl_test::kSamples) {
        INFO("sample: " << sample.label);

        const std::string expected = stl_test::as_string(sample) + std::string(suffix);

        stl::String s = stl_test::make_string(sample);
        s.reserve(expected.size());
        const char* ptr = s.c_str();
        const std::size_t capacity = s.capacity();

        s.append(suffix);

        CHECK(s.c_str() == ptr);
        CHECK(s.capacity() == capacity);
        CHECK(s.size() == expected.size());
        stl_test::check_string_bytes(s, expected);
    }
}

TEST_CASE("String append: chained calls", "[string][append][contract]")
{
    stl::String s("test_");
    s.append("123")
        .append(stl::String("456"))
        .append("789")
        .append(stl::String("abc"))
        .append("<=>")
        .append(stl::String("test"));

    constexpr char expected[] = "test_123456789abc<=>test";
    CHECK(s.size() == sizeof(expected) - 1);
    stl_test::check_string_bytes(s, std::string_view(expected, sizeof(expected) - 1));
}

TEST_CASE("String append: crosses SSO boundary", "[string][append][white-box][sso]")
{
    const std::size_t local = stl_test::local_capacity();
    const std::string expected(local + 1, 'a');

    stl::String s;
    const char* ptr = s.c_str();

    for (std::size_t i = 0; i < local; ++i) {
        s.append("a");
        CHECK(s.capacity() == local);
        CHECK(s.c_str() == ptr);
        CHECK(s.size() == i + 1);
        CHECK(std::memcmp(s.data(), expected.data(), i + 1) == 0);
        CHECK(s.c_str()[s.size()] == '\0');
    }

    s.append("a");
    CHECK(s.capacity() > local);
    CHECK(s.c_str() != ptr);
    CHECK(s.size() == local + 1);
    CHECK(std::memcmp(s.data(), expected.data(), local + 1) == 0);
    CHECK(s.c_str()[s.size()] == '\0');
}


static_assert(std::is_same_v<decltype(std::declval<const stl::String&>() +
                                      std::declval<const stl::String&>()),
                             stl::String>);
static_assert(!noexcept(std::declval<const stl::String&>() + std::declval<const stl::String&>()));
TEST_CASE("String plus: String operands", "[string][append][plus][contract]")
{
    for (const auto& lhs_sample : stl_test::kSamples) {
        for (const auto& rhs_sample : stl_test::kSamples) {
            INFO("lhs: " << lhs_sample.label << ", rhs: " << rhs_sample.label);

            const std::string expected =
                stl_test::as_string(lhs_sample) + stl_test::as_string(rhs_sample);

            stl::String lhs = stl_test::make_string(lhs_sample);
            stl::String rhs = stl_test::make_string(rhs_sample);

            stl::String result = lhs + rhs;

            CHECK(result.size() == expected.size());
            stl_test::check_string_bytes(result, expected);
            stl_test::check_string_bytes(lhs, lhs_sample);
            stl_test::check_string_bytes(rhs, rhs_sample);
        }
    }
}

TEST_CASE("String plus: c-string operands", "[string][append][plus][contract][c-string]")
{
    for (const auto& lhs_sample : stl_test::c_string_samples()) {
        for (const auto& rhs_sample : stl_test::c_string_samples()) {
            INFO("lhs: " << lhs_sample->label << ", rhs: " << rhs_sample->label);

            const std::string expected = stl_test::as_string(*lhs_sample) +
                                         stl_test::as_string(*rhs_sample);
            stl::String lhs = stl_test::make_string(*lhs_sample);
            stl::String rhs = stl_test::make_string(*rhs_sample);

            stl::String right_c = lhs + rhs_sample->data;
            stl::String left_c = lhs_sample->data + rhs;

            CHECK(right_c == expected.c_str());
            CHECK(left_c == expected.c_str());
            stl_test::check_string_bytes(right_c, expected);
            stl_test::check_string_bytes(left_c, expected);
        }
    }
}

TEST_CASE("String plus: empty, self, moved and embedded null", "[string][append][plus][contract]")
{
    stl::String a("abc");
    stl::String b("def");
    stl::String empty;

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

    stl::String moved_source("abc");
    stl::String moved = std::move(moved_source) + b;
    CHECK(moved == "abcdef");
    CHECK(moved_source.empty());

    stl::String c_string_embedded = stl::String("x") + "a\0b";
    CHECK(c_string_embedded.size() == 2);
    CHECK(c_string_embedded == "xa");

    stl::String lhs("a");
    lhs.push_back('\0');
    lhs.push_back('b');
    stl::String rhs("c");
    rhs.push_back('\0');
    rhs.push_back('d');

    stl::String combined = lhs + rhs;
    const char expected_combined[] = {'a', '\0', 'b', 'c', '\0', 'd'};
    CHECK(combined.size() == 6);
    stl_test::check_string_bytes(combined, std::string_view(expected_combined, 6));
    stl_test::check_string_bytes(lhs, std::string_view("a\0b", 3));
    stl_test::check_string_bytes(rhs, std::string_view("c\0d", 3));

    stl::String doubled = lhs + lhs;
    const char expected_doubled[] = {'a', '\0', 'b', 'a', '\0', 'b'};
    CHECK(doubled.size() == 6);
    stl_test::check_string_bytes(doubled, std::string_view(expected_doubled, 6));
}


// tests/test_string_copy_move.cpp
// C2-1：String 拷贝、移动、赋值、swap 的契约与场景测试
#include <cstddef>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include <stl/string.hpp>

#include "support/string_samples.hpp"

static_assert(std::is_nothrow_move_constructible_v<stl::String>);
static_assert(std::is_nothrow_move_assignable_v<stl::String>);

TEST_CASE("String copy: copy construction", "[string][copy][contract]")
{
    auto sample = GENERATE(from_range(stl_test::kSamples));
    INFO("sample: " << sample.label);

    stl::String src = stl_test::make_string(sample);
    stl::String copy(src);

    if (!src.empty()) {
        CHECK(copy.data() != src.data());
    }
    CHECK(copy.size() == src.size());
    stl_test::check_string_bytes(copy, sample);
    CHECK(copy == src);
}

TEST_CASE("String copy: copy assignment", "[string][copy][contract]")
{
    auto sample = GENERATE(from_range(stl_test::kSamples));
    INFO("source: " << sample.label);

    const std::string initials[] = {
        "",
        "hello",
        stl_test::kLongStr,
        std::string("x\0y", 3),
    };

    for (const auto& initial : initials) {
        INFO("initial: " << stl_test::describe_bytes(initial));

        stl::String src = stl_test::make_string(sample);
        stl::String dst(initial.data(), initial.size());

        dst = src;

        CHECK(dst.size() == src.size());
        CHECK(dst.capacity() >= dst.size());
        stl_test::check_string_bytes(dst, sample);

        if (!src.empty()) {
            CHECK(dst.data() != src.data());
        }
    }
}

TEST_CASE("String copy: assignment from c-string", "[string][copy][contract][c-string]")
{
    auto sample = GENERATE(from_range(stl_test::c_string_samples()));
    INFO("sample: " << sample->label);

    stl::String dst("initial");
    dst = sample->data;

    CHECK(dst.size() == sample->size);
    stl_test::check_string_bytes(dst, sample);
}

TEST_CASE("String copy: chained assignment", "[string][copy][contract]")
{
    auto sample = GENERATE(from_range(stl_test::kSamples));
    INFO("sample: " << sample.label);

    stl::String src = stl_test::make_string(sample);
    stl::String a("a");
    stl::String b("b");

    b = a = src;

    CHECK(a == src);
    CHECK(b == src);
    stl_test::check_string_bytes(a, sample);
    stl_test::check_string_bytes(b, sample);
}

TEST_CASE("String copy: self assignment", "[string][copy][contract][self-ref]")
{
    auto sample = GENERATE(from_range(stl_test::kSamples));
    INFO("sample: " << sample.label);

    stl::String s = stl_test::make_string(sample);
    const std::size_t size = s.size();
    const std::size_t capacity = s.capacity();

    s = s;

    CHECK(s.size() == size);
    CHECK(s.capacity() == capacity);
    stl_test::check_string_bytes(s, sample);
}

TEST_CASE("String copy: self assignment from own buffer",
          "[string][copy][contract][self-ref][embedded-null]")
{
    {
        stl::String s("a\0b", 3);
        const std::size_t capacity = s.capacity();

        s = s.c_str();  // C 串语义：在第一个 '\0' 截断

        CHECK(s.size() == 1);
        CHECK(s.capacity() == capacity);
        stl_test::check_string_bytes(s, "a");
    }
    {
        const std::string_view raw(stl_test::kLongStr, sizeof(stl_test::kLongStr) - 1);

        stl::String s(raw.data(), raw.size());
        const std::size_t size = s.size();
        const std::size_t capacity = s.capacity();
        const std::size_t offset = size / 3;

        s = s.c_str() + offset;

        CHECK(s.size() == size - offset);
        CHECK(s.capacity() == capacity);
        stl_test::check_string_bytes(s, raw.substr(offset));
    }
}

TEST_CASE("String swap: values and capacity", "[string][swap][contract]")
{
    for (const auto& lhs_sample : stl_test::kSamples) {
        for (const auto& rhs_sample : stl_test::kSamples) {
            INFO("lhs: " << lhs_sample.label << ", rhs: " << rhs_sample.label);

            stl::String lhs = stl_test::make_string(lhs_sample);
            stl::String rhs = stl_test::make_string(rhs_sample);
            const std::size_t lhs_size = lhs.size();
            const std::size_t rhs_size = rhs.size();
            const std::size_t lhs_capacity = lhs.capacity();
            const std::size_t rhs_capacity = rhs.capacity();

            lhs.swap(rhs);

            CHECK(lhs.size() == rhs_size);
            CHECK(rhs.size() == lhs_size);
            CHECK(lhs.capacity() == rhs_capacity);
            CHECK(rhs.capacity() == lhs_capacity);
            stl_test::check_string_bytes(lhs, rhs_sample);
            stl_test::check_string_bytes(rhs, lhs_sample);
        }
    }
}

TEST_CASE("String swap: self swap", "[string][swap][contract][self-ref]")
{
    auto sample = GENERATE(from_range(stl_test::kSamples));
    INFO("sample: " << sample.label);

    stl::String s = stl_test::make_string(sample);
    const std::size_t size = s.size();
    const std::size_t capacity = s.capacity();

    s.swap(s);

    CHECK(s.size() == size);
    CHECK(s.capacity() == capacity);
    stl_test::check_string_bytes(s, sample);
}

TEST_CASE("String swap: std::swap", "[string][swap][contract]")
{
    auto sample = GENERATE(from_range(stl_test::kSamples));
    INFO("sample: " << sample.label);

    stl::String a = stl_test::make_string(sample);
    stl::String b("other");

    std::swap(a, b);

    stl_test::check_string_bytes(a, "other");
    stl_test::check_string_bytes(b, sample);
    CHECK(a.size() == 5);
    CHECK(b.size() == sample.size);
}

TEST_CASE("String move: move construction", "[string][move][contract]")
{
    auto sample = GENERATE(from_range(stl_test::kSamples));
    INFO("sample: " << sample.label);

    stl::String src = stl_test::make_string(sample);
    const std::size_t size = src.size();
    const std::size_t capacity = src.capacity();

    stl::String dst(std::move(src));

    CHECK(dst.size() == size);
    CHECK(dst.capacity() == capacity);
    stl_test::check_string_bytes(dst, sample);

    REQUIRE(src.c_str() != nullptr);
    CHECK(src.empty());
    CHECK(src.size() == 0);
    CHECK(src.size() <= src.capacity());
    CHECK(src.c_str()[0] == '\0');

    src = "reused";
    stl_test::check_string_bytes(src, "reused");
    src = stl_test::kLongStr;
    stl_test::check_string_bytes(src, stl_test::kLongStr);
}

TEST_CASE("String move: move assignment", "[string][move][contract]")
{
    auto sample = GENERATE(from_range(stl_test::kSamples));
    INFO("sample: " << sample.label);

    const std::string initials[] = {
        "",
        "hello",
        stl_test::kLongStr,
        std::string("x\0y", 3),
    };

    for (const auto& initial : initials) {
        INFO("initial: " << stl_test::describe_bytes(initial));

        stl::String src = stl_test::make_string(sample);
        const std::size_t size = src.size();
        const std::size_t capacity = src.capacity();
        stl::String dst(initial.data(), initial.size());

        dst = std::move(src);

        CHECK(dst.size() == size);
        CHECK(dst.capacity() == capacity);
        stl_test::check_string_bytes(dst, sample);

        REQUIRE(src.c_str() != nullptr);
        CHECK(src.empty());
        CHECK(src.size() == 0);
        CHECK(src.size() <= src.capacity());
        CHECK(src.c_str()[0] == '\0');

        src = "reused";
        stl_test::check_string_bytes(src, "reused");
    }
}

TEST_CASE("String move: self move assignment", "[string][move][contract][self-ref]")
{
    auto sample = GENERATE(from_range(stl_test::kSamples));
    INFO("sample: " << sample.label);

    stl::String s = stl_test::make_string(sample);
    const std::size_t size = s.size();
    const std::size_t capacity = s.capacity();

    s = std::move(s);

    CHECK(s.size() == size);
    CHECK(s.capacity() == capacity);
    stl_test::check_string_bytes(s, sample);
}

TEST_CASE("String move: chained move assignment", "[string][move][contract]")
{
    auto sample = GENERATE(from_range(stl_test::kSamples));
    INFO("sample: " << sample.label);

    stl::String src = stl_test::make_string(sample);
    stl::String a("a");
    stl::String b("b");

    b = std::move(a = std::move(src));

    stl_test::check_string_bytes(b, sample);
    CHECK(a.empty());
    CHECK(src.empty());
}

TEST_CASE("String move: vector growth", "[string][move][contract][vector]")
{
    std::vector<stl::String> values;
    values.reserve(1);

    values.push_back("hello");
    values.push_back(stl_test::kLongStr);
    values.push_back(stl::String("a\0b", 3));
    values.push_back("0123456789abcdef");

    REQUIRE(values.size() == 4);
    stl_test::check_string_bytes(values[0], "hello");
    stl_test::check_string_bytes(values[1], stl_test::kLongStr);
    stl_test::check_string_bytes(values[2], std::string_view("a\0b", 3));
    stl_test::check_string_bytes(values[3], "0123456789abcdef");
}

TEST_CASE("String move: short content on heap", "[string][move][white-box][sso]")
{
    const std::size_t local = stl_test::local_capacity();
    stl::String src("short");
    src.reserve(local + 10);
    const char* heap_ptr = src.c_str();
    REQUIRE(src.capacity() > local);

    stl::String moved(std::move(src));
    CHECK(moved.c_str() == heap_ptr);
    stl_test::check_string_bytes(moved, "short");
    CHECK(src.empty());
}

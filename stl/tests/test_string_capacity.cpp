// tests/test_string_capacity.cpp
// C2-1：String 容量、SSO 边界、push_back/pop_back 与扩容测试
#include <algorithm>
#include <cstddef>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include <stl/string.hpp>

#include "support/string_samples.hpp"

TEST_CASE("String capacity: default and invariant", "[string][capacity][white-box][sso]")
{
    const std::size_t local = stl_test::local_capacity();

    stl::String empty;
    CHECK(local > 0);
    CHECK(empty.capacity() == local);
    CHECK(empty.capacity() >= empty.size());

    for (const auto& sample : stl_test::kSamples) {
        INFO("sample: " << sample.label);
        stl::String s = stl_test::make_string(sample);
        CHECK(s.size() <= s.capacity());
    }
}

TEST_CASE("String copy: assignment capacity matrix",
          "[string][copy][capacity][white-box]")
{
    const std::size_t local = stl_test::local_capacity();
    const char* sources[] = {"", "hello", stl_test::kLongStr};

    for (const char* source : sources) {
        INFO("source: " << stl_test::describe_bytes(source));

        stl::String src(source);
        const std::size_t source_capacity = src.capacity();
        const std::string_view source_bytes(src.data(), src.size());

        {
            stl::String dst;
            const std::size_t initial_capacity = dst.capacity();
            dst = src;
            CHECK(dst.capacity() == std::max(initial_capacity, source_capacity));
            stl_test::check_string_bytes(dst, source_bytes);
        }
        {
            stl::String dst("seed");
            dst.reserve(local + 20);
            const std::size_t initial_capacity = dst.capacity();
            dst = src;
            CHECK(dst.capacity() == std::max(initial_capacity, source_capacity));
            stl_test::check_string_bytes(dst, source_bytes);
        }
        {
            stl::String dst(stl_test::kLongStr);
            const std::size_t initial_capacity = dst.capacity();
            dst = src;
            CHECK(dst.capacity() == std::max(initial_capacity, source_capacity));
            stl_test::check_string_bytes(dst, source_bytes);
        }
        {
            stl::String dst;
            const std::size_t initial_capacity = dst.capacity();
            dst = source;
            CHECK(dst.capacity() == std::max(initial_capacity, source_capacity));
            stl_test::check_string_bytes(dst, source_bytes);
        }
    }
}

TEST_CASE("String capacity: push_back growth and content", "[string][capacity][contract]")
{
    constexpr std::size_t n = 10000;
    std::string raw(n, 't');
    for (std::size_t i = 0; i < n; ++i) {
        if (i & 1) {
            raw[i] = '\0';
        }
    }

    stl::String s;
    std::size_t last_capacity = s.capacity();

    for (std::size_t i = 0; i < n; ++i) {
        const char ch = (i & 1) ? '\0' : 't';
        s.push_back(ch);

        REQUIRE(s.size() == i + 1);
        CHECK(s.size() <= s.capacity());
        CHECK(s.back() == ch);
        CHECK(s.c_str()[s.size()] == '\0');

        const bool grew = s.capacity() != last_capacity;
        if (grew) {
            last_capacity = s.capacity();
        }

        // 全量内容只在扩容边界、周期性检查点和末尾校验，避免 10k 次 O(n) 比较。
        if (grew || i == n - 1 || i % 1024 == 0) {
            INFO("i: " << i);
            CHECK(std::memcmp(s.data(), raw.data(), s.size()) == 0);
        }
    }
}

TEST_CASE("String capacity: pop_back", "[string][capacity][contract]")
{
    stl::String s("abc");
    const std::size_t capacity = s.capacity();

    s.pop_back();
    CHECK(s.size() == 2);
    CHECK(s == "ab");
    CHECK(s.capacity() == capacity);
    CHECK(s.data()[s.size()] == '\0');
    CHECK(s.back() == 'b');
    CHECK(s.end() - s.begin() == static_cast<std::ptrdiff_t>(s.size()));

    s.pop_back();
    s.pop_back();
    CHECK(s.empty());
    CHECK(s.begin() == s.end());
    CHECK(s.data()[0] == '\0');
    CHECK(s.capacity() == capacity);

    stl::String one("x");
    one.pop_back();
    CHECK(one.empty());
    CHECK(one.data()[0] == '\0');

    stl::String embedded("a\0b", 3);
    const std::size_t embedded_capacity = embedded.capacity();
    embedded.pop_back();
    CHECK(embedded.size() == 2);
    stl_test::check_string_bytes(embedded, std::string_view("a\0", 2));
    CHECK(embedded.capacity() == embedded_capacity);
    embedded.pop_back();
    CHECK(embedded.size() == 1);
    stl_test::check_string_bytes(embedded, "a");
    embedded.push_back('!');
    stl_test::check_string_bytes(embedded, "a!");

    const std::string long_bytes(stl_test::kLongStr);
    stl::String long_s(stl_test::kLongStr);
    const std::size_t long_capacity = long_s.capacity();
    long_s.pop_back();
    CHECK(long_s.size() == long_bytes.size() - 1);
    CHECK(long_s.capacity() == long_capacity);
    CHECK(std::memcmp(long_s.data(), long_bytes.data(), long_bytes.size() - 1) == 0);
    CHECK(long_s.c_str()[long_s.size()] == '\0');
    CHECK(long_s.back() == long_bytes[long_bytes.size() - 2]);
}

TEST_CASE("String capacity: geometric growth", "[string][capacity][white-box]")
{
    constexpr int n = 10000;
    const std::string raw_n(n, 'x');
    const std::string raw_4n(4 * n, 'y');

    stl::String s_n;
    std::size_t reallocs_n = 0;
    std::size_t last_capacity = s_n.capacity();
    for (int i = 0; i < n; ++i) {
        s_n.push_back('x');
        if (s_n.capacity() != last_capacity) {
            ++reallocs_n;
            last_capacity = s_n.capacity();
        }
    }
    CHECK(s_n.size() == static_cast<std::size_t>(n));
    CHECK(s_n == raw_n.c_str());

    stl::String s_4n;
    std::size_t reallocs_4n = 0;
    last_capacity = s_4n.capacity();
    for (int i = 0; i < 4 * n; ++i) {
        s_4n.push_back('y');
        if (s_4n.capacity() != last_capacity) {
            ++reallocs_4n;
            last_capacity = s_4n.capacity();
        }
    }
    CHECK(s_4n.size() == static_cast<std::size_t>(4 * n));
    CHECK(s_4n == raw_4n.c_str());
    CHECK(reallocs_4n <= reallocs_n + 4);
}

TEST_CASE("String capacity: reserve reuses capacity", "[string][capacity][white-box]")
{
    constexpr char append_chars[] =
        " !\"#$%&'()*+,-./"
        "0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~";
    constexpr std::size_t append_size = sizeof(append_chars) - 1;

    for (const auto& sample : stl_test::kSamples) {
        INFO("sample: " << sample.label);

        stl::String s = stl_test::make_string(sample);
        const std::size_t old_capacity = s.capacity();
        const std::size_t old_size = s.size();
        const std::size_t target = old_size + append_size;

        s.reserve(target);
        REQUIRE(s.capacity() == target);
        CHECK(s.capacity() > old_capacity);

        const std::size_t capacity = s.capacity();
        const char* ptr = s.c_str();
        for (std::size_t i = 0; i < append_size; ++i) {
            s.push_back(append_chars[i]);
            CHECK(s.capacity() == capacity);
            CHECK(s.c_str() == ptr);
        }

        std::string expected = stl_test::as_string(sample);
        expected.append(append_chars, append_size);
        stl_test::check_string_bytes(s, expected);

        s.push_back('1');
        CHECK(s.capacity() > capacity);
        CHECK(s.c_str() != ptr);
        expected.push_back('1');
        stl_test::check_string_bytes(s, expected);

        const std::size_t stable_capacity = s.capacity();
        const char* stable_ptr = s.c_str();
        s.reserve(old_capacity);
        CHECK(s.capacity() == stable_capacity);
        CHECK(s.c_str() == stable_ptr);
        s.reserve(old_capacity - 1);
        CHECK(s.capacity() == stable_capacity);
        CHECK(s.c_str() == stable_ptr);
    }
}

TEST_CASE("String capacity: reserve overflow", "[string][capacity][contract][exception]")
{
    stl::String s("abc");
    const std::size_t capacity = s.capacity();

    CHECK_THROWS_AS(s.reserve(std::numeric_limits<std::size_t>::max()), std::length_error);
    CHECK(s.size() == 3);
    stl_test::check_string_bytes(s, "abc");
    CHECK(s.capacity() == capacity);
}

TEST_CASE("String capacity: shrink_to_fit", "[string][capacity][white-box][sso]")
{
    const std::size_t local = stl_test::local_capacity();

    for (const auto& sample : stl_test::kSamples) {
        INFO("sample: " << sample.label);

        stl::String s = stl_test::make_string(sample);
        const std::size_t size = s.size();
        s.reserve(size + 100);
        const std::size_t old_capacity = s.capacity();

        s.shrink_to_fit();
        const std::size_t expected_capacity = size <= local ? local : size;

        CHECK(s.size() == size);
        CHECK(s.capacity() == expected_capacity);
        CHECK(s.capacity() < old_capacity);
        stl_test::check_string_bytes(s, sample);

        const std::size_t capacity = s.capacity();
        const char* ptr = s.c_str();
        s.shrink_to_fit();
        CHECK(s.capacity() == capacity);
        CHECK(s.c_str() == ptr);
        stl_test::check_string_bytes(s, sample);
    }
}

TEST_CASE("String capacity: SSO boundary", "[string][capacity][white-box][sso]")
{
    const std::size_t local = stl_test::local_capacity();

    for (std::size_t n : {local - 1, local, local + 1, local + 2}) {
        INFO("n: " << n);
        const std::string raw(n, 'a');
        const std::size_t expected_capacity = n <= local ? local : n;

        stl::String s(raw.c_str());
        CHECK(s.size() == n);
        CHECK(s.capacity() == expected_capacity);
        stl_test::check_string_bytes(s, raw);

        stl::String from_bytes(raw.data(), raw.size());
        CHECK(from_bytes.size() == n);
        CHECK(from_bytes.capacity() == expected_capacity);
        stl_test::check_string_bytes(from_bytes, raw);

        stl::String fill(n, 'a');
        CHECK(fill.size() == n);
        CHECK(fill.capacity() == expected_capacity);
        stl_test::check_string_bytes(fill, raw);

        stl::String copy(s);
        CHECK(copy.capacity() == expected_capacity);
        stl_test::check_string_bytes(copy, raw);

        stl::String assigned;
        assigned = s;
        CHECK(assigned.capacity() == expected_capacity);
        stl_test::check_string_bytes(assigned, raw);

        stl::String moved(std::move(s));
        CHECK(moved.capacity() == expected_capacity);
        stl_test::check_string_bytes(moved, raw);
        CHECK(s.empty());
        CHECK(s.capacity() == local);

        stl::String move_source(raw.c_str());
        stl::String move_assigned;
        move_assigned = std::move(move_source);
        CHECK(move_assigned.capacity() == expected_capacity);
        stl_test::check_string_bytes(move_assigned, raw);
        CHECK(move_source.empty());
        CHECK(move_source.capacity() == local);

        stl::String empty;
        const char* local_ptr = empty.c_str();
        empty.reserve(n);
        if (n <= local) {
            CHECK(empty.capacity() == local);
            CHECK(empty.c_str() == local_ptr);
        }
        else {
            CHECK(empty.capacity() == n);
            CHECK(empty.c_str() != local_ptr);
        }

        stl::String shrink_source(raw.c_str());
        shrink_source.reserve(std::max(n, local) + 1);
        const char* heap_ptr = shrink_source.c_str();
        shrink_source.shrink_to_fit();
        CHECK(shrink_source.c_str() != heap_ptr);
        CHECK(shrink_source.capacity() == expected_capacity);
        stl_test::check_string_bytes(shrink_source, raw);
    }

    {
        stl::String local_str(std::string(local, 'a').c_str());
        stl::String heap_str(std::string(local + 1, 'a').c_str());
        const char* heap_ptr = heap_str.c_str();
        const std::size_t local_size = local_str.size();
        const std::size_t heap_size = heap_str.size();

        local_str.swap(heap_str);

        CHECK(local_str.c_str() == heap_ptr);
        CHECK(local_str.size() == heap_size);
        CHECK(local_str.capacity() == local + 1);
        CHECK(heap_str.c_str() != heap_ptr);
        CHECK(heap_str.size() == local_size);
        CHECK(heap_str.capacity() == local);
        stl_test::check_string_bytes(local_str, std::string(local + 1, 'a'));
        stl_test::check_string_bytes(heap_str, std::string(local, 'a'));
    }
}

TEST_CASE("String capacity: push_back crosses SSO boundary",
          "[string][capacity][white-box][sso]")
{
    const std::size_t local = stl_test::local_capacity();
    const std::string expected(local + 1, 'a');

    stl::String s;
    const char* ptr = s.c_str();

    for (std::size_t i = 0; i < local; ++i) {
        s.push_back('a');
        CHECK(s.capacity() == local);
        CHECK(s.c_str() == ptr);
        CHECK(s.size() == i + 1);
        CHECK(std::memcmp(s.data(), expected.data(), i + 1) == 0);
        CHECK(s.c_str()[s.size()] == '\0');
    }

    s.push_back('a');
    CHECK(s.capacity() > local);
    CHECK(s.c_str() != ptr);
    CHECK(s.size() == local + 1);
    CHECK(std::memcmp(s.data(), expected.data(), local + 1) == 0);
    CHECK(s.c_str()[s.size()] == '\0');
}

TEST_CASE("String capacity: short content on heap", "[string][capacity][white-box][sso]")
{
    const std::size_t local = stl_test::local_capacity();

    stl::String src("short");
    src.reserve(local + 10);
    REQUIRE(src.capacity() > local);
    const char* src_heap = src.c_str();

    stl::String copy(src);
    CHECK(copy.capacity() == local);
    stl_test::check_string_bytes(copy, "short");

    stl::String assigned;
    assigned = src;
    CHECK(assigned.capacity() == local);
    stl_test::check_string_bytes(assigned, "short");

    stl::String heap_assigned;
    heap_assigned.reserve(local + 20);
    heap_assigned = src;
    CHECK(heap_assigned.capacity() == local + 20);
    stl_test::check_string_bytes(heap_assigned, "short");

    stl::String moved(std::move(src));
    CHECK(moved.c_str() == src_heap);
    stl_test::check_string_bytes(moved, "short");
    CHECK(src.empty());

    stl::String move_source("short");
    move_source.reserve(local + 10);
    const char* move_heap = move_source.c_str();
    stl::String move_assigned;
    move_assigned = std::move(move_source);
    CHECK(move_assigned.c_str() == move_heap);
    stl_test::check_string_bytes(move_assigned, "short");
    CHECK(move_source.empty());

    stl::String local_str("local");
    stl::String moved_local(std::move(local_str));
    CHECK(moved_local.capacity() == local);
    stl_test::check_string_bytes(moved_local, "local");
    CHECK(local_str.empty());
}

// tests/test_string_erase_insert.cpp
// C2-1：String erase / insert 的索引、迭代器、自引用与失败路径测试
#include <cstddef>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include <stl/string.hpp>

#include "support/string_samples.hpp"

TEST_CASE("String erase: index cases", "[string][erase][contract]")
{
    {
        stl::String s("abcdef");
        const std::size_t capacity = s.capacity();
        stl::String& result = s.erase(0, 2);
        CHECK(&result == &s);
        stl_test::check_string_bytes(s, "cdef");
        CHECK(s.capacity() == capacity);
    }
    {
        stl::String s("abcdef");
        s.erase(2, 2);
        stl_test::check_string_bytes(s, "abef");
    }
    {
        stl::String s("abcdef");
        const std::size_t capacity = s.capacity();
        s.erase(1, 0);
        stl_test::check_string_bytes(s, "abcdef");
        CHECK(s.capacity() == capacity);
    }
    {
        stl::String s("abcdef");
        s.erase(3, 100);
        stl_test::check_string_bytes(s, "abc");
    }
    {
        stl::String s("abcdef");
        s.erase(2, stl::String::npos);
        stl_test::check_string_bytes(s, "ab");
    }
    {
        stl::String s("abcdef");
        const std::size_t capacity = s.capacity();
        s.erase();
        CHECK(s.empty());
        CHECK(s.c_str()[0] == '\0');
        CHECK(s.capacity() == capacity);
    }
    {
        stl::String s("abc");
        s.erase(3, 1);
        stl_test::check_string_bytes(s, "abc");
    }
    {
        stl::String s;
        s.erase();
        CHECK(s.empty());
        CHECK(s.c_str()[0] == '\0');
        s.erase(0, stl::String::npos);
        CHECK(s.empty());
        CHECK(s.c_str()[0] == '\0');
    }
    {
        const char raw[] = {'a', '\0', 'b', '\0', 'c'};
        stl::String s(raw, sizeof(raw));
        s.erase(1, 2);
        const char expected[] = {'a', '\0', 'c'};
        stl_test::check_string_bytes(s, std::string_view(expected, sizeof(expected)));
    }
    {
        const std::string bytes(stl_test::kLongStr);
        stl::String s(stl_test::kLongStr);
        const std::size_t capacity = s.capacity();
        s.erase(10, 5);
        CHECK(s.capacity() == capacity);

        const std::string expected = bytes.substr(0, 10) + bytes.substr(15);
        stl_test::check_string_bytes(s, expected);
    }
}

TEST_CASE("String erase: clears every sample", "[string][erase][contract]")
{
    auto sample = GENERATE(from_range(stl_test::kSamples));
    INFO("sample: " << sample.label);

    stl::String s = stl_test::make_string(sample);
    const std::size_t capacity = s.capacity();

    s.erase();

    CHECK(s.empty());
    CHECK(s.capacity() == capacity);
    CHECK(s.c_str()[0] == '\0');
}

TEST_CASE("String erase: errors and strong state", "[string][erase][contract][exception]")
{
    stl::String s("abc");
    const std::size_t capacity = s.capacity();

    CHECK_THROWS_AS(s.erase(4), std::out_of_range);
    stl_test::check_string_bytes(s, "abc");
    CHECK(s.capacity() == capacity);

    CHECK_THROWS_AS(s.erase(4, 0), std::out_of_range);
    stl_test::check_string_bytes(s, "abc");
}

TEST_CASE("String erase: keeps buffer", "[string][erase][white-box]")
{
    stl::String s("abcdef");
    const std::size_t capacity = s.capacity();
    const char* ptr = s.c_str();

    s.erase(1, 2);

    CHECK(s.capacity() == capacity);
    CHECK(s.c_str() == ptr);
    stl_test::check_string_bytes(s, "adef");

    stl::String all("abcdef");
    const std::size_t all_capacity = all.capacity();
    const char* all_ptr = all.c_str();

    all.erase();

    CHECK(all.capacity() == all_capacity);
    CHECK(all.c_str() == all_ptr);
    CHECK(all.empty());
}

TEST_CASE("String erase: iterator overloads", "[string][erase][contract]")
{
    {
        stl::String s("abcdef");
        auto it = s.erase(s.begin() + 1);
        stl_test::check_string_bytes(s, "acdef");
        CHECK(it == s.begin() + 1);
        CHECK(*it == 'c');
    }
    {
        stl::String s("abcdef");
        auto it = s.erase(s.end() - 1);
        stl_test::check_string_bytes(s, "abcde");
        CHECK(it == s.end());
    }
    {
        stl::String s("abcdef");
        auto it = s.erase(s.begin() + 1, s.begin() + 4);
        stl_test::check_string_bytes(s, "aef");
        CHECK(it == s.begin() + 1);
        CHECK(*it == 'e');
    }
    {
        stl::String s("abcdef");
        auto it = s.erase(s.begin() + 2, s.end());
        stl_test::check_string_bytes(s, "ab");
        CHECK(it == s.end());
    }
    {
        stl::String s("abcdef");
        auto it = s.erase(s.begin() + 2, s.begin() + 2);
        stl_test::check_string_bytes(s, "abcdef");
        CHECK(it == s.begin() + 2);
    }
    {
        stl::String s("abcdef");
        auto it = s.erase(s.begin(), s.end());
        CHECK(s.empty());
        CHECK(s.c_str()[0] == '\0');
        CHECK(it == s.end());
    }
    {
        stl::String s("abcdef");
        auto it = s.erase(s.begin());
        stl_test::check_string_bytes(s, "bcdef");
        CHECK(it == s.begin());
        CHECK(*it == 'b');
    }
    {
        const char raw[] = {'a', '\0', 'b', '\0', 'c'};
        stl::String s(raw, sizeof(raw));
        auto it = s.erase(s.begin() + 1, s.begin() + 3);
        const char expected[] = {'a', '\0', 'c'};
        stl_test::check_string_bytes(s, std::string_view(expected, sizeof(expected)));
        CHECK(it == s.begin() + 1);
        CHECK(*it == '\0');
    }
}

TEST_CASE("String insert: String/bytes at offset", "[string][insert][contract]")
{
    for (const auto& inserted : stl_test::kSamples) {
        INFO("inserted: " << inserted.label);

        const std::string bytes = stl_test::as_string(inserted);
        const std::string expected = "a" + bytes + "bc";

        {
            stl::String s("abc");
            stl::String suffix = stl_test::make_string(inserted);
            stl::String& result = s.insert(1, suffix);
            CHECK(&result == &s);
            stl_test::check_string_bytes(s, expected);
        }
        {
            stl::String s("abc");
            stl::String& result = s.insert(1, inserted.data, inserted.size);
            CHECK(&result == &s);
            stl_test::check_string_bytes(s, expected);
        }
        if (!stl_test::has_embedded_null(inserted)) {
            const std::string c_expected =
                "a" + std::string(inserted.data) + "bc";
            stl::String s("abc");
            stl::String& result = s.insert(1, inserted.data);
            CHECK(&result == &s);
            stl_test::check_string_bytes(s, c_expected);
        }
    }
}

TEST_CASE("String insert: offsets and empty values", "[string][insert][contract]")
{
    {
        stl::String s("abc");
        s.insert(0, "XY");
        stl_test::check_string_bytes(s, "XYabc");
    }
    {
        stl::String s("abc");
        s.insert(s.size(), "XY");
        stl_test::check_string_bytes(s, "abcXY");
    }
    {
        stl::String s;
        s.insert(0, "XY");
        stl_test::check_string_bytes(s, "XY");
    }
    {
        stl::String s("abc");
        const std::size_t capacity = s.capacity();
        s.insert(1, "");
        stl_test::check_string_bytes(s, "abc");
        CHECK(s.capacity() == capacity);
    }
    {
        stl::String s("abc");
        s.insert(1, stl::String(""));
        stl_test::check_string_bytes(s, "abc");
    }
    {
        stl::String s("abc");
        const std::size_t capacity = s.capacity();
        s.insert(1, "xyz", 0);
        stl_test::check_string_bytes(s, "abc");
        CHECK(s.capacity() == capacity);
    }
    {
        const char raw[] = {'x', 'y', 'z'};
        stl::String s("abc");
        s.insert(1, raw, sizeof(raw));
        stl_test::check_string_bytes(s, "axyzbc");
    }
    {
        const char raw[] = {'a', '\0', 'b'};
        stl::String s("xy");
        s.insert(1, raw, sizeof(raw));
        const char expected[] = {'x', 'a', '\0', 'b', 'y'};
        stl_test::check_string_bytes(s, std::string_view(expected, sizeof(expected)));
    }
}

TEST_CASE("String insert: embedded null overload semantics",
          "[string][insert][contract][embedded-null]")
{
    const char raw[] = {'a', '\0', 'b'};
    stl::String src(raw, sizeof(raw));

    {
        stl::String s("xy");
        s.insert(1, src);
        const char expected[] = {'x', 'a', '\0', 'b', 'y'};
        stl_test::check_string_bytes(s, std::string_view(expected, sizeof(expected)));
    }
    {
        stl::String s("xy");
        s.insert(1, "a\0b");
        stl_test::check_string_bytes(s, "xay");
    }
}

TEST_CASE("String insert: expansion and in-place", "[string][insert][white-box]")
{
    const std::size_t local = stl_test::local_capacity();

    {
        stl::String s(local, 'a');
        const char* ptr = s.c_str();
        s.insert(1, "XYZ");
        CHECK(s.size() == local + 3);
        CHECK(s.capacity() >= s.size());
        CHECK(s.c_str() != ptr);

        std::string expected(local, 'a');
        expected.insert(1, "XYZ");
        stl_test::check_string_bytes(s, expected);
    }
    {
        stl::String s(local, 'a');
        const char* ptr = s.c_str();
        s.insert(s.size(), "X");
        CHECK(s.size() == local + 1);
        CHECK(s.capacity() >= s.size());
        CHECK(s.c_str() != ptr);

        std::string expected(local, 'a');
        expected.push_back('X');
        stl_test::check_string_bytes(s, expected);
    }
    {
        stl::String s("abc");
        s.reserve(100);
        const std::size_t capacity = s.capacity();
        const char* ptr = s.c_str();
        s.insert(1, "XY");
        stl_test::check_string_bytes(s, "aXYbc");
        CHECK(s.capacity() == capacity);
        CHECK(s.c_str() == ptr);
    }
    {
        stl::String s("abc");
        stl::String src(20, 'x');
        s.insert(1, src);
        CHECK(s.size() == 23);
        CHECK(s.capacity() >= s.size());
        CHECK(src.size() == 20);

        std::string expected = "a" + std::string(20, 'x') + "bc";
        stl_test::check_string_bytes(s, expected);
    }
}

TEST_CASE("String insert: self alias", "[string][insert][contract][self-ref]")
{
    {
        stl::String s("abcdef");
        s.insert(2, s);
        stl_test::check_string_bytes(s, "ababcdefcdef");
    }
    {
        stl::String s("abc");
        s.insert(s.size(), s);
        stl_test::check_string_bytes(s, "abcabc");
    }
    {
        stl::String s("abcdef");
        s.reserve(100);
        s.insert(4, s.c_str(), 2);
        stl_test::check_string_bytes(s, "abcdabef");
    }
    {
        stl::String s("abcdef");
        s.reserve(100);
        s.insert(4, s.c_str(), 4);
        stl_test::check_string_bytes(s, "abcdabcdef");
    }
    {
        stl::String s("abcdef");
        s.reserve(100);
        s.insert(2, s.c_str(), 4);
        stl_test::check_string_bytes(s, "ababcdcdef");
    }
    {
        stl::String s("abcdef");
        s.reserve(100);
        s.insert(2, s.c_str() + 4, 2);
        stl_test::check_string_bytes(s, "abefcdef");
    }
    {
        const char raw[] = {'a', '\0', 'b'};
        stl::String s(raw, sizeof(raw));
        s.insert(1, s.c_str());
        const char expected[] = {'a', 'a', '\0', 'b'};
        stl_test::check_string_bytes(s, std::string_view(expected, sizeof(expected)));
    }
    {
        const char raw[] = {'a', '\0', 'b'};
        stl::String s(raw, sizeof(raw));
        s.insert(1, s.c_str() + 2);
        const char expected[] = {'a', 'b', '\0', 'b'};
        stl_test::check_string_bytes(s, std::string_view(expected, sizeof(expected)));
    }
    {
        const std::string bytes(stl_test::kLongStr);
        stl::String s(stl_test::kLongStr);
        const std::size_t size = s.size();
        s.insert(1, s);
        CHECK(s.size() == 2 * size);
        CHECK(s.capacity() >= s.size());

        std::string expected;
        expected.push_back(bytes[0]);
        expected.append(bytes);
        expected.append(bytes.substr(1));
        stl_test::check_string_bytes(s, expected);
    }
    {
        const std::string bytes(stl_test::kLongStr);
        stl::String s(stl_test::kLongStr);
        const std::size_t size = s.size();
        s.insert(1, s.c_str());
        CHECK(s.size() == 2 * size);

        std::string expected;
        expected.push_back(bytes[0]);
        expected.append(bytes);
        expected.append(bytes.substr(1));
        stl_test::check_string_bytes(s, expected);
    }
}

TEST_CASE("String insert: iterator character", "[string][insert][contract]")
{
    {
        stl::String s("abc");
        auto it = s.insert(s.begin() + 1, 'X');
        stl_test::check_string_bytes(s, "aXbc");
        CHECK(it == s.begin() + 1);
        CHECK(*it == 'X');
    }
    {
        stl::String s("abc");
        auto it = s.insert(s.begin(), 'X');
        stl_test::check_string_bytes(s, "Xabc");
        CHECK(it == s.begin());
    }
    {
        stl::String s("abc");
        auto it = s.insert(s.end(), 'X');
        stl_test::check_string_bytes(s, "abcX");
        CHECK(it == s.end() - 1);
        CHECK(*it == 'X');
    }
    {
        stl::String s("abc");
        auto it = s.insert(s.begin() + 2, '\0');
        const char expected[] = {'a', 'b', '\0', 'c'};
        stl_test::check_string_bytes(s, std::string_view(expected, sizeof(expected)));
        CHECK(it == s.begin() + 2);
        CHECK(*it == '\0');
    }
    {
        stl::String s;
        auto it = s.insert(s.begin(), 'X');
        stl_test::check_string_bytes(s, "X");
        CHECK(it == s.begin());
    }
    {
        const std::size_t local = stl_test::local_capacity();
        stl::String s(local, 'a');
        auto it = s.insert(s.begin() + 7, 'X');
        CHECK(s.size() == local + 1);
        CHECK(s.capacity() >= s.size());
        CHECK(it == s.begin() + 7);
        CHECK(*it == 'X');
    }
    {
        stl::String s("abc");
        s.reserve(100);
        auto it = s.insert(s.begin() + 2, 'X');
        stl_test::check_string_bytes(s, "abXc");
        CHECK(it == s.begin() + 2);
    }
}

TEST_CASE("String insert: errors", "[string][insert][contract][exception]")
{
    {
        stl::String s("abc");
        const std::size_t capacity = s.capacity();
        CHECK_THROWS_AS(s.insert(4, "x"), std::out_of_range);
        stl_test::check_string_bytes(s, "abc");
        CHECK(s.capacity() == capacity);
    }
    {
        stl::String s("abc");
        const std::size_t capacity = s.capacity();
        CHECK_THROWS_AS(s.insert(0, "x", std::numeric_limits<std::size_t>::max()),
                        std::length_error);
        CHECK(s.size() == 3);
        stl_test::check_string_bytes(s, "abc");
        CHECK(s.capacity() == capacity);
    }
    {
        stl::String s("abc");
        CHECK_THROWS_AS(s.insert(s.size() + 1, s), std::out_of_range);
        stl_test::check_string_bytes(s, "abc");
    }
    {
        stl::String s("abc");
        CHECK_THROWS_AS(s.insert(s.size() + 1, s.c_str()), std::out_of_range);
        stl_test::check_string_bytes(s, "abc");
    }
}

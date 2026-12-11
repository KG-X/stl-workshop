// tests/support/string_samples.hpp
// String 测试样本层：内容样本、字节诊断与通用断言。
// 设计说明（非契约）：
// - 样本只描述“输入内容”，不编码 SSO 容量等实现细节；SSO 边界测试单独放在白盒用例。
// - 样本全部是静态字面量，data 指针生命周期稳定，不引入动态 backing storage。
#pragma once

#include <cstddef>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_tostring.hpp>

#include <stl/string.hpp>

namespace stl_test {

struct StringSample {
    const char* data;
    std::size_t size;
    const char* label;
};

// 从以 '\0' 结尾的字符串字面量/字符数组推导长度：N 含结尾 '\0'，样本长度是 N - 1。
// 只接受数组引用，避免把 const char* 的指针大小误当成字符串长度；
// 非 '\0' 结尾的数组请直接构造 StringSample 并显式给出 size。
template <std::size_t N>
constexpr StringSample sample_literal(const char (&s)[N], const char* label) noexcept
{
    return {s, N - 1, label};
}

// 通用内容样本 -----------------------------------------------------------------

inline constexpr char kLongStr[] =
    "Life is like the ocean; only those with a strong will can reach the other shore.";

inline constexpr char kLongEmbeddedNull[] =
    "Life\0 is like the ocean; only those with a strong will can reach the other shore.";

inline constexpr char kManyEmbeddedNulls[] =
    "Life\0is\0like\0the\0ocean;"
    "\0only\0those\0with\0a\0strong\0will\0can\0reach\0the\0other\0shore.";

inline constexpr StringSample kSamples[] = {
    sample_literal("", "empty"),
    sample_literal("a", "one"),
    sample_literal("hello", "short"),
    sample_literal(kLongStr, "long"),
    sample_literal("a\0b", "short-embedded-null"),
    sample_literal(kLongEmbeddedNull, "long-embedded-null"),
    sample_literal(kManyEmbeddedNulls, "many-embedded-nulls"),
    sample_literal("\0\0\0\0", "all-embedded-nulls")};

// -----------------------------------------------------------------------------

inline std::size_t local_capacity()
{
    static const std::size_t value = stl::String{}.capacity();
    return value;
}

inline bool has_embedded_null(const StringSample& sample) noexcept
{
    return std::memchr(sample.data, '\0', sample.size) != nullptr;
}

inline stl::String make_string(const StringSample& sample)
{
    return stl::String(sample.data, sample.size);
}

inline std::string as_string(const StringSample& sample)
{
    return std::string(sample.data, sample.size);
}

// 只返回可安全用于 C 串 API 的样本；data 仍指向 kSamples 中的静态元素。
inline std::vector<const StringSample*> c_string_samples()
{
    std::vector<const StringSample*> result;
    result.reserve(std::size(kSamples));
    for (const auto& sample : kSamples) {
        if (!has_embedded_null(sample)) {
            result.push_back(&sample);
        }
    }
    return result;
}

// 把字节转成可读形式，保留长度语义：内嵌 '\0' 输出为 \0，非打印字节输出 \xNN。
inline std::string describe_bytes(std::string_view bytes)
{
    std::string out;
    out.reserve(bytes.size() + 2);
    out.push_back('"');
    for (unsigned char ch : bytes) {
        switch (ch) {
            case '\0':
                out += "\\0";
                break;
            case '\n':
                out += "\\n";
                break;
            case '\r':
                out += "\\r";
                break;
            case '\t':
                out += "\\t";
                break;
            case '\\':
                out += "\\\\";
                break;
            case '"':
                out += "\\\"";
                break;
            default:
                if (ch >= 0x20 && ch <= 0x7E) {
                    out.push_back(static_cast<char>(ch));
                }
                else {
                    char escaped[5];
                    std::snprintf(escaped, sizeof(escaped), "\\x%02X", static_cast<unsigned>(ch));
                    out += escaped;
                }
                break;
        }
    }
    out.push_back('"');
    return out;
}

inline std::string_view sample_view(const StringSample& sample) noexcept
{
    return {sample.data, sample.size};
}

// 统一检查长度、字节内容和结尾 '\0'；长度不符时 REQUIRE 终止，避免 memcmp 越界。
inline void check_string_bytes(const stl::String& actual, std::string_view expected)
{
    REQUIRE(actual.size() == expected.size());
    if (!expected.empty()) {
        CHECK(std::memcmp(actual.data(), expected.data(), expected.size()) == 0);
    }
    CHECK(actual.c_str()[actual.size()] == '\0');
}

inline void check_string_bytes(const stl::String& actual, const StringSample& expected)
{
    check_string_bytes(actual, sample_view(expected));
}

inline void check_string_bytes(const stl::String& actual, const StringSample* expected)
{
    check_string_bytes(actual, sample_view(*expected));
}

}  // namespace stl_test

// 特化 Catch::StringMaker 以支持失败打印 String 和 StringSample
namespace Catch {

template <>
struct StringMaker<stl_test::StringSample> {
    static std::string convert(const stl_test::StringSample& sample)
    {
        return std::string(sample.label) + " (size=" + std::to_string(sample.size) +
               ", bytes=" + stl_test::describe_bytes(stl_test::sample_view(sample)) + ")";
    }
};

template <>
struct StringMaker<stl::String> {
    static std::string convert(const stl::String& s)
    {
        return "String(size=" + std::to_string(s.size()) +
               ", bytes=" + stl_test::describe_bytes(std::string_view(s.data(), s.size())) + ")";
    }
};

}  // namespace Catch

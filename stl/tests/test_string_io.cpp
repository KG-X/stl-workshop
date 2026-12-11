// tests/test_string_io.cpp
// C2-1：String 流 I/O 测试
#include <cstddef>
#include <cstring>
#include <ios>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include <stl/string.hpp>

#include "support/string_samples.hpp"

static_assert(
    std::is_same_v<decltype(std::declval<std::ostream&>() << std::declval<const stl::String&>()),
                   std::ostream&>);
static_assert(!noexcept(std::declval<std::ostream&>() << std::declval<const stl::String&>()));
static_assert(
    std::is_same_v<decltype(std::declval<std::istream&>() >> std::declval<stl::String&>()),
                   std::istream&>);
static_assert(!noexcept(std::declval<std::istream&>() >> std::declval<stl::String&>()));
TEST_CASE("String output: writes exactly size bytes", "[string][io][contract]")
{
    auto sample = GENERATE(from_range(stl_test::kSamples));
    INFO("sample: " << sample.label);

    stl::String s = stl_test::make_string(sample);
    std::ostringstream os;
    std::ostream& result = os << s;

    CHECK(&result == &os);

    const std::string out = os.str();
    CHECK(out.size() == sample.size);
    CHECK(std::memcmp(out.data(), sample.data, sample.size) == 0);
}

TEST_CASE("String output: empty and chained", "[string][io][contract]")
{
    stl::String empty;
    std::ostringstream os_empty;
    os_empty << empty;
    CHECK(os_empty.str().empty());

    stl::String a("a");
    a.push_back('\0');
    a.push_back('b');
    stl::String b("c");
    std::ostringstream os;
    os << a << b;

    const std::string out = os.str();
    const char expected[] = {'a', '\0', 'b', 'c'};
    CHECK(out.size() == sizeof(expected));
    CHECK(std::memcmp(out.data(), expected, sizeof(expected)) == 0);
}

TEST_CASE("String input: tokens and whitespace", "[string][io][contract]")
{
    std::istringstream is("  abc  def");
    stl::String a("old");
    stl::String b("old2");

    CHECK(&(is >> a) == &is);
    CHECK(a == "abc");
    CHECK(a.size() == 3);
    CHECK(is.peek() == ' ');

    is >> b;
    CHECK(b == "def");
    CHECK(!is.fail());
    CHECK(is.eof());

    std::istringstream tabs("\t\nabc\tdef");
    stl::String ta("old");
    stl::String tb("old");
    tabs >> ta >> tb;
    CHECK(ta == "abc");
    CHECK(tb == "def");
    CHECK(!tabs.fail());

    std::istringstream spaces("abc   ");
    stl::String target("old");
    spaces >> target;
    CHECK(target == "abc");
    CHECK(!spaces.fail());
    CHECK(!spaces.eof());
    CHECK(spaces.peek() == ' ');

    std::istringstream eof("abc");
    stl::String eof_target("old");
    eof >> eof_target;
    CHECK(eof_target == "abc");
    CHECK(!eof.fail());
    CHECK(eof.eof());
}

TEST_CASE("String input: failure paths preserve target", "[string][io][contract][exception]")
{
    {
        std::istringstream empty("");
        stl::String s("old");
        empty >> s;
        CHECK(empty.fail());
        CHECK(s == "old");
    }
    {
        std::istringstream spaces(" \t\n");
        stl::String s("old");
        spaces >> s;
        CHECK(spaces.fail());
        CHECK(s == "old");
    }
    {
        std::istringstream trailing("abc   ");
        stl::String a("oldA");
        stl::String b("oldB");
        trailing >> a;
        CHECK(a == "abc");
        trailing >> b;
        CHECK(trailing.fail());
        CHECK(b == "oldB");
    }
    {
        std::istringstream no_skip("  abc");
        no_skip >> std::noskipws;
        stl::String s("old");
        no_skip >> s;
        CHECK(no_skip.fail());
        CHECK(s == "old");
    }
    {
        std::istringstream pre("abc");
        pre.setstate(std::ios_base::failbit);
        stl::String s("old");
        pre >> s;
        CHECK(pre.fail());
        CHECK(s == "old");
    }
    {
        std::istringstream bad("abc");
        bad.setstate(std::ios_base::badbit);
        stl::String s("old");
        bad >> s;
        CHECK(bad.bad());
        CHECK(s == "old");
    }
    {
        stl::String s("x");
        s.push_back('\0');
        s.push_back('y');
        std::istringstream empty("");
        empty >> s;
        CHECK(empty.fail());
        CHECK(s.size() == 3);
        stl_test::check_string_bytes(s, std::string_view("x\0y", 3));
    }
}

TEST_CASE("String input: embedded null is a normal character",
          "[string][io][contract][embedded-null]")
{
    const std::string raw("a\0b", 3);
    std::istringstream is(raw);
    stl::String s("old");

    is >> s;
    CHECK(!is.fail());
    CHECK(is.eof());
    CHECK(s.size() == raw.size());
    stl_test::check_string_bytes(s, raw);

    const std::string raw_with_space("a\0b ", 4);
    std::istringstream is_space(raw_with_space);
    stl::String t("old");
    is_space >> t;
    CHECK(!is_space.fail());
    CHECK(!is_space.eof());
    CHECK(t.size() == 3);
    stl_test::check_string_bytes(t, std::string_view(raw_with_space.data(), 3));
    CHECK(is_space.peek() == ' ');
}

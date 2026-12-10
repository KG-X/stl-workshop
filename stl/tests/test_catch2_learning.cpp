#include <catch2/catch_test_macros.hpp>

#include <stl/string.hpp>

TEST_CASE("Catch2 smoke", "[smoke]")
{
    stl::String s;
    REQUIRE(s.empty());
}

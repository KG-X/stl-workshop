#include <stl/version.hpp>

static_assert(stl::version_major == 0 && stl::version_minor == 1,
              "version.hpp 与测试期望不一致");

int main() { return 0; }
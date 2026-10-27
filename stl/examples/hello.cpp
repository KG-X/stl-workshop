#include <iostream>
#include <stl/version.hpp>

int main() {
    std::cout << "hello, stl "
              << stl::version_major << '.' << stl::version_minor << '.'
              << stl::version_patch << '\n';
    return 0;
}
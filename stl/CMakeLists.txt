# CMake 最低版本要求
cmake_minimum_required(VERSION 3.21)

# 项目定义
project(stl
    VERSION     0.1.0
    DESCRIPTION "手写 STL 风格容器的学习工程"
    LANGUAGES   CXX)

# 语言标准：C++17，且禁止编译器扩展
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 警告与编码：按编译器各选最佳实践
if(MSVC)
    # /utf-8 尤其关键：MSVC 默认按本地码页（中文系统是 GBK）读源文件，
    # 不加它，我们带中文注释的 UTF-8 源文件会乱码甚至报错
    add_compile_options(/W4 /permissive- /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# 内存检测
option(STL_ENABLE_ASAN "启用 AddressSanitizer（内存错误检测）" OFF)
if(STL_ENABLE_ASAN)
    if(MSVC)
        add_compile_options(/fsanitize=address)
        add_link_options(/INCREMENTAL:NO) # ASan 元数据与增量链接不兼容，显式关闭以消除 LNK4300
    else()
        add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address)
    endif()
endif()

# 启用测试
enable_testing()

# STL 学习库
add_library(stl STATIC src/string.cpp)
target_include_directories(stl PUBLIC include)

# ---- 测试框架：Catch2 ----
set(CATCH_INSTALL_DOCS OFF CACHE BOOL "" FORCE)
set(CATCH_INSTALL_EXTRAS OFF CACHE BOOL "" FORCE)
set(CATCH_BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(CATCH_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CATCH_BUILD_EXTRA_TESTS OFF CACHE BOOL "" FORCE)

add_subdirectory(third_party/catch2)

# 屏蔽 Catch2 编译警告
foreach(catch2_target Catch2 Catch2WithMain)
    if(TARGET ${catch2_target})
        target_compile_options(${catch2_target} PRIVATE
            $<$<CXX_COMPILER_ID:MSVC>:/W0>
            $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-w>)
    endif()
endforeach()

# C1 学习用例：先放一个 smoke test，C1-2 继续扩展
add_executable(test_catch2_learning tests/test_catch2_learning.cpp)
target_link_libraries(test_catch2_learning PRIVATE stl Catch2::Catch2WithMain)

list(APPEND CMAKE_MODULE_PATH
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/catch2/extras")
include(Catch)
catch_discover_tests(test_catch2_learning
    DISCOVERY_MODE PRE_TEST
    ADD_TAGS_AS_LABELS)

# C2：String 契约测试（与旧 mini_test 测试双跑）
add_executable(test_string_catch2
    tests/test_string_construction.cpp
    tests/test_string_copy_move.cpp
    tests/test_string_capacity.cpp
    tests/test_string_access.cpp
    tests/test_string_append.cpp
    tests/test_string_compare.cpp
    tests/test_string_io.cpp
    tests/test_string_iterator.cpp
    tests/test_string_erase_insert.cpp)
target_link_libraries(test_string_catch2 PRIVATE stl Catch2::Catch2WithMain)
target_include_directories(test_string_catch2 PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/tests")
if(MSVC)
    target_compile_options(test_string_catch2 PRIVATE /MP)
endif()

catch_discover_tests(test_string_catch2
    DISCOVERY_MODE PRE_TEST
    ADD_TAGS_AS_LABELS)


# 测试 String
add_executable(test_string tests/test_string.cpp)
target_link_libraries(test_string PRIVATE stl)
add_test(NAME string COMMAND test_string)

# 示例程序（库的"消费者"）
add_executable(hello examples/hello.cpp)
target_link_libraries(hello PRIVATE stl)

# 最简测试：M1 引入微型断言框架前的过渡形态
add_executable(test_version tests/test_version.cpp)
target_link_libraries(test_version PRIVATE stl)
add_test(NAME version COMMAND test_version)


# 第 2 课调试训练靶场（故意埋了 bug 的练习程序）
add_executable(debug_demo examples/debug_demo.cpp)


# M2 前置演示：浅拷贝 double-free（配合 *-asan preset 使用）
add_executable(copy_disaster examples/copy_disaster.cpp)

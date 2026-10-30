// tests/mini_test.hpp —— 微型断言框架（M1 起使用，随课程生长）
// 设计目标：
//   a. 不依赖 <cassert>（Release 的 NDEBUG 会静默移除 assert——AGENTS.md §5）
//   b. 失败即计数并打印位置；main 以失败数作退出码 → CTest 可直接判红绿
#pragma once

#include <cstdio>

namespace mini_test {

inline int& failure_count()
{
    static int count = 0;
    return count;
}

inline void report_failure(const char* file, int line, const char* expr)
{
    ++failure_count();
    std::fprintf(stderr, "[FAIL] %s:%d  %s\n", file, line, expr);
}

}  // namespace mini_test

// CHECK(cond)：条件为假即记录失败
#define CHECK(cond)                                                 \
    do {                                                            \
        if (!(cond)) {                                              \
            ::mini_test::report_failure(__FILE__, __LINE__, #cond); \
        }                                                           \
    } while (0)

// CHECK_EQ(a, b)：相等断言。失败只打印表达式文本，打印"值"留作 M2 的框架升级练习
#define CHECK_EQ(a, b)                                                     \
    do {                                                                   \
        if (!((a) == (b))) {                                               \
            ::mini_test::report_failure(__FILE__, __LINE__, #a " == " #b); \
        }                                                                  \
    } while (0)

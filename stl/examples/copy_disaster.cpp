// examples/copy_disaster.cpp —— M2 前置演示：默认拷贝的"浅拷贝之灾"
//
// 本文件用最朴素的 struct 复现 M1 已用 = delete 拦住的错误：
// 编译器默认生成的拷贝 = 逐成员按位拷贝 → 两个对象共享同一块堆内存
// → 析构时同一块内存被 delete[] 两次 → double free。
//
// 运行（ASan 构建）：
//   WSL:     ./build/linux-gcc-asan/copy_disaster
//   Windows: 须在 "x64 Native Tools Command Prompt for VS 2019" 中运行
//            （ASan 运行时 DLL 靠开发者环境注入的 PATH 才能找到）
#include <cstddef>
#include <cstdio>
#include <cstring>

namespace {

// 故意不写拷贝控制：编译器默默生成浅拷贝版本
struct Naive {
    char* data;
    std::size_t size;

    explicit Naive(const char* s) : data(new char[std::strlen(s) + 1]), size(std::strlen(s))
    {
        std::memcpy(data, s, size + 1);
    }

    ~Naive() { delete[] data; }
};

}  // namespace

int main()
{
    Naive a("hello");
    Naive b = a;  // ← 浅拷贝：b.data 与 a.data 指向同一块内存

    std::printf("a.data = %p\n", static_cast<void*>(a.data));
    std::printf("b.data = %p   (same address = one buffer = disaster)\n",
                static_cast<void*>(b.data));
    return 0;
}  // a、b 先后析构：同一块内存被 delete[] 两次 → ASan 报 double-free

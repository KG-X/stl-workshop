// 第 2 课 · 调试训练靶场
// 任务：找出 guard 被破坏的根因。提示：断点说话，注释会骗人。
#include <cstring>
#include <iostream>

namespace {

struct Board {
    char buf[8];
    char guard[8];
};

// 把 src 复制进 dst，容量为 capacity；返回最终字符数
int copy_into(char* dst, int capacity, const char* src) {
    int n = static_cast<int>(std::strlen(src));
    if (n > capacity - 1) {
        //n = capacity;                 // 错误
        n = capacity - 1;               // 给 '\0' 预留一格
    }
    for (int i = 0; i < n; ++i) {
        dst[i] = src[i];
    }
    dst[n] = '\0';                  // ← 老师这里是不是手滑了？
    return n;
}

}  // namespace

int main() {
    Board board{};
    std::strcpy(board.guard, "GUARD");

    const char* msg = "ABCDEFGHIJ"; // 10 字符 > 容量 8 → 走截断分支
    int written = copy_into(board.buf, 8, msg);

    std::cout << "written = " << written << '\n';
    std::cout << "buf     = " << board.buf << '\n';
    std::cout << "guard   = " << board.guard << '\n';
    return 0;
}
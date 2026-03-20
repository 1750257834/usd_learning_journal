#include <iostream>
#include <chrono>
// 死代码是指计算结果永远不被使用的代码。
// 编译器会自动消除死代码（Dead Code Elimination，DCE）
// 目的是提高效率
// 在指令测量中，如果循环计算结果不使用，可能整个循环都被优化掉

int main() {
    constexpr int N = 100000000;
    int sum = 0;

    auto start = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < N; ++i) {
        sum += 1;  // sum 没有被使用
    }

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;

    std::cout << "Elapsed: " << elapsed.count() << " s\n";
    return 0;
}
// g++ dead_code.cpp -O2 -o dc  
// Elapsed: 4.3e-08 s

// g++ dead_code.cpp -O0 -o dc
// Elapsed: 0.170563 s
#include <iostream>
#include <chrono>

int main() {
    constexpr int N = 100000000;
    volatile int sum = 0;  // 防止优化掉

    auto start = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < N; ++i) {
        sum += 1;
    }

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;

    std::cout << "Elapsed: " << elapsed.count() << " s\n";
    return 0;
}
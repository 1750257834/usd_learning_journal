#include <iostream>
#include <chrono>

int main() {
    constexpr int N = 100000000;
    volatile int sum = 0;

    auto start = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < N; ++i) {
        sum = sum + 1;  // 每次依赖前一次
    }

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;

    std::cout << "Elapsed dependent sum: " << elapsed.count() << " s\n";
    return 0;
}
#include <iostream>
#include <chrono>

int main() {
    constexpr int N = 100000000;
    volatile int sum1 = 0, sum2 = 0;

    auto start = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < N; ++i) {
        sum1 += 1;
        sum2 += 1;  // CPU 可同时执行
    }

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;

    std::cout << "Elapsed independent sums: " << elapsed.count() << " s\n";
    return 0;
}
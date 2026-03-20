#include <iostream>
#include <chrono>

int main() {
    constexpr int N = 100000000;
    volatile int sum = 0;

    auto start = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < N; i += 4) {
        sum += 1;
        sum += 1;
        sum += 1;
        sum += 1;
    }

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;

    std::cout << "Elapsed with loop unrolling: " << elapsed.count() << " s\n";
    return 0;
}
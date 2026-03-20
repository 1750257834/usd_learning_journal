#include <iostream>
#include <vector>
#include <numeric>
#include <chrono>
#include <algorithm>
#include <random>

// 分配 64MB 的数据，远超一般 L1 (32KB) 和 L2 (256KB) 的容量
constexpr size_t DATA_SIZE = 64 * 1024 * 1024 / sizeof(int); 
constexpr size_t PAGE_SIZE = 4096; // 典型的页大小
constexpr size_t STRIDE = PAGE_SIZE / sizeof(int); // 跨页步长 (1024 个 int)

// 阻止编译器优化掉计算结果
volatile int global_sum = 0;

void benchmark(const std::string& name, auto func) {
    auto start = std::chrono::high_resolution_clock::now();
    func();
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> ms = end - start;
    std::cout << name << " 耗时: " << ms.count() << " ms\n";
}

int main() {
    std::vector<int> data(DATA_SIZE, 1);
    int sum = 0;

    // ==========================================
    // 模式一：完美的顺序访问 (硬件的最爱)
    // ==========================================
    benchmark("1. 顺序访问 (Sequential)", [&]() {
        sum = 0;
        // 连续读取，完美利用 Cache Line，完美激活硬件预取器
        for (size_t i = 0; i < DATA_SIZE; ++i) {
            sum += data[i];
        }
        global_sum = sum; 
    });

    // ==========================================
    // 模式二：灾难性的步长跳跃 (组相联冲突 + TLB 杀手)
    // ==========================================
    benchmark("2. 跨页步长访问 (Stride 4096B)", [&]() {
        sum = 0;
        // 每次跳跃 4096 字节。
        // 总共也只读 DATA_SIZE 个元素，通过取模绕回
        size_t index = 0;
        for (size_t i = 0; i < DATA_SIZE; ++i) {
            sum += data[index];
            index = (index + STRIDE) % DATA_SIZE;
        }
        global_sum = sum;
    });

    // ==========================================
    // 模式三：完全随机访问 (预取器克星)
    // ==========================================
    // 提前生成打乱的索引数组，模拟链表的乱序指针追逐
    std::vector<size_t> indices(DATA_SIZE);
    std::iota(indices.begin(), indices.end(), 0);
    std::mt19937 gen(42);
    std::shuffle(indices.begin(), indices.end(), gen);

    benchmark("3. 随机访问 (Random/Pointer Chasing)", [&]() {
        sum = 0;
        for (size_t i = 0; i < DATA_SIZE; ++i) {
            // 下一次读取的地址完全不可预测
            sum += data[indices[i]];
        }
        global_sum = sum;
    });

    return 0;
}

// g++ cache_miss.cpp -std=c++20 -O3 -o cm3
// 监测 L1 数据缓存未命中率 和 TLB 未命中率
// perf stat -e L1-dcache-loads,L1-dcache-load-misses,dTLB-loads,dTLB-load-misses ./cm3

// 跑 模式一 时，你会看到极高的 L1 命中率和极低的 TLB Miss。

// 跑 模式二 时，你会看到 L1-dcache-load-misses 暴增（组相联冲突），同时 dTLB-load-misses 出现雪崩。

// 跑 模式三 时，你会看到极高的 Cache Miss，因为预取失效，而且没有 Cache Line 重用。

// 这正是为什么在写矩阵乘法、图计算或者处理大规模结构体数组（AoS vs SoA）时，我们必须绞尽脑汁去做循环分块（Loop Tiling）、内存对齐 Padding 等操作——本质上都是为了把代码的访存行为，强行扭转成模式一的样子。
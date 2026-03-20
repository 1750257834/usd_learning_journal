# mystery程序详解

mystery系列程序是《Understanding Software Dynamics》中的核心练习，通过这些程序你可以亲手测量和发现计算机系统的行为。本章将详细解析每个mystery程序的设计思想和测量方法。

## mystery0：测量指令执行时间

### 程序目标

测量一条简单加法指令需要多少个CPU周期。

### 源代码分析

```cpp
#include <stdint.h>
#include <stdio.h>
#include "timecounters.h"

static const int kIterations = 1000 * 1000000;

int main() {
    uint64_t sum = 0;

    int64_t startcy = GetCycles();
    for (int i = 0; i < kIterations; ++i) {
        sum += 1;
    }
    int64_t elapsed = GetCycles() - startcy;

    printf("%d iterations, %lu cycles, %4.2f cycles/iteration\n", 
           kIterations, elapsed, (double)elapsed / kIterations);
    return 0;
}
```

### 问题与思考

1. 编译器会优化掉这个循环吗？
2. 循环本身有开销吗？
3. 测量结果应该接近1 cycle还是更多？

### 预期vs实际

- **理想情况**：1 cycle/iteration（每条加法指令1个周期）
- **实际情况**：通常显示4-10+ cycles/iteration

### 原因分析

1. **死代码消除**：如果sum没有被使用，编译器会删除整个循环
2. **循环控制开销**：每次循环需要增加i、检查条件、跳转
3. **CPU流水线**：指令需要经过多个流水线阶段

## mystery1：防止优化

### 程序目标

确保编译器不会优化掉要测量的代码。

### 源代码分析

```cpp
#include <stdint.h>
#include <stdio.h>
#include <time.h>		// time()
#include "timecounters.h"

static const int kIterations = 1000 * 1000000;

int main() { 
    uint64_t sum = 0;

    // 使用运行时的值作为增量，防止编译器优化
    time_t t = time(NULL);	// 一个编译器不知道的数字
    int incr = t & 255;		// 未知增量 0..255

    int64_t startcy = GetCycles();
    for (int i = 0; i < kIterations; ++i) {
        sum += incr;
    }
    int64_t elapsed = GetCycles() - startcy;
    double felapsed = elapsed;

    printf("%d iterations, %lu cycles, %4.2f cycles/iteration\n", 
            kIterations, elapsed, felapsed / kIterations);
  
    return 0;
}
```

### 关键技巧

1. **使用time()**：返回值是运行时决定的，编译器无法预测
2. **按位与**：让增量在0-255范围内变化
3. **sum保持活跃**：确保计算结果被使用

### 运行结果

运行结果应该显示更高的cycles/iteration，因为：

1. 每次迭代的值不同（incr在0-255之间）
2. CPU需要处理数据依赖

## mystery2：缓存测试

### 程序目标

测量和发现缓存特性，包括：

- 缓存行大小
- 缓存总大小
- 缓存关联度

### 核心思想

创建一个大数组，以不同步幅访问它，观察访问时间的变化。

### 三种访问模式

```cpp
// 1. Naive模式：直接索引
for (int i = 0; i < 256; i += 4) {
    sum += pairptr[0 * pairstride].data;
    // ...
}

// 2. Linear模式：顺序链表访问
Pair* pairptr = MakeLongList(ptr, bytesize, bytestride, true);
for (int i = 0; i < 256; i += 4) {
    pairptr = pairptr->next;
    // ...
}

// 3. Scrambled模式：乱序链表访问
Pair* pairptr = MakeLongList(ptr, bytesize, bytestride, false);
// 使用伪随机顺序打乱，禁用硬件预取
```

### 预期结果

```
stride[16] naive 5 cy/ld, linear 3 cy/ld, scrambled 3 cy/ld
stride[32] ...
stride[64] naive 8 cy/ld, linear 4 cy/ld, scrambled 4 cy/ld
stride[128] naive 80 cy/ld, linear 80 cy/ld, scrambled 80 cy/ld
```

### 解读

- **stride < 64**：数据在同一个缓存行内，访问快
- **stride ≈ 64**：跨越缓存行，需要加载新缓存行
- **stride > 缓存大小**：完全缓存未命中，访问最慢

## mystery3：磁盘I/O测试

### 程序目标

测量磁盘/SSD的读写性能特征。

### 程序设计

```cpp
// 创建一个大文件（40MB）
static const int kMaxArraySize = 40 * 1024 * 1024;

// 异步读取文件
ssize_t bytesread = aio_read(&aiocbp);

// 扫描缓冲区，检测每个4KB块何时被读取
while(aio_error(&aiocbp) == EINPROGRESS) {
    // 检测每个块何时从磁盘加载完成
}
```

### 关键特性

1. **异步I/O**：使用aio_read实现非阻塞读取
2. **时间戳记录**：记录每个4KB块何时被读取完成
3. **可视化输出**：生成ASCII艺术和JSON格式的时序图

### 输出示例

```
Read: 4KB block delta times in usec
  . <10us delta-time
  b<20 c<30 d<40 e<50 f<60 g<70 h<80 i<90 j<100us
  1<200 2<300 3<400 4<500 5<600 6<700 7<800 8<900 9<1000us
  B<2 C<3 D<4 E<5 F<6 G<7 H<8 I<9 J<10.. Y<25ms
  + >=25ms delta-time
```

### 观察要点

- **顺序读取**：大部分时间很短（.或字母）
- **随机访问**：会出现较长的时间（数字或大写字母）
- **SSD vs 机械硬盘**：SSD的时间更一致，机械硬盘有明显的时间波动

## mystery23和mystery25：更多练习

### mystery23：网络相关

这个程序可能涉及网络延迟的测量。

### mystery25：高级缓存

探索更复杂的缓存行为。

## 如何运行这些程序

### 编译

```bash
cd understanding-software-dynamics

# 编译单个程序
g++ -O2 mystery0.cc timecounters.h -o mystery0
g++ -O2 mystery1.cc timecounters.h -o mystery1
g++ -O2 mystery2.cc timecounters.h polynomial.h -o mystery2

# mystery3需要更多库
g++ -O2 mystery3.cc timecounters.h polynomial.h -o mystery3
```

### 运行

```bash
# 运行并观察输出
./mystery0
./mystery1
./mystery2
./mystery3 /path/to/test/file
```

### 分析结果

1. 记录运行时间
2. 比较不同优化级别(-O0 vs -O2)
3. 尝试理解为什么会有这样的结果

## 练习建议

### 练习1：验证mystery0

1. 运行mystery0，记录结果
2. 添加volatile再次运行，比较结果
3. 用不同优化级别编译并运行

### 练习2：探索mystery2

1. 运行mystery2，观察不同stride的结果
2. 绘制时间vs步幅的图表
3. 推断缓存行大小和缓存总大小

### 练习3：测量mystery3

1. 在不同磁盘上运行（SSD vs 机械硬盘）
2. 比较顺序读和随机读的时间差异
3. 分析输出中的时间模式

## 总结

mystery程序的核心价值：

1. **实测为王**：不依赖理论，直接测量
2. **发现规律**：通过实验发现系统的真实行为
3. **理解原理**：将测量结果与硬件原理对应起来
4. **验证假设**：用实验验证你的猜想

## 下一步

- 阅读源代码并自己运行这些程序
- 尝试修改程序来测试不同的假设
- 继续学习[性能优化实践](./06-性能优化实践.md)

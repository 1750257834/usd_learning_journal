# 监测 L1 数据缓存未命中率 和 TLB 未命中率
perf stat -e L1-dcache-loads,L1-dcache-load-misses,dTLB-loads,dTLB-load-misses ./cm3
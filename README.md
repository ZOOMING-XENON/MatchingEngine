# Matching Engine From Scratch
这个仓库主要有以下作用：
1. 学习matching engine底层实现机制
2. 学习大型c++项目编写方式，深入理解CICD，DDD，SOLID等开发方式，提升动手能力
3. 学习项目管理，充分运用git
4. 深入理解计算机系统，如何实现高并发，低延迟并且保证系统稳定性
进阶要求：我看到了一个帖子https://segmentfault.com/a/1190000047559779 这个里面有更现代化的技术栈，但是目前先不考虑

# 当前CMake的方法
```cmd
cmake -S . -B build          # 生成构建文件（只需第一次，或改了 CMakeLists 后）
cmake --build build         # 编译
ctest --test-dir build --output-on-failure   # 运行测试
```
---
# 阶段一小结：
实现方式vector，增加使用insert，删除使用erase，没有优化搜索（全部是itorator迭代），本身排序流程：在load里面是先load然后调用sort简单粗暴，在submit里面则是使用遍历找合适位置然后insert的方式
## 数据结构概览
```cpp
using Price = std::int64_t;
using Quantity = std::int64_t;
enum class DIRECTION{Ask,Bid};
enum class TYPE{GTC,IOC,FOK};
struct ORDER{
    std::string order_id;
    TYPE type=TYPE::IOC;
    Price price;
    Quantity quantity;
    DIRECTION direction = DIRECTION::Ask;
};
struct PRICE_LEVEL{
    Price price;
    std::vector<ORDER*> order_list;

};
struct ORDER_BOOK{
    DIRECTION direction = DIRECTION::Ask;
    std::vector<PRICE_LEVEL*> price_level;
    using const_itorator = std::vector<PRICE_LEVEL*>::const_iterator;
    using itorator = std::vector<PRICE_LEVEL*>::iterator;
};
```

## 功能描述
loader支持读入csv的内容，自动排序存入ORDER_BOOK结构体中
submit支持提交新单并且实时撮合
cancel支持撤单

## 性能统计
测试模块设计
```
MatchingEngine/
  ├── CMakeLists.txt
  ├── include/
  ├── src/
  ├── test/
  └── bench/
      ├── CMakeLists.txt
      ├── bench_engine.cpp 测试运行的逻辑
      ├── workloads.h 场景配置
      └── workloads.cpp 按照配置生成初始挂单和请求序列
```
基线设计与数据集准备：
测试平台以及方法：
benchmark的编译：
```
  cmake -S . -B build
  cmake --build build --target bench_engine
  .\build\bench\bench_engine.exe
```
### google benchmark
为了详细到函数，我借用了Google Benchmark. 但是一般工程中也可能直接用gprof和perf直接观察（Linux）


benchmark的cmake编译指令：
```
 cmake --build build-bench --target bench_engine
  .\build-bench\bench\bench_engine.exe --benchmark_list_tests
  .\build-bench\bench\bench_engine.exe --benchmark_filter=BM_SubmitBatch
  --benchmark_repetitions=5
```
在benchmark中测试需要#define IGNORE_COUT成为BENCHMARK模式，忽略所有cout
第一版测试数据为：
```cmd
2026-12-07T23:31:59+08:00
Running E:\MatchingEngine\build-bench\bench\bench_engine.exe
Run on (24 X 3686 MHz CPU s)
CPU Caches:
  L1 Data 48 KiB (x24)
  L1 Instruction 64 KiB (x24)
  L2 Unified 3072 KiB (x24)
  L3 Unified 36864 KiB (x1)
--------------------------------------------------------------------------
Benchmark                                Time             CPU   Iterations
--------------------------------------------------------------------------
BM_SubmitBatch/real_time               160 us          160 us         4403
BM_SubmitBatch/real_time               160 us          160 us         4403
BM_SubmitBatch/real_time               157 us          156 us         4403
BM_SubmitBatch/real_time               157 us          160 us         4403
BM_SubmitBatch/real_time               159 us          149 us         4403
BM_SubmitBatch/real_time_mean          158 us          157 us            5
BM_SubmitBatch/real_time_median        159 us          160 us            5
BM_SubmitBatch/real_time_stddev       1.35 us         4.63 us            5
BM_SubmitBatch/real_time_cv           0.85 %          2.95 %             5
```

### linux gprof 工具
首先我的环境是windows11 wsl
使用指令
```
cmake -S . -B build-gprof -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_CXX_FLAGS="-pg"    -DCMAKE_EXE_LINKER_FLAGS="-pg"

cmake --build build-gprof --target bench_engine

cd /mnt/e/MatchingEngine/build-gprof

./bench/bench_engine     --benchmark_filter='^BM_SubmitBatch' --benchmark_min_time=2s

gprof -b ./bench/bench_engine gmon.out > gprof-report.txt
```

```
Flat profile:

Each sample counts as 0.01 seconds.
  %   cumulative   self              self     total           
 time   seconds   seconds    calls  ms/call  ms/call  name    
 18.75      0.09     0.09 81835463     0.00     0.00  void std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> >::_M_construct<true>(char const*, unsigned long)
 18.75      0.18     0.09 50486984     0.00     0.00  submit(ORDER, ORDER_BOOK&, ORDER_BOOK&)
 18.75      0.27     0.09                             _init
 10.42      0.32     0.05 64453273     0.00     0.00  find_tradable_level(ORDER const&, ORDER_BOOK&)
  8.33      0.36     0.04 60431757     0.00     0.00  find_best(ORDER_BOOK&)
  8.33      0.40     0.04 33383428     0.00     0.00  _add(ORDER, ORDER_BOOK&)
  6.25      0.43     0.03 17898988     0.00     0.00  std::mersenne_twister_engine<unsigned long, 32ul, 624ul, 397ul, 31ul, 2567483615ul, 11ul, 4294967295ul, 7ul, 2636928640ul, 15ul, 4022730752ul, 18ul, 1812433253ul>::operator()()
  6.25      0.46     0.03  5087460     0.00     0.00  void std::vector<ORDER*, std::allocator<ORDER*> >::_M_realloc_append<ORDER*>(ORDER*&&)
  4.17      0.48     0.02        5     4.00    78.00  BM_SubmitBatch(benchmark::State&)
```

### 疑问
```
set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "Build Google Benchmark's own tests")
add_subdirectory(benchmark)
add_subdirectory(bench)
```
是干什么的

回答

## 测试设计
测试文件分别为test\e2e 以及 test\unit，二者对应端到端的整体测试和单元测试：

## 还需要完成
1. 设计测试基线，记录当前的性能表现
2. 完善测试代码和cases，实现CI，部署github
3. 搞清楚下一阶段优化目标是什么
4. 加强安全性和规范性，例如设计模式，const，static等的使用，以及面向对象的编程方式

## 发现的问题
1. 现在的逻辑还需要loader，但是无论是读入csv（加一个adapter衔接submit）还是撮合，似乎只用submit就足够了



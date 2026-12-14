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
```powershell
  cmake -S . -B build
  cmake --build build --target bench_engine
  .\build\bench\bench_engine.exe
```
### google benchmark
为了详细到函数，我借用了Google Benchmark. 但是一般工程中也可能直接用gprof和perf直接观察（Linux）


benchmark的cmake编译指令：
```powershell
 cmake --build build-bench --target bench_engine
  .\build-bench\bench\bench_engine.exe --benchmark_list_tests
  .\build-bench\bench\bench_engine.exe --benchmark_filter=BM_SubmitBatch
  --benchmark_repetitions=5
```
在benchmark中测试需要#define IGNORE_COUT成为BENCHMARK模式，忽略所有cout
第一版测试数据为：
```powershell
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

注意，BENCHMARK使用了 UseRealTime(),测量的包括cpu时间和线程调度时间

---
version2：借助gpt优化了一下google benchmark的写法，这个玩意网上没找到很合适的手册，其state的成员方法有很多我都不知道，g老师提供了挺多新思路
新的编译方法：
```powershell
cmake --build build-bench --target bench_engine

.\build-bench\bench\bench_engine.exe --benchmark_report_aggregates_only=true --benchmark_out=build-bench\bench\report.json --benchmark_out_format=json
//运行全部用例并保存报告

.\build-bench\bench\bench_engine.exe --benchmark_filter=BM_Cancel --benchmark_report_aggregates_only=true
//只跑撤单用例
```
| 命令部分 | 含义 |
|---|---|
| .\build-bench\bench\bench_engine.exe | 从当前目录运行 benchmark 程序。没有指定过滤条件时，会运行全部已注册的用例。 |
| --benchmark_report_aggregates_only=true | 控制台只显示重复运行的汇总统计，包括均值 mean、中位数 median、标准差 stddev 和变异系数 cv。 |
| --benchmark_out=build-bench\bench\report.json | 将报告写入指定文件。控制台仍会显示结果。 |
| --benchmark_out_format=json | 指定文件报告使用 JSON 格式，方便之后用脚本读取或比较。 |

### Benchmark 结果

数据取自 `report.json` 的中位数记录。`time_per_order` 已从秒/单换算为纳秒/单。

| 测试函数名 | time_unit | orders_per_batch | time_per_order（ns/单） |
|---|---|---:|---:|
| `BM_CrossMatchFromScratch` | `ns` | 4000 | 29.85 |
| `BM_PureSubmit` | `ns` | 2000 | 20.81 |
| `BM_FullMatch/GTC` | `ns` | 2000 | 9.52 |
| `BM_FullMatch/IOC` | `ns` | 2000 | 9.68 |
| `BM_FullMatch/FOK_ExactLiquidity` | `ns` | 2000 | 28.13 |
| `BM_FullMatch/FOK_ExtraLiquidity` | `ns` | 2000 | 30.40 |
| `BM_NoLiquidity/IOC` | `ns` | 2000 | 20.15 |
| `BM_NoLiquidity/FOK` | `ns` | 2000 | 42.33 |
| `BM_Cancel` | `ns` | 2000 | 11.81 |

### linux gprof 工具
首先我的环境是windows11 wsl
使用指令
```powershell
cmake -S . -B build-gprof -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_CXX_FLAGS="-pg"    -DCMAKE_EXE_LINKER_FLAGS="-pg"

cmake --build build-gprof --target bench_engine

cd /mnt/e/MatchingEngine/build-gprof

./bench/bench_engine  --benchmark_min_time=2s

gprof -b ./bench/bench_engine gmon.out > gprof-report.txt
```

结果

```powershell
Flat profile:

Each sample counts as 0.01 seconds.
  %   cumulative   self              self     total           
 time   seconds   seconds    calls   s/call   s/call  name    
 34.21      2.99     2.99                             _init
 31.58      5.75     2.76 2033053892     0.00     0.00  submit(ORDER, ORDER_BOOK&, ORDER_BOOK&)
  9.95      6.62     0.87       20     0.04     0.22  (anonymous namespace)::BM_NoLiquidity(benchmark::State&, TYPE)
  6.64      7.20     0.58 1304391850     0.00     0.00  find_tradable_level(ORDER const&, ORDER_BOOK&)
  6.64      7.78     0.58 423065550     0.00     0.00  _add(ORDER, ORDER_BOOK&)
  3.20      8.06     0.28 423067478     0.00     0.00  void std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> >::_M_construct<true>(char const*, unsigned long)
  2.86      8.31     0.25 726142000     0.00     0.00  _calculate_and_judge_tradable_quantity(ORDER, ORDER_BOOK&)
  2.75      8.55     0.24   422912     0.00     0.00  (anonymous namespace)::clear_book(ORDER_BOOK&)
  1.49      8.68     0.13       10     0.01     0.13  (anonymous namespace)::BM_PureSubmit(benchmark::State&)
  0.34      8.71     0.03 29437314     0.00     0.00  void std::vector<ORDER*, std::allocator<ORDER*> >::_M_realloc_append<ORDER*>(ORDER*&&)
  0.23      8.73     0.02  2029556     0.00     0.00  benchmark::ThreadCPUUsage()
  0.11      8.74     0.01  1014778     0.00     0.00  benchmark::State::PauseTimingImpl()
  0.00      8.74     0.00  2247900     0.00     0.00  find_best(ORDER_BOOK&)
  0.00      8.74     0.00  1562750     0.00     0.00  std::mersenne_twister_engine<unsigned long, 32ul, 624ul, 397ul, 31ul, 2567483615ul, 11ul, 4294967295ul, 7ul, 2636928640ul, 15ul, 4022730752ul, 18ul, 1812433253ul>::operator()()
  0.00      8.74     0.00  1014778     0.00     0.00  benchmark::State::ResumeTimingImpl()
```

### 疑问
```cmake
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


---

# 持续集成CI配置步骤
## 第一步，新建分支

```powershell
cd /d E:\MatchingEngine
git status
git switch -c ci/bootstrap
```

## 第二步，配置workflow的yml文件

```yaml
name: CI

on:
  pull_request:
    branches: [main]
  push:
    branches: [main]

permissions:
  contents: read

jobs:
  build-and-test:
    runs-on: ubuntu-latest

    steps:
      - name: Checkout code
        uses: actions/checkout@v6

      - name: Configure
        run: cmake -S . -B build-ci -DCMAKE_BUILD_TYPE=Debug -DMATCHING_ENGINE_BUILD_BENCHMARKS=OFF

      - name: Build
        run: cmake --build build-ci --parallel

      - name: Test
        run: ctest --test-dir build-ci --output-on-failure --no-tests=error
```

其中
```yaml
on:
  pull_request:
    branches: [main]
  push:
    branches: [main]
```
表示什么时候触发这个自动运行程序，在main上pr或者push的时候触发

```yaml
- name: Checkout code
        uses: actions/checkout@v6
```

表示将我的repo的代码checkout到github官方的机器上，即`将触发这次 CI 的仓库代码检出到 GitHub Actions 服务器的工作目录中`
其中actions是组织，checkout是命令，@v6是版本号
GitHub Actions 的 Runner 就像一台临时租用的 Ubuntu 服务器，这样，即使本地没有编译，GitHub 也可以在每次提交或 PR 时，自动检查 MatchingEngine 是否能够正常编译和运行。

后面每次修改功能，可以在分支ci/bootstrap上面做，git add commit push到分支后，在github的pull request页面创建pr，将新分支融到main里面，此时，我们的yml脚本就会自动执行，执行成功效果如下图
![alt text](image.png)


### 小问题
git add警告：
```powershell
(base) PS E:\MatchingEngine> git add README.md
warning: in the working copy of 'README.md', LF will be replaced by CRLF the next time Git touches it
```
原因是当前项目存储的文件换行符格式不统一，windows常用crlf换行，linux和macos用lf，解决方法是新增了一个`.gitattributes`文件，手动规定所有换行符格式

---

# 阶段二

## 1. 提升当前ctest的正确性
当前ctest注册的测试文件共有的问题是缺乏assert，只打印盘口，不管正不正确都会返回0，ctest框架认为这种情况是测试通过，最终执行结果如下：
```powershell
cmake -S . -B build/v1-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/v1-debug --parallel
ctest --test-dir build/v1-debug --output-on-failure --no-tests=error
```
输出：
```powershell
(base) PS E:\MatchingEngine> ctest --test-dir build/v1-debug --output-on-failure --no-tests=error
Test project E:/MatchingEngine/build/v1-debug
    Start 1: test_input
1/6 Test #1: test_input .......................   Passed    0.04 sec
    Start 2: test_submit
2/6 Test #2: test_submit ......................   Passed    0.03 sec
    Start 3: test_GTC
3/6 Test #3: test_GTC .........................   Passed    0.03 sec
    Start 4: test_FOK
4/6 Test #4: test_FOK .........................   Passed    0.04 sec
    Start 5: test_engine
5/6 Test #5: test_engine ......................   Passed    0.03 sec
    Start 6: test_cancel
6/6 Test #6: test_cancel ......................   Passed    0.04 sec

100% tests passed out of 6
Total Test time (real) =   0.21 sec
```

注意，ctest的默认行为是检查return的值，如果return的值非0则报错，所以在设计ctest的单元的时候，不要用assert，转而使用类似
```cpp
if (Ask.price_level.size() != 1) {
    std::cerr << "Expected one ask price level after insufficient FOK, got "
              << Ask.price_level.size() << '\n';
    return 1;
}
```
这样子的判定方法

修改好test_FOK这个典型后，执行
```powershell
cmake -S . -B build/v1-debug -DCMAKE_BUILD_TYPE=Debug &&
cmake --build build/v1-debug --target test_FOK --parallel &&
ctest --test-dir build/v1-debug -R '^test_FOK$' --output-on-failure --no-tests=error
```
#### 解释-DCMAKE_BUILD_TYPE=Debug

拆开看，-D 用来设置 CMake 缓存变量，CMAKE_BUILD_TYPE 是变量名，Debug 是它的值。

在你用 WSL 的 Makefiles 或 Ninja 构建时，这会选择 Debug 构建配置，通常会生成调试信息，方便用 GDB 看源码行号和变量。它影响的是怎么编译。即使你把构建目录取名为 build/v1-debug，目录名本身也不会启用 Debug。

#### 解释-R '^test_FOK$'

-R 的长选项是 --tests-regex，意思是用正则表达式筛选 CTest 注册的测试名称。

| 写法 | 匹配效果 |
|---|---|
| -R 'test_FOK' | 匹配所有包含 test_FOK 的名字，例如 test_FOK 和 test_FOK_partial。 |
| -R '^test_FOK$' | 只匹配名字恰好是 test_FOK 的测试。 |

^ 匹配名字的开头，$ 匹配名字的结尾。两者夹住 test_FOK，就要求整个名字完全相同。外面的单引号让 WSL 的 shell 把正则原样传给 CTest

测试通过
```powershell
(base) PS E:\MatchingEngine> ctest --test-dir build/v1-debug -R '^test_FOK$' 
Test project E:/MatchingEngine/build/v1-debug
    Start 4: test_FOK
1/1 Test #4: test_FOK .........................   Passed    0.03 sec

100% tests passed out of 1

Total Test time (real) =   0.04 sec
```

因为已经搞懂了ctest的代码编写原理，所以其余的unit和e2e的代码让G老师改了(doge)

## 2.修改结构体，优化时间复杂度，同时实现raii

### 修改struct.h
当前存在巨大的问题：
当前 `PRICE_LEVEL` 和 `ORDER_BOOK` 分别持有裸指针的 vector。`_add` 和 `load` 用 `new` 创建对象，撤单和全成交只从 vector 擦除指针，因此被擦除对象的内存仍在。新设计由 map 按值持有档位，由 list 按值持有活动单。擦除节点和销毁 `OrderBook` 都由容器释放所拥有的对象。现状可对照 [struct.h](../include/struct.h)、[add.cpp](../src/add.cpp)、[submit.cpp](../src/submit.cpp) 和 [cancel.cpp](../src/cancel.cpp)。

### 结构体升级方式以及原因

首先为了快速从OrderID定位到具体的订单，需要新增一个map
```cpp
map<OrderID,OrderLocation>
```
其中需要注意的是OrderLocation一定要设计成一个迭代器或者含有迭代器的小结构体，因为我们的orderlist打算升级为
```cpp
std::list OrderList
```
list 优于vector的一点在于，例如有ABC要删除B的时候，list可以直接O(1)删除，vector查找最优也是二分法的O(logL)
同时正因为要使用list，所以删除的时候的寻址依据选择一个std::list<ORDER>::itorator 来记住订单位置。若选择int下标存，删除后下标往往会发生改变，因此不行。若选择ORDER* 存储，则不方便list.erase()这个只接受迭代器的。
这个时候就产生了一个疑问：指针和迭代器的区别是什么 std::list<ORDER>itorator 和ORDER*的区别是什么呢
回答：
ORDER* 记住的是 ORDER 对象的地址，std::list<ORDER>::iterator 记住的是这笔订单在链表里的位置。 两者都能读写订单，但只有 list 的迭代器能沿着链表走，也能直接传给 list::erase。

| 操作 | std::list<ORDER>::iterator it | ORDER* p |
|---|---|---|
| 前进一步 | ++it 沿链表从 B 走到 C | ++p 做的是指针算术。B、C 无需在内存里挨着，所以这种写法到不了 C。 |
| 删除 B | orders.erase(it) 直接删除 B 的节点 | 只有 p 时，还得遍历找到 B 对应的迭代器。 |

综上所述OrderLocation还是使用itorator为好。

修改重点之二，是将原本分散的ORDER_BOOK Ask 和 ORDER_BOOK Bid整合成为一个OrderBook里面的值。
同时对于之前有些违反RAII的操作进行修改，例如
```cpp
std::vector<ORDER*> order_list;
std::vector<PRICE_LEVEL*> price_level;
```
这种代码看起来人畜无害，但是却蕴含资源泄露风险。因为本质上这个struct里面的值是指向ORDER和PRICE_LEVEL的指针，而不是ORDER和PRICE_LEVEL本身，因此析构的时候只会回收指针，而不会统一管理指针指向的值。这往往会造成new了很多垃圾出来，或者试图人工管理的时候重复释放资源。
因此需要修改为
```cpp
std::vector<ORDER> order_list;
std::vector<PRICE_LEVEL> price_level;
```

---

### 2.1 修改submit为类方法

**SUBMIT_RESULT OrderBook::submit(ORDER order)**

首先，我将这个SUBMIT设计成了OrderBook类的成员，保证了RAII
在submit方法里面可以更加自由从容的调用内部函数以及成员

其次做的比较大的一个改进是进一步整合了分散的功能，对ORDER_BOOK提供了新的add和trade接口。

除此之外，PRICE_LEVEL里面加入了统计同一价格总股数的变量Quantity level_total_quantity = 0; 这将极大优化原本每次求和的FOK订单校验过程

#### 修改后验证：

因为我大改了结构体，所以很多没有重构的代码都不可以正常运行，因此我是用cmakelist独立验证了新写的cmake。为此，我在CMakeList里面配置了独立不需使用公共静态库的test

```cmake
add_executable(test_orderbook_submit
    test/unit/test_orderbook_submit.cpp
    src/orderbook.cpp)
target_include_directories(test_orderbook_submit PRIVATE ${PROJECT_SOURCE_DIR}/include)
add_test(NAME test_orderbook_submit COMMAND test_orderbook_submit)

```

为此需要的cmake执行语句是：

```powershell
cmake -S . -B build
cmake --build build --target test_orderbook_submit
ctest --test-dir build -R '^test_orderbook_submit$' --output-on-failure --no-tests=error
```

无数次debug：记住，迭代器用值接收，档位用引用修改。


---

### 2.2 在orderbook.cpp里面declare类方法cancel

优点：利用OrderBook中维护的
```cpp
std::unordered_map<OrderID,ORDER_LOCATION> location;
```
可以直接找到目标id的订单的ORDER_LOCATION，且这个ORDER_LOCATION还是一个迭代器(std::list<ORDER>::itorator)，可以直接用order_list.erase(ORDER_LOCATION)

与此同时新建test\unit\test_orderbook_cancel.cpp单独测试

```powershell
cmake -S . -B build
cmake --build build --target test_orderbook_cancel
ctest --test-dir build -R '^test_orderbook_cancel$' --output-on-failure --no-tests=error
```

debug主要是修改cancel里面的引用，依旧是迭代器用auto，真的对象才用auto&。同时cancel也要注意不光要erase掉order，还要erase掉location里的旧映射，以及若整个价格档位都被清空，则需要清空档位。

最终ctest通过
```powershell
(base) PS E:\MatchingEngine> ctest --test-dir build -R '^test_orderbook_cancel$' --output-on-failure --no-tests=error
Test project E:/MatchingEngine/build
    Start 2: test_orderbook_cancel
1/1 Test #2: test_orderbook_cancel ............   Passed    0.03 sec

100% tests passed out of 1

Total Test time (real) =   0.03 sec
```

### 2.3 在orderbook.cpp里面declare类方法modify


修改类型	保留时间优先级	重新撮合	处理方法
减少数量	是	否	原地修改
增加数量	否	否	移动到当前价格队尾
修改价格	否	是	移除后重新提交
同时修改价格和数量	否	是	移除后重新提交
数量修改为0	不适用	否	Cancel Order
价格和数量均不变	是	否	No-op

编写逻辑
1. step1 找出order
2. step2 判断类型
3. step3 不同类型调用不同cancel，或者add之类的

要注意的是，编写这些操作的时候需要注意，要维护PRICE_LEVEL.level_total_quantity,以及整个book的location映射

这个懒了，测试文件 test\unit\test_orderbook_modify.cpp 是让G老师编写的，因为之前自己写了submit和cancel的test，已经比较了解了。

```powershell
cmake -S . -B build
cmake --build build --target test_orderbook_modify
ctest --test-dir build -R '^test_orderbook_modify$' --output-on-failure --no-tests=error
```
最后测试通过

```powershell
(base) PS E:\MatchingEngine> ctest --test-dir build -R '^test_orderbook_modify$' --output-on-failure --no-tests=error
Test project E:/MatchingEngine/build
    Start 3: test_orderbook_modify
1/1 Test #3: test_orderbook_modify ............   Passed    0.03 sec
100% tests passed out of 1
Total Test time (real) =   0.04 sec
```

## 3. 性能测试

### 步骤规划
重构整个项目，删除原有实现，调整接口
1. bench\bench_engine.cpp 里面的接口调整
2. bench\workloads.cpp 里面的接口调整
3. 运行一遍benchmark和gprof ，记得include debug.h 并且关掉ENABLE_COUT的开关
4. 分析运行优化比例
5. 将旧实现的代码移除
6. 再次测试全部ctest和全部benchmark看是否报错
7. 修改.github\workflows\ci.yml 持续集成自动验证脚本
8. 保存这个分支为version2，并且push


### 修改bench代码接口
重新编译
```cmake
cmake -S . -B build-bench -G Ninja -DCMAKE_BUILD_TYPE=Release -DMATCHING_ENGINE_BUILD_BENCHMARKS=ON
cmake --build build-bench --target bench_engine
.\build-bench\bench\bench_engine.exe --benchmark_report_aggregates_only=true
```
最后一行省略 --benchmark_filter，就会跑全部 9 个用例。每个用例在代码里已配置重复 5 次。如果只想先检查用例能否跑通，把最后一行的参数换成 --benchmark_dry_run=true。

结果：
```powershell
(base) PS E:\MatchingEngine> .\build-bench\bench\bench_engine.exe --benchmark_report_aggregates_only=true                       
2026-12-14T17:01:47+08:00
Running E:\MatchingEngine\build-bench\bench\bench_engine.exe
Run on (24 X 3686 MHz CPU s)
CPU Caches:
  L1 Data 48 KiB (x24)
  L1 Instruction 64 KiB (x24)
  L2 Unified 3072 KiB (x24)
  L3 Unified 36864 KiB (x1)
-----------------------------------------------------------------------------------------------------------------------------------
Benchmark                                                                         Time             CPU   Iterations UserCounters...
-----------------------------------------------------------------------------------------------------------------------------------
BM_CrossMatchFromScratch/iterations:30/repeats:5/real_time_mean              255731 ns       312500 ns            5 items_per_second=15.6594M/s orders_per_batch=4k time_per_order=63.9327ns
BM_CrossMatchFromScratch/iterations:30/repeats:5/real_time_median            255207 ns       520833 ns            5 items_per_second=15.6736M/s orders_per_batch=4k time_per_order=63.8017ns
BM_CrossMatchFromScratch/iterations:30/repeats:5/real_time_stddev              9723 ns       285272 ns            5 items_per_second=588.904k/s orders_per_batch=0 time_per_order=2.43071ns
BM_CrossMatchFromScratch/iterations:30/repeats:5/real_time_cv                  3.80 %         91.29 %             5 items_per_second=3.76% orders_per_batch=0.00% time_per_order=3.80%
BM_PureSubmit/repeats:5/real_time_mean                                       101165 ns        96358 ns            5 items_per_second=19.7699M/s orders_per_batch=2k time_per_order=50.5824ns
BM_PureSubmit/repeats:5/real_time_median                                     101397 ns        98184 ns            5 items_per_second=19.7244M/s orders_per_batch=2k time_per_order=50.6987ns
BM_PureSubmit/repeats:5/real_time_stddev                                        350 ns         9331 ns            5 items_per_second=68.4778k/s orders_per_batch=0 time_per_order=174.969ps
BM_PureSubmit/repeats:5/real_time_cv                                           0.35 %          9.68 %             5 items_per_second=0.35% orders_per_batch=0.00% time_per_order=0.35%
BM_FullMatch/GTC/iterations:30/repeats:5/real_time_mean                       73976 ns       104167 ns            5 items_per_second=27.0377M/s orders_per_batch=2k time_per_order=36.988ns
BM_FullMatch/GTC/iterations:30/repeats:5/real_time_median                     73850 ns        0.000 ns            5 items_per_second=27.0819M/s orders_per_batch=2k time_per_order=36.925ns
BM_FullMatch/GTC/iterations:30/repeats:5/real_time_stddev                       696 ns       232924 ns            5 items_per_second=253.823k/s orders_per_batch=0 time_per_order=347.841ps
BM_FullMatch/GTC/iterations:30/repeats:5/real_time_cv                          0.94 %        223.61 %             5 items_per_second=0.94% orders_per_batch=0.00% time_per_order=0.94%
BM_FullMatch/IOC/iterations:30/repeats:5/real_time_mean                       74357 ns        0.000 ns            5 items_per_second=26.9024M/s orders_per_batch=2k time_per_order=37.1783ns
BM_FullMatch/IOC/iterations:30/repeats:5/real_time_median                     73973 ns        0.000 ns            5 items_per_second=27.0368M/s orders_per_batch=2k time_per_order=36.9867ns
BM_FullMatch/IOC/iterations:30/repeats:5/real_time_stddev                      1136 ns        0.000 ns            5 items_per_second=409.796k/s orders_per_batch=0 time_per_order=568.216ps
BM_FullMatch/IOC/iterations:30/repeats:5/real_time_cv                          1.53 %          0.00 %             5 items_per_second=1.52% orders_per_batch=0.00% time_per_order=1.53%
BM_FullMatch/FOK_ExactLiquidity/iterations:30/repeats:5/real_time_mean      3255547 ns      3229167 ns            5 items_per_second=614.345k/s orders_per_batch=2k time_per_order=1.62777us
BM_FullMatch/FOK_ExactLiquidity/iterations:30/repeats:5/real_time_median    3257933 ns      3645833 ns            5 items_per_second=613.886k/s orders_per_batch=2k time_per_order=1.62897us
BM_FullMatch/FOK_ExactLiquidity/iterations:30/repeats:5/real_time_stddev      13939 ns       570544 ns            5 items_per_second=2.62639k/s orders_per_batch=0 time_per_order=6.96941ns
BM_FullMatch/FOK_ExactLiquidity/iterations:30/repeats:5/real_time_cv           0.43 %         17.67 %             5 items_per_second=0.43% orders_per_batch=0.00% time_per_order=0.43%
BM_FullMatch/FOK_ExtraLiquidity/iterations:30/repeats:5/real_time_mean      3306949 ns      3229167 ns            5 items_per_second=604.788k/s orders_per_batch=2k time_per_order=1.65347us
BM_FullMatch/FOK_ExtraLiquidity/iterations:30/repeats:5/real_time_median    3306173 ns      3125000 ns            5 items_per_second=604.929k/s orders_per_batch=2k time_per_order=1.65309us
BM_FullMatch/FOK_ExtraLiquidity/iterations:30/repeats:5/real_time_stddev       5308 ns       232924 ns            5 items_per_second=970.596/s orders_per_batch=0 time_per_order=2.65391ns
BM_FullMatch/FOK_ExtraLiquidity/iterations:30/repeats:5/real_time_cv           0.16 %          7.21 %             5 items_per_second=0.16% orders_per_batch=0.00% time_per_order=0.16%
BM_NoLiquidity/IOC/repeats:5/real_time_mean                                   44171 ns        44114 ns            5 items_per_second=45.2857M/s orders_per_batch=2k time_per_order=22.0853ns
BM_NoLiquidity/IOC/repeats:5/real_time_median                                 44108 ns        43521 ns            5 items_per_second=45.3428M/s orders_per_batch=2k time_per_order=22.0542ns
BM_NoLiquidity/IOC/repeats:5/real_time_stddev                                   603 ns          885 ns            5 items_per_second=621.586k/s orders_per_batch=0 time_per_order=301.723ps
BM_NoLiquidity/IOC/repeats:5/real_time_cv                                      1.37 %          2.01 %             5 items_per_second=1.37% orders_per_batch=0.00% time_per_order=1.37%
BM_NoLiquidity/FOK/repeats:5/real_time_mean                                   85537 ns        85437 ns            5 items_per_second=23.382M/s orders_per_batch=2k time_per_order=42.7685ns
BM_NoLiquidity/FOK/repeats:5/real_time_median                                 85497 ns        84667 ns            5 items_per_second=23.3926M/s orders_per_batch=2k time_per_order=42.7486ns
BM_NoLiquidity/FOK/repeats:5/real_time_stddev                                   355 ns         1054 ns            5 items_per_second=96.9457k/s orders_per_batch=0 time_per_order=177.463ps
BM_NoLiquidity/FOK/repeats:5/real_time_cv                                      0.41 %          1.23 %             5 items_per_second=0.41% orders_per_batch=0.00% time_per_order=0.41%
BM_Cancel/iterations:30/repeats:5/real_time_mean                              80112 ns       104167 ns            5 items_per_second=24.9998M/s orders_per_batch=2k time_per_order=40.056ns
BM_Cancel/iterations:30/repeats:5/real_time_median                            79230 ns        0.000 ns            5 items_per_second=25.243M/s orders_per_batch=2k time_per_order=39.615ns
BM_Cancel/iterations:30/repeats:5/real_time_stddev                             3390 ns       232924 ns            5 items_per_second=1.02708M/s orders_per_batch=0 time_per_order=1.69478ns
BM_Cancel/iterations:30/repeats:5/real_time_cv                                 4.23 %        223.61 %             5 items_per_second=4.11% orders_per_batch=0.00% time_per_order=4.23%
```
虽然但是，竟然比第一版低！
我们还是先把这一个版本的git branch搞干净，之后再看看如何优化性能吧

## 正式推出version2

```powershell
├── .github
│   └── workflows
│       └── ci.yml
├── bench
│   ├── CMakeLists.txt
│   ├── bench_engine.cpp
│   ├── workloads.cpp
│   └── workloads.h
├── data
│   └── test.csv
├── docs
│   ├── cmake.md
│   ├── order-book-cancel-modify.md
│   ├── requirements.md
│   ├── todo.md
│   └── version1-learning-guide.md
├── include
│   ├── debug.h
│   ├── loader.h
│   ├── orderbook.h
│   └── struct.h
├── scripts
│   └── run_tests.ps1
├── src
│   ├── loader.cpp
│   └── orderbook.cpp
├── test
│   ├── e2e
│   │   ├── cases
│   │   └── test_engine.cpp
│   └── unit
│       ├── cases
│       ├── test_input.cpp
│       ├── test_orderbook_cancel.cpp
│       ├── test_orderbook_modify.cpp
│       └── test_orderbook_submit.cpp
├── .gitattributes
├── .gitignore
├── AGENT.md
├── CMakeLists.txt
├── README.md
└── main.cpp
```
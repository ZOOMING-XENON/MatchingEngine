# version2 基线
cmd:

```powershell
git rev-parse --short HEAD
cmake -S . -B build/v2-perf -G Ninja -DCMAKE_BUILD_TYPE=Release -DMATCHING_ENGINE_BUILD_BENCHMARKS=ON
cmake --build build/v2-perf --parallel
ctest --test-dir build/v2-perf --output-on-failure --no-tests=error
.\build\v2-perf\bench\bench_engine.exe --benchmark_dry_run=true
.\build\v2-perf\bench\bench_engine.exe --benchmark_out=build/v2-perf/before.json --benchmark_out_format=json

```



```powershell
(base) PS E:\MatchingEngine> .\build\v2-perf\bench\bench_engine.exe --benchmark_out=build/v2-perf/before.json --benchmark_out_format=json
2026-12-15T10:53:24+08:00
Running E:\MatchingEngine\build\v2-perf\bench\bench_engine.exe
Run on (24 X 3686 MHz CPU s)
CPU Caches:
  L1 Data 48 KiB (x24)
  L1 Instruction 64 KiB (x24)
  L2 Unified 3072 KiB (x24)
  L3 Unified 36864 KiB (x1)
-----------------------------------------------------------------------------------------------------------------------------------
Benchmark                                                                         Time             CPU   Iterations UserCounters...
-----------------------------------------------------------------------------------------------------------------------------------
BM_CrossMatchFromScratch/iterations:30/repeats:5/real_time                   284207 ns       520833 ns           30 items_per_second=14.0743M/s orders_per_batch=4k time_per_order=71.0517ns
BM_CrossMatchFromScratch/iterations:30/repeats:5/real_time                   271550 ns       520833 ns           30 items_per_second=14.7303M/s orders_per_batch=4k time_per_order=67.8875ns
BM_CrossMatchFromScratch/iterations:30/repeats:5/real_time                   279937 ns        0.000 ns           30 items_per_second=14.2889M/s orders_per_batch=4k time_per_order=69.9842ns
BM_CrossMatchFromScratch/iterations:30/repeats:5/real_time                   288653 ns        0.000 ns           30 items_per_second=13.8575M/s orders_per_batch=4k time_per_order=72.1633ns
BM_CrossMatchFromScratch/iterations:30/repeats:5/real_time                   278390 ns       520833 ns           30 items_per_second=14.3683M/s orders_per_batch=4k time_per_order=69.5975ns
BM_CrossMatchFromScratch/iterations:30/repeats:5/real_time_mean              280547 ns       312500 ns            5 items_per_second=14.2638M/s orders_per_batch=4k time_per_order=70.1368ns
BM_CrossMatchFromScratch/iterations:30/repeats:5/real_time_median            279937 ns       520833 ns            5 items_per_second=14.2889M/s orders_per_batch=4k time_per_order=69.9842ns
BM_CrossMatchFromScratch/iterations:30/repeats:5/real_time_stddev              6424 ns       285272 ns            5 items_per_second=327.94k/s orders_per_batch=0 time_per_order=1.60603ns
BM_CrossMatchFromScratch/iterations:30/repeats:5/real_time_cv                  2.29 %         91.29 %             5 items_per_second=2.30% orders_per_batch=0.00% time_per_order=2.29%
BM_PureSubmit/repeats:5/real_time                                            106722 ns       107775 ns         6524 items_per_second=18.7403M/s orders_per_batch=2k time_per_order=53.3609ns
BM_PureSubmit/repeats:5/real_time                                            105750 ns       117355 ns         6524 items_per_second=18.9125M/s orders_per_batch=2k time_per_order=52.875ns
BM_PureSubmit/repeats:5/real_time                                            106184 ns       112565 ns         6524 items_per_second=18.8352M/s orders_per_batch=2k time_per_order=53.0922ns
BM_PureSubmit/repeats:5/real_time                                            106974 ns       117355 ns         6524 items_per_second=18.6962M/s orders_per_batch=2k time_per_order=53.4868ns
BM_PureSubmit/repeats:5/real_time                                            106949 ns       107775 ns         6524 items_per_second=18.7006M/s orders_per_batch=2k time_per_order=53.4743ns
BM_PureSubmit/repeats:5/real_time_mean                                       106516 ns       112565 ns            5 items_per_second=18.777M/s orders_per_batch=2k time_per_order=53.2579ns
BM_PureSubmit/repeats:5/real_time_median                                     106722 ns       112565 ns            5 items_per_second=18.7403M/s orders_per_batch=2k time_per_order=53.3609ns
BM_PureSubmit/repeats:5/real_time_stddev                                        533 ns         4790 ns            5 items_per_second=94.1703k/s orders_per_batch=0 time_per_order=266.435ps
BM_PureSubmit/repeats:5/real_time_cv                                           0.50 %          4.26 %             5 items_per_second=0.50% orders_per_batch=0.00% time_per_order=0.50%
BM_FullMatch/GTC/iterations:30/repeats:5/real_time                            93930 ns        0.000 ns           30 items_per_second=21.2925M/s orders_per_batch=2k time_per_order=46.965ns
BM_FullMatch/GTC/iterations:30/repeats:5/real_time                            94243 ns        0.000 ns           30 items_per_second=21.2217M/s orders_per_batch=2k time_per_order=47.1217ns
BM_FullMatch/GTC/iterations:30/repeats:5/real_time                            91053 ns        0.000 ns           30 items_per_second=21.9651M/s orders_per_batch=2k time_per_order=45.5267ns
BM_FullMatch/GTC/iterations:30/repeats:5/real_time                            93950 ns        0.000 ns           30 items_per_second=21.2879M/s orders_per_batch=2k time_per_order=46.975ns
BM_FullMatch/GTC/iterations:30/repeats:5/real_time                            91597 ns        0.000 ns           30 items_per_second=21.8349M/s orders_per_batch=2k time_per_order=45.7983ns
BM_FullMatch/GTC/iterations:30/repeats:5/real_time_mean                       92955 ns        0.000 ns            5 items_per_second=21.5204M/s orders_per_batch=2k time_per_order=46.4773ns
BM_FullMatch/GTC/iterations:30/repeats:5/real_time_median                     93930 ns        0.000 ns            5 items_per_second=21.2925M/s orders_per_batch=2k time_per_order=46.965ns
BM_FullMatch/GTC/iterations:30/repeats:5/real_time_stddev                      1505 ns        0.000 ns            5 items_per_second=350.691k/s orders_per_batch=0 time_per_order=752.572ps
BM_FullMatch/GTC/iterations:30/repeats:5/real_time_cv                          1.62 %          0.00 %             5 items_per_second=1.63% orders_per_batch=0.00% time_per_order=1.62%
BM_FullMatch/IOC/iterations:30/repeats:5/real_time                            97387 ns        0.000 ns           30 items_per_second=20.5367M/s orders_per_batch=2k time_per_order=48.6933ns
BM_FullMatch/IOC/iterations:30/repeats:5/real_time                            94153 ns        0.000 ns           30 items_per_second=21.2419M/s orders_per_batch=2k time_per_order=47.0767ns
BM_FullMatch/IOC/iterations:30/repeats:5/real_time                            92927 ns        0.000 ns           30 items_per_second=21.5223M/s orders_per_batch=2k time_per_order=46.4633ns
BM_FullMatch/IOC/iterations:30/repeats:5/real_time                            92000 ns        0.000 ns           30 items_per_second=21.7391M/s orders_per_batch=2k time_per_order=46ns
BM_FullMatch/IOC/iterations:30/repeats:5/real_time                            92360 ns        0.000 ns           30 items_per_second=21.6544M/s orders_per_batch=2k time_per_order=46.18ns
BM_FullMatch/IOC/iterations:30/repeats:5/real_time_mean                       93765 ns        0.000 ns            5 items_per_second=21.3389M/s orders_per_batch=2k time_per_order=46.8827ns
BM_FullMatch/IOC/iterations:30/repeats:5/real_time_median                     92927 ns        0.000 ns            5 items_per_second=21.5223M/s orders_per_batch=2k time_per_order=46.4633ns
BM_FullMatch/IOC/iterations:30/repeats:5/real_time_stddev                      2183 ns        0.000 ns            5 items_per_second=486.393k/s orders_per_batch=0 time_per_order=1.09142ns
BM_FullMatch/IOC/iterations:30/repeats:5/real_time_cv                          2.33 %          0.00 %             5 items_per_second=2.28% orders_per_batch=0.00% time_per_order=2.33%
BM_FullMatch/FOK_ExactLiquidity/iterations:30/repeats:5/real_time           3219230 ns      3125000 ns           30 items_per_second=621.267k/s orders_per_batch=2k time_per_order=1.60962us
BM_FullMatch/FOK_ExactLiquidity/iterations:30/repeats:5/real_time           3204850 ns      3125000 ns           30 items_per_second=624.054k/s orders_per_batch=2k time_per_order=1.60243us
BM_FullMatch/FOK_ExactLiquidity/iterations:30/repeats:5/real_time           3243693 ns      3125000 ns           30 items_per_second=616.581k/s orders_per_batch=2k time_per_order=1.62185us
BM_FullMatch/FOK_ExactLiquidity/iterations:30/repeats:5/real_time           3201590 ns      3125000 ns           30 items_per_second=624.69k/s orders_per_batch=2k time_per_order=1.60079us
BM_FullMatch/FOK_ExactLiquidity/iterations:30/repeats:5/real_time           3191543 ns      3645833 ns           30 items_per_second=626.656k/s orders_per_batch=2k time_per_order=1.59577us
BM_FullMatch/FOK_ExactLiquidity/iterations:30/repeats:5/real_time_mean      3212181 ns      3229167 ns            5 items_per_second=622.65k/s orders_per_batch=2k time_per_order=1.60609us
BM_FullMatch/FOK_ExactLiquidity/iterations:30/repeats:5/real_time_median    3204850 ns      3125000 ns            5 items_per_second=624.054k/s orders_per_batch=2k time_per_order=1.60243us
BM_FullMatch/FOK_ExactLiquidity/iterations:30/repeats:5/real_time_stddev      20215 ns       232924 ns            5 items_per_second=3.90275k/s orders_per_batch=0 time_per_order=10.1074ns
BM_FullMatch/FOK_ExactLiquidity/iterations:30/repeats:5/real_time_cv           0.63 %          7.21 %             5 items_per_second=0.63% orders_per_batch=0.00% time_per_order=0.63%
BM_FullMatch/FOK_ExtraLiquidity/iterations:30/repeats:5/real_time           3251077 ns      3125000 ns           30 items_per_second=615.181k/s orders_per_batch=2k time_per_order=1.62554us
BM_FullMatch/FOK_ExtraLiquidity/iterations:30/repeats:5/real_time           3248023 ns      3125000 ns           30 items_per_second=615.759k/s orders_per_batch=2k time_per_order=1.62401us
BM_FullMatch/FOK_ExtraLiquidity/iterations:30/repeats:5/real_time           3300283 ns      3125000 ns           30 items_per_second=606.009k/s orders_per_batch=2k time_per_order=1.65014us
BM_FullMatch/FOK_ExtraLiquidity/iterations:30/repeats:5/real_time           3250063 ns      3645833 ns           30 items_per_second=615.373k/s orders_per_batch=2k time_per_order=1.62503us
BM_FullMatch/FOK_ExtraLiquidity/iterations:30/repeats:5/real_time           3308870 ns      3645833 ns           30 items_per_second=604.436k/s orders_per_batch=2k time_per_order=1.65444us
BM_FullMatch/FOK_ExtraLiquidity/iterations:30/repeats:5/real_time_mean      3271663 ns      3333333 ns            5 items_per_second=611.351k/s orders_per_batch=2k time_per_order=1.63583us
BM_FullMatch/FOK_ExtraLiquidity/iterations:30/repeats:5/real_time_median    3251077 ns      3125000 ns            5 items_per_second=615.181k/s orders_per_batch=2k time_per_order=1.62554us
BM_FullMatch/FOK_ExtraLiquidity/iterations:30/repeats:5/real_time_stddev      30219 ns       285272 ns            5 items_per_second=5.62654k/s orders_per_batch=0 time_per_order=15.1093ns
BM_FullMatch/FOK_ExtraLiquidity/iterations:30/repeats:5/real_time_cv           0.92 %          8.56 %             5 items_per_second=0.92% orders_per_batch=0.00% time_per_order=0.92%
BM_NoLiquidity/IOC/repeats:5/real_time                                        55486 ns        55843 ns        12591 items_per_second=36.0451M/s orders_per_batch=2k time_per_order=27.743ns
BM_NoLiquidity/IOC/repeats:5/real_time                                        55510 ns        54602 ns        12591 items_per_second=36.0295M/s orders_per_batch=2k time_per_order=27.755ns
BM_NoLiquidity/IOC/repeats:5/real_time                                        55469 ns        55843 ns        12591 items_per_second=36.0563M/s orders_per_batch=2k time_per_order=27.7344ns
BM_NoLiquidity/IOC/repeats:5/real_time                                        55544 ns        55843 ns        12591 items_per_second=36.0075M/s orders_per_batch=2k time_per_order=27.772ns
BM_NoLiquidity/IOC/repeats:5/real_time                                        55434 ns        54602 ns        12591 items_per_second=36.0791M/s orders_per_batch=2k time_per_order=27.7169ns
BM_NoLiquidity/IOC/repeats:5/real_time_mean                                   55489 ns        55347 ns            5 items_per_second=36.0435M/s orders_per_batch=2k time_per_order=27.7443ns
BM_NoLiquidity/IOC/repeats:5/real_time_median                                 55486 ns        55843 ns            5 items_per_second=36.0451M/s orders_per_batch=2k time_per_order=27.743ns
BM_NoLiquidity/IOC/repeats:5/real_time_stddev                                  41.6 ns          680 ns            5 items_per_second=27.0242k/s orders_per_batch=0 time_per_order=20.8021ps
BM_NoLiquidity/IOC/repeats:5/real_time_cv                                      0.07 %          1.23 %             5 items_per_second=0.07% orders_per_batch=0.00% time_per_order=0.07%
BM_NoLiquidity/FOK/repeats:5/real_time                                        97087 ns        98120 ns         7166 items_per_second=20.6M/s orders_per_batch=2k time_per_order=48.5437ns
BM_NoLiquidity/FOK/repeats:5/real_time                                        97088 ns        95939 ns         7166 items_per_second=20.5998M/s orders_per_batch=2k time_per_order=48.5441ns
BM_NoLiquidity/FOK/repeats:5/real_time                                        96756 ns        95939 ns         7166 items_per_second=20.6705M/s orders_per_batch=2k time_per_order=48.3782ns
BM_NoLiquidity/FOK/repeats:5/real_time                                        97047 ns        95939 ns         7166 items_per_second=20.6086M/s orders_per_batch=2k time_per_order=48.5234ns
BM_NoLiquidity/FOK/repeats:5/real_time                                        97056 ns        98120 ns         7166 items_per_second=20.6068M/s orders_per_batch=2k time_per_order=48.5278ns
BM_NoLiquidity/FOK/repeats:5/real_time_mean                                   97007 ns        96811 ns            5 items_per_second=20.6171M/s orders_per_batch=2k time_per_order=48.5034ns
BM_NoLiquidity/FOK/repeats:5/real_time_median                                 97056 ns        95939 ns            5 items_per_second=20.6068M/s orders_per_batch=2k time_per_order=48.5278ns
BM_NoLiquidity/FOK/repeats:5/real_time_stddev                                   141 ns         1194 ns            5 items_per_second=30.0755k/s orders_per_batch=0 time_per_order=70.6226ps
BM_NoLiquidity/FOK/repeats:5/real_time_cv                                      0.15 %          1.23 %             5 items_per_second=0.15% orders_per_batch=0.00% time_per_order=0.15%
BM_Cancel/iterations:30/repeats:5/real_time                                   78863 ns        0.000 ns           30 items_per_second=25.3603M/s orders_per_batch=2k time_per_order=39.4317ns
BM_Cancel/iterations:30/repeats:5/real_time                                   77700 ns        0.000 ns           30 items_per_second=25.74M/s orders_per_batch=2k time_per_order=38.85ns
BM_Cancel/iterations:30/repeats:5/real_time                                   78340 ns        0.000 ns           30 items_per_second=25.5297M/s orders_per_batch=2k time_per_order=39.17ns
BM_Cancel/iterations:30/repeats:5/real_time                                   83723 ns        0.000 ns           30 items_per_second=23.8882M/s orders_per_batch=2k time_per_order=41.8617ns
BM_Cancel/iterations:30/repeats:5/real_time                                   76857 ns        0.000 ns           30 items_per_second=26.0225M/s orders_per_batch=2k time_per_order=38.4283ns
BM_Cancel/iterations:30/repeats:5/real_time_mean                              79097 ns        0.000 ns            5 items_per_second=25.3082M/s orders_per_batch=2k time_per_order=39.5483ns
BM_Cancel/iterations:30/repeats:5/real_time_median                            78340 ns        0.000 ns            5 items_per_second=25.5297M/s orders_per_batch=2k time_per_order=39.17ns
BM_Cancel/iterations:30/repeats:5/real_time_stddev                             2693 ns        0.000 ns            5 items_per_second=831.39k/s orders_per_batch=0 time_per_order=1.34632ns
BM_Cancel/iterations:30/repeats:5/real_time_cv                                 3.40 %          0.00 %             5 items_per_second=3.29% orders_per_batch=0.00% time_per_order=3.40%
```
## 结果梗概
每个测试用例的time_per_order的_median
1. BM_CrossMatchFromScratch:time_per_order=69.9842ns
2. BM_PureSubmit：time_per_order=53.3609ns
3. BM_FullMatch/GTC：time_per_order=46.965ns
4. BM_FullMatch/IOC：time_per_order=46.4633ns
5. BM_FullMatch/FOK_ExactLiquidity：time_per_order=1.60243us
6. BM_FullMatch/FOK_ExtraLiquidity：time_per_order=1.62554us
7. BM_NoLiquidity/IOC：time_per_order=27.743ns
8. BM_NoLiquidity/FOK：time_per_order=48.5278ns
9. BM_Cancel：time_per_order=39.17ns

## 从用例定位到调用栈

上面的 Windows 基线里，`BM_FullMatch/FOK_ExactLiquidity` 按整批耗时除以订单数来算，每单耗时的中位数是 `1.60243 µs`，换成纳秒约是 `1,602 ns`。同为全部成交场景，`BM_FullMatch/GTC` 约是 `47 ns`。FOK 的这个数字约是 GTC 的 34 倍，所以先追查这个用例。

FOK 是 Fill or Kill，意思是这笔订单要么立刻全部成交，要么整笔不成交。这个用例先准备卖单，再提交一批刚好能用完这些卖单的 FOK 买单。我们在 WSL 里单独运行它，想知道 CPU 的时间主要花在哪些函数上。**调用栈**就是一串「谁调用了谁」的记录。例如，基准用例调用 `OrderBook::submit`，它又调用 `precheck_FOK` 检查可成交数量是否足够。沿着这串记录往下看，就能把耗时追到下单函数内部。 [用例实现](bench/bench_engine.cpp#L107)

### 在 WSL 的 Bash 里执行

```bash
cmake -S . -B build/v2-profile -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DMATCHING_ENGINE_BUILD_BENCHMARKS=ON
cmake --build build/v2-profile --target bench_engine


perf stat -e task-clock,context-switches,page-faults -- \
  ./build/v2-profile/bench/bench_engine --benchmark_filter=BM_FullMatch/FOK_ExactLiquidity

profile_dir=$(mktemp -d /tmp/matchingengine-fok.XXXXXX) &&
perf record --user-callchains -e cpu-clock:u --call-graph dwarf -o "$profile_dir/fok.perf.data" -- \
  ./build/v2-profile/bench/bench_engine --benchmark_filter=BM_FullMatch/FOK_ExactLiquidity &&
DEBUGINFOD_URLS= perf report --stdio -i "$profile_dir/fok.perf.data" > build/v2-profile/fok.perf.txt &&
cp "$profile_dir/fok.perf.data" build/v2-profile/fok.perf.data

```

### 每一行命令在做什么

| 命令行 | 意思 |
| --- | --- |
| `cmake -S . -B build/v2-profile -G Ninja ...` | **CMake** 从 `-S .` 指定的当前目录读取项目配置，把生成的构建文件放在 `-B` 指定的目录。`-G Ninja` 让 CMake 生成 Ninja 能读的构建规则。两个 `-D` 设置构建选项。`CMAKE_BUILD_TYPE=RelWithDebInfo` 打开优化并保留调试信息，方便把采样地址对应到函数名。`MATCHING_ENGINE_BUILD_BENCHMARKS=ON` 把性能测试程序加进构建。 |
| `cmake --build build/v2-profile --target bench_engine` | 让 CMake 调用 **Ninja**，只构建 `bench_engine` 及其依赖。Ninja 根据构建规则调用 C++ 编译器和链接器，生成可运行的程序。看到 `ninja: no work to do` 说明已有产物是最新的，可以直接运行。 |
| `perf stat -e task-clock,context-switches,page-faults -- \` | **perf** 是 Linux 的性能分析工具。`stat` 在程序运行期间累计事件，`-e` 选定 CPU 运行时间、上下文切换和缺页这三项软件事件。这台 WSL 的默认硬件事件报错，所以这里明确指定了软件事件。`--` 后面是要运行的程序及其参数，行尾的反斜杠让 Bash 把下一行接到这条命令上。 |
| `./build/v2-profile/bench/bench_engine --benchmark_filter=BM_FullMatch/FOK_ExactLiquidity` | 运行项目的性能测试程序。`./` 表示从当前目录找这个路径。程序用 **Google Benchmark** 重复运行用例、计时并输出统计。`--benchmark_filter` 只选这次要查的 FOK 用例。这行在 `stat` 和 `record` 各出现一次，因此用例会分别运行两次。 |
| `profile_dir=$(mktemp -d /tmp/matchingengine-fok.XXXXXX) &&` | **mktemp** 用 `-d` 创建一个临时目录，把 `XXXXXX` 换成随机字符。`$(...)` 取回目录路径，存进变量 `profile_dir`。先写 WSL 自己的 `/tmp`，因为直接录到 Windows 挂载盘 `/mnt/e` 曾报 `Bad address`。`&&` 让后面的命令在这一步成功时才执行。 |
| `perf record --user-callchains -e cpu-clock:u --call-graph dwarf -o ... -- \` | `record` 用软件 CPU 时钟定期采样，每次记下程序执行到哪里以及谁调用了它。`cpu-clock:u` 限定在用户态，也就是这次要看的应用程序一侧。`--user-callchains` 只收用户态调用链，`--call-graph dwarf` 让 perf 根据保存的栈数据和程序里的调试信息还原调用链。DWARF 是这类信息所用的一种格式。`-o` 指定原始数据文件。双引号让变量展开后的路径作为一个完整参数传进去。 |
| `DEBUGINFOD_URLS= perf report --stdio -i ... > build/v2-profile/fok.perf.txt &&` | `report` 读取采样并按函数整理。`-i` 指定输入文件，`--stdio` 输出纯文本，`>` 把文本写入报告文件。`DEBUGINFOD_URLS=` 只给这次命令清空调试信息服务器列表，让报告用本地可用的符号。 |
| `cp "$profile_dir/fok.perf.data" build/v2-profile/fok.perf.data` | **cp** 把原始采样文件从临时目录复制回项目。有了它，以后可以再次用 `perf report` 查看同一份采样。 |

### 执行结果

```text
 Performance counter stats for './build/v2-profile/bench/bench_engine --benchmark_filter=BM_FullMatch/FOK_ExactLiquidity':

            354.48 msec task-clock:u                                                          
                 0      context-switches:u                                                    
               622      page-faults:u                                                         

       0.360200989 seconds time elapsed

       0.351698000 seconds user
       0.003941000 seconds sys
```

`perf stat` 这次看到程序一共经过约 **360 毫秒**。`task-clock` 记录到约 **354 毫秒**的 CPU 运行时间。`user` 和 `sys` 分别是程序在用户态和内核态用掉的 CPU 时间。`context-switches` 数的是操作系统切换正在运行的任务的次数，这次带 `:u` 的计数是 0。`page-faults:u` 是 622，表示程序访问的内存页需要系统处理映射等操作。程序第一次使用某些内存时也会产生缺页。这些数字描述了整次运行，其中还包括用例的准备和收尾。要定位到函数，需要继续看采样报告。

### 调用栈反映了什么问题

报告build\v2-profile\fok.perf.txt中 `Total Lost Samples` 为 0，事件是 `cpu-clock:u`。下面保留了与这次排查有关的调用链。每往下一层，就进入上层函数所调用的代码。

```text
BM_FullMatch
└─ OrderBook::submit                       93.28%
   └─ precheck_FOK                         84.55%
      └─ PRICE_LEVEL 的拷贝构造            47.40%
         └─ std::list<ORDER> 拷贝
            └─ operator new（分配内存）   33.40%
```

首先submit所占的时间是大头可以理解，但是84.55%--precheck_FOK(ORDER, ORDER_BOOK&)显然有点不正确。进一步发现 --37.01%--PRICE_LEVEL::~PRICE_LEVEL() (inlined) 即precheck_FOK函数中的对于PRICE_LEVEL的析构竟然花了37%的时间，说明问题可能出现在我们对于只需读取的数据采用了copy拷贝副本。同时，调用栈里还显示precheck_FOK里面还有--47.40%--PRICE_LEVEL::PRICE_LEVEL(PRICE_LEVEL const&) (inlined)


这些百分比是累计采样占比。perf 用 cpu-clock:u 定期查看程序正在执行哪里，所以这组占比可以近似看成用户态 CPU 时间占比。一个函数即使只调用一次，只要跑得够久，也可能被采到很多次。要知道实际调用了多少次，需要单独计数。

以这份报告为例，precheck_FOK 的 84.55% 表示，约 85% 的采样落在它自己或它调用的函数里。按报告估算的 360.75 ms CPU 时间换算，这部分约是 305 ms。

这些是累计样本占比，对应报告里的 `Children`。比如 `precheck_FOK` 的 **84.55%** 表示大约 85% 的样本调用链经过它，连同它下游做的工作一起算。`Self` 则是采样时直接落在该函数本身的占比。父函数的数字已经包括子函数，同一条链上的百分比应沿缩进往下读。perf 也会看到 Google Benchmark 用 `PauseTiming()` 暂停计时的准备和清理代码，因此这些占比描述的是整个采样进程。 [完整文本报告](build/v2-profile/fok.perf.txt)

顺着调用栈回到代码，可以在 `precheck_FOK` 的买卖两条循环里看到 `PRICE_LEVEL level = it->second;`。每次执行这行都会复制整个价格档。价格档里有一条 `std::list<ORDER>` 订单链表，C++ 会为它的副本逐个分配节点。这就解释了为什么调用栈里会从 `PRICE_LEVEL` 拷贝走到 `operator new`。预检查只读每档的价格和总数量，这份订单链表副本用完就会销毁。 [预检查代码](src/orderbook.cpp#L7) · [价格档定义](include/struct.h#L38)

第 1.3 节要验证的改动就是把这两处读取改为 `const PRICE_LEVEL& level = it->second;`，直接读取已有档位。报告指出了拷贝开销所在。实际能快多少，要用同一环境、同一用例和同一 Release 配置，比较改动前后的 `time_per_order` 中位数。 [第 1.3 节](docs/version2-learning-guide.md#13-第一项实验只改-fok-的档位读取)



# version2.1
优化点src\orderbook.cpp 的precheck函数里两处
```c++
PRICE_LEVEL level = it->second;
//优化为
PRICE_LEVEL& level = it->second;
```
再次测试：

```powershell
(base) PS E:\MatchingEngine> .\build\v2-perf\bench\bench_engine.exe --benchmark_out=build/v2-perf/upgrade_fok.json --benchmark_out_format=json '--benchmark_filter=BM_FullMatch/FOK_ExactLiquidity|BM_FullMatch/FOK_ExtraLiquidity'
2026-12-15T15:55:15+08:00
Running E:\MatchingEngine\build\v2-perf\bench\bench_engine.exe
Run on (24 X 3686 MHz CPU s)
CPU Caches:
  L1 Data 48 KiB (x24)
  L1 Instruction 64 KiB (x24)
  L2 Unified 3072 KiB (x24)
  L3 Unified 36864 KiB (x1)
-----------------------------------------------------------------------------------------------------------------------------------
Benchmark                                                                         Time             CPU   Iterations UserCounters...
-----------------------------------------------------------------------------------------------------------------------------------
BM_FullMatch/FOK_ExactLiquidity/iterations:30/repeats:5/real_time            126957 ns        0.000 ns           30 items_per_second=15.7534M/s orders_per_batch=2k time_per_order=63.4783ns
BM_FullMatch/FOK_ExactLiquidity/iterations:30/repeats:5/real_time            122590 ns        0.000 ns           30 items_per_second=16.3145M/s orders_per_batch=2k time_per_order=61.295ns
BM_FullMatch/FOK_ExactLiquidity/iterations:30/repeats:5/real_time            123603 ns        0.000 ns           30 items_per_second=16.1808M/s orders_per_batch=2k time_per_order=61.8017ns
BM_FullMatch/FOK_ExactLiquidity/iterations:30/repeats:5/real_time            122557 ns        0.000 ns           30 items_per_second=16.319M/s orders_per_batch=2k time_per_order=61.2783ns
BM_FullMatch/FOK_ExactLiquidity/iterations:30/repeats:5/real_time            123870 ns        0.000 ns           30 items_per_second=16.146M/s orders_per_batch=2k time_per_order=61.935ns
BM_FullMatch/FOK_ExactLiquidity/iterations:30/repeats:5/real_time_mean       123915 ns        0.000 ns            5 items_per_second=16.1427M/s orders_per_batch=2k time_per_order=61.9577ns
BM_FullMatch/FOK_ExactLiquidity/iterations:30/repeats:5/real_time_median     123603 ns        0.000 ns            5 items_per_second=16.1808M/s orders_per_batch=2k time_per_order=61.8017ns
BM_FullMatch/FOK_ExactLiquidity/iterations:30/repeats:5/real_time_stddev       1799 ns        0.000 ns            5 items_per_second=231.094k/s orders_per_batch=0 time_per_order=899.708ps
BM_FullMatch/FOK_ExactLiquidity/iterations:30/repeats:5/real_time_cv           1.45 %          0.00 %             5 items_per_second=1.43% orders_per_batch=0.00% time_per_order=1.45%
BM_FullMatch/FOK_ExtraLiquidity/iterations:30/repeats:5/real_time            121077 ns        0.000 ns           30 items_per_second=16.5185M/s orders_per_batch=2k time_per_order=60.5383ns
BM_FullMatch/FOK_ExtraLiquidity/iterations:30/repeats:5/real_time            122890 ns        0.000 ns           30 items_per_second=16.2747M/s orders_per_batch=2k time_per_order=61.445ns
BM_FullMatch/FOK_ExtraLiquidity/iterations:30/repeats:5/real_time            124527 ns        0.000 ns           30 items_per_second=16.0608M/s orders_per_batch=2k time_per_order=62.2633ns
BM_FullMatch/FOK_ExtraLiquidity/iterations:30/repeats:5/real_time            117397 ns       520833 ns           30 items_per_second=17.0363M/s orders_per_batch=2k time_per_order=58.6983ns
BM_FullMatch/FOK_ExtraLiquidity/iterations:30/repeats:5/real_time            117243 ns        0.000 ns           30 items_per_second=17.0585M/s orders_per_batch=2k time_per_order=58.6217ns
BM_FullMatch/FOK_ExtraLiquidity/iterations:30/repeats:5/real_time_mean       120627 ns       104167 ns            5 items_per_second=16.5898M/s orders_per_batch=2k time_per_order=60.3133ns
BM_FullMatch/FOK_ExtraLiquidity/iterations:30/repeats:5/real_time_median     121077 ns        0.000 ns            5 items_per_second=16.5185M/s orders_per_batch=2k time_per_order=60.5383ns
BM_FullMatch/FOK_ExtraLiquidity/iterations:30/repeats:5/real_time_stddev       3256 ns       232924 ns            5 items_per_second=448.116k/s orders_per_batch=0 time_per_order=1.62817ns
BM_FullMatch/FOK_ExtraLiquidity/iterations:30/repeats:5/real_time_cv           2.70 %        223.61 %             5 items_per_second=2.70% orders_per_batch=0.00% time_per_order=2.70%
```

优化后：
1. BM_FullMatch/FOK_ExactLiquidity：time_per_order=61.8017ns
2. BM_FullMatch/FOK_ExtraLiquidity：time_per_order=60.5383ns
极大增速
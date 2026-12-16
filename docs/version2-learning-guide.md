# MatchingEngine v2 后续开发指南

从 [v1 实作指南](version1-learning-guide.md) 的练习方式继续。每次用一个小改动验证一个假设，把复跑命令和结果放进对应的提交说明或 PR。本文的起点是 `version2` 上的单品种 C++17 撮合器。下单、撤单、改单和 CSV 回放已经走同一个 `OrderBook`，根 CMake 注册了 5 个 CTest，`bench/` 有 9 个性能用例。

建议依次完成四个里程碑。先取得可复现的单线程基线，再实现可回放的并发入口，接着发布可运行的 C++ CLI，最后让 Python 和浏览器调用同一份撮合内核。[当前订单簿接口](../include/orderbook.h) · [构建与测试目标](../CMakeLists.txt)

## 1. 找出性能瓶颈

### 1.1 先保存同一版本的基线

在仓库根目录用 PowerShell 执行。把报告放在 `build/` 里，并记录提交 SHA、CPU、操作系统、编译器、构建类型、Google Benchmark 版本、seed 和每批订单数。补丁前后在同一台机器用同一构建配置、输入和计时范围跑。已有本地 `benchmark/` 源码时可以直接配置，新克隆按第 3 节初始化依赖。

```powershell
git rev-parse --short HEAD
cmake -S . -B build/v2-perf -G Ninja -DCMAKE_BUILD_TYPE=Release -DMATCHING_ENGINE_BUILD_BENCHMARKS=ON
cmake --build build/v2-perf --parallel
ctest --test-dir build/v2-perf --output-on-failure --no-tests=error
.\build\v2-perf\bench\bench_engine.exe --benchmark_dry_run=true
.\build\v2-perf\bench\bench_engine.exe --benchmark_out=build/v2-perf/before.json --benchmark_out_format=json
```

当前用例已配置重复 5 次。先核对输出中每个用例都没有 `ERROR OCCURRED`，再比较 `_median` 行的 `time_per_order`。例如 `BM_CrossMatchFromScratch` 每批 4,000 笔，批次墙钟时间除以 4,000 得到每单成本。分开记录变异系数 CV 和多次独立运行的波动。这个指标是批次成本摊到每笔订单后的结果。以后测逐单 p95 或 p99 时，要单独采集每笔请求的延迟。[现有计时与计数逻辑](../bench/bench_engine.cpp) · [Google Benchmark 用法](https://google.github.io/benchmark/user_guide.html)

| 想定位的路径 | 先看哪个用例 |
| --- | --- |
| 空簿开始的真实混合路径 | `BM_CrossMatchFromScratch` |
| 分配、插入价格档和维护订单 ID 索引 | `BM_PureSubmit` |
| 读取 maker、更新余量、删除已成交订单 | `BM_FullMatch/GTC`、`BM_FullMatch/IOC` |
| FOK 预检查和撮合 | `BM_FullMatch/FOK_ExactLiquidity`、`BM_FullMatch/FOK_ExtraLiquidity` |
| 空簿快速返回和撤单索引 | `BM_NoLiquidity`、`BM_Cancel` |

### 1.2 从用例定位到调用栈

在 Linux 或支持 `perf` 的 WSL 里编译带符号版本。Windows 和 Linux 分别保存自己的 baseline。先用 `perf stat` 看整段执行的计数，再用调用栈把热点归到撮合、分配、索引或 benchmark 清场。`perf` 会采样整个进程，`PauseTiming()` 区间也可能出现在报告里。

先在仓库根目录构建 benchmark。Ubuntu 26.04 的 WSL 缺少工具时，可以用 `sudo apt install build-essential cmake ninja-build linux-perf` 安装。

```bash
cmake -S . -B build/v2-profile -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DMATCHING_ENGINE_BUILD_BENCHMARKS=ON
cmake --build build/v2-profile --target bench_engine
```

WSL 可用软件事件完成这次热点定位。若默认事件报 `cpu_atom` 或 `cpu/cycles` 错误，显式选择计数事件，并用 `cpu-clock:u` 采集用户态调用栈。仓库位于 `/mnt/e` 等 Windows 挂载盘时，先把采样文件写入 WSL 的 `/tmp`，再复制回构建目录。

```bash
perf stat -e task-clock,context-switches,page-faults -- \
  ./build/v2-profile/bench/bench_engine --benchmark_filter=BM_FullMatch/FOK_ExactLiquidity

profile_dir=$(mktemp -d /tmp/matchingengine-fok.XXXXXX) &&
perf record --user-callchains -e cpu-clock:u --call-graph dwarf -o "$profile_dir/fok.perf.data" -- \
  ./build/v2-profile/bench/bench_engine --benchmark_filter=BM_FullMatch/FOK_ExactLiquidity &&
DEBUGINFOD_URLS= perf report --stdio -i "$profile_dir/fok.perf.data" > build/v2-profile/fok.perf.txt &&
cp "$profile_dir/fok.perf.data" build/v2-profile/fok.perf.data
```

打开 `build/v2-profile/fok.perf.txt`，沿 `OrderBook::submit` 到 `precheck_FOK` 查看调用栈。`Children` 是包含下游调用的样本占比，`Self` 是直接落在函数自身的样本占比。需要统计 CPU 周期等硬件事件时，在支持所需事件的 Linux 环境中采集。

如果采样太少，可以在专用 profiling 构建里临时增大固定迭代数。当前几个撮合用例显式设置了 `Iterations(30)`，对这些用例增大 `--benchmark_min_time` 也会沿用固定迭代配置。正式 A/B 用原来的 Release 配置重新测。[perf record 手册](https://man7.org/linux/man-pages/man1/perf-record.1.html) · [Google Benchmark 迭代设置](https://google.github.io/benchmark/user_guide.html#result-comparison)

### 1.3 第一项实验只改 FOK 的档位读取

1. 在 `precheck_FOK()` 的买卖两条循环中找到 `PRICE_LEVEL level = it->second`。按值读档位会复制其中的 `std::list<ORDER>`，而这段预检查只读取价格与档位总量。试着改成 `const PRICE_LEVEL&`。
2. 先跑 CTest 的 FOK 不足场景，再用 FOK 恰好够量、有额外流动性两个 benchmark 验证成功路径。把 `BM_FullMatch/GTC` 放在同一张对比表里，观察只改 FOK 是否影响对照组。
3. 用上面的 Release 命令重建，第二份报告命名为 `after.json`。记下前后中位数、CV、每批订单数和一个主要调用栈变化。配套逻辑只有一处性能假设，便于把测得的收益归到具体改动。
4. 再挑第二个热点。若分配或订单 ID 查找确实占主要时间，先测每档订单数增加时的耗时，再决定改索引还是容器。替换容器前，列出撤单索引依赖的迭代器有效期。

**验收** 有两份可复跑的 JSON，能说明哪个 workload 变快、快多少和哪段调用栈与之对应。全量 CTest 通过，价格优先、FIFO 和订单索引行为保持一致。[FOK 预检查](../src/orderbook.cpp#L7) · [档位和队列](../include/struct.h#L38)

## 2. 做可测试的并发

### 2.1 一个订单簿先由一个线程写

`OrderBook` 的活动订单索引保存着档位链表的迭代器。一次下单、改价或撤单可能更新订单队列、档位总量和索引。先留住现有单线程撮合路径，在外层加一条有界命令队列，让多个生产者并发提交，让一个工作线程按队列顺序执行。命令用值对象表达，包含下单、撤单、改单和读取快照。快照携带已处理序号，并按值拷贝必要盘口字段。[OrderBook 的索引和读接口](../include/orderbook.h)

1. **先写队列测试。** 用 `std::mutex` 保护队列、关闭状态和下一个序号。入队时在同一把锁内分配序号。消费者用 `std::condition_variable::wait` 的谓词等待「有任务或已关闭」。起步时选一种背压策略，例如队满立即返回 `Full`，让调用者知道这笔命令尚未入队。
2. **再接撮合工作线程。** 工作线程取命令后释放队列锁，再执行 `submit`、`cancel` 或 `modify`。用 `std::promise`/`std::future` 传回结果或异常。关闭时拒绝新命令、唤醒等待者、处理完已入队任务并 `join()`。约定重试必须经过命令接收结果，避免重复执行已接收的订单。
3. **把查询也放进同一个边界。** 先把快照查询当作队列命令，让唯一写线程读取一致状态。返回包含价格 tick、总量和订单数的值类型。`levels()` 返回的容器引用和订单迭代器留在拥有订单簿的线程里。
4. **对照单线程回放。** 记录实际入队后的序号。多生产者测试结束后，按该序号用单线程重放一遍，比较命令结果和最终盘口。另测队满、空队列关闭、还有任务时关闭和关闭后提交。给并发测试配置 CTest 超时。

在支持 ThreadSanitizer 的 Linux 环境，用独立构建目录检查数据竞争。下面示例使用 Clang，等并发 CTest 注册后执行。[ThreadSanitizer 文档](https://clang.llvm.org/docs/ThreadSanitizer.html) · [v1 并发练习](version1-learning-guide.md#42-并发练习)

```bash
cmake -S . -B build/v2-tsan -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS="-fsanitize=thread -g -O1" \
  -DCMAKE_EXE_LINKER_FLAGS=-fsanitize=thread -DMATCHING_ENGINE_BUILD_BENCHMARKS=OFF
cmake --build build/v2-tsan --parallel
ctest --test-dir build/v2-tsan --output-on-failure --no-tests=error
```

### 2.2 再测扩展性

先比较直接调用与「入队到完成」的吞吐和延迟。分开记录排队时间、撮合时间和请求总延迟，注明队列容量、生产者数和订单分布。想练习多个工作线程时，用独立回放场景或多个品种并行，每个品种稳定路由到一个写线程。同一品种的优先顺序仍由它自己的命令序列决定。

**验收** 单品种并发输入可以根据记录下来的序号重放，且结果与单线程一致。关闭后每个已接收的请求都拿到结果，TSan 运行也通过。给出 1 个和多个生产者的吞吐与排队延迟，解释增加线程后时间花到了哪里。

## 3. 发布一个别人能运行的版本

### 3.1 从 CLI 安装包开始

现在的 CLI 在 `main.cpp` 里写死了相对路径 `data/test.csv`。先让它接收一个 CSV 路径，提供 `--help`，并给错误输入返回非零退出码。安装时把样例 CSV 随程序分发，这样可以从任意目录传入样例路径。第一版发布以 CLI 和样例为验收对象，Python 包等第 4 节的 import 和 API 测试完成后再加入。[当前 CLI](../main.cpp) · [CMake 安装规则](https://cmake.org/cmake/help/latest/command/install.html)

在根 CMake 加入安装规则后，用独立 Release 构建验证安装。

```cmake
install(TARGETS matching_engine RUNTIME DESTINATION bin)
install(FILES data/test.csv DESTINATION share/MatchingEngine/examples)
install(FILES README.md DESTINATION share/MatchingEngine)
```

```bash
cmake -S . -B build/v2-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DMATCHING_ENGINE_BUILD_BENCHMARKS=OFF
cmake --build build/v2-release --parallel
ctest --test-dir build/v2-release --output-on-failure --no-tests=error
cmake --install build/v2-release --prefix build/v2-stage
./build/v2-stage/bin/matching_engine ./build/v2-stage/share/MatchingEngine/examples/test.csv
tar -czf build/matching-engine-linux-x86_64.tar.gz -C build/v2-stage .
```

上面的包名假定目标是 Linux x86-64。Windows 用预定工具链和单独的 `build/v2-release-win` 重复配置、构建和 CTest，安装到 `build/v2-stage-win` 后用 PowerShell 验证和打包。分别把包解压到新目录，在目标平台、干净环境中跑样例，检查所需运行库和支持的系统版本。

```powershell
cmake --install build/v2-release-win --prefix build/v2-stage-win
.\build\v2-stage-win\bin\matching_engine.exe .\build\v2-stage-win\share\MatchingEngine\examples\test.csv
Compress-Archive -Path build/v2-stage-win/* -DestinationPath build/matching-engine-windows-x64.zip
```

### 3.2 从已校验提交创建 GitHub Release

1. **先保证新克隆能构建。** 当前 `benchmark/` 在 Git 中是一个子模块提交指针，仓库还缺 `.gitmodules`。开启 benchmark 作为发布能力前，先补齐 `benchmark` 的 path 和 Google Benchmark 的 URL，再在新克隆运行 `git submodule update --init -- benchmark`，之后用 `MATCHING_ENGINE_BUILD_BENCHMARKS=ON` 验证 9 个用例。[Git 子模块初始化](https://git-scm.com/docs/git-submodule)
2. **让候选提交跑 CI。** 现在的 workflow 只监听 `main` 的 push 和以 `main` 为目标的 PR。发布分支保留在 `version2` 时，可以把它加入 push 或 PR 过滤条件，或者为发布单独加 `v*` tag 的构建任务。CI 至少保留一次全量 CTest。[当前 CI](../.github/workflows/ci.yml) · [GitHub Actions 触发条件](https://docs.github.com/en/actions/reference/workflows-and-actions/events-that-trigger-workflows#push)
3. **确认提交再打 tag。** 以未使用的 `v2.0.0` 为例，在通过 CI 和安装包验证的提交上执行 `git tag -a v2.0.0 -m "MatchingEngine 2.0.0"`，再用 `git push origin v2.0.0` 推送 tag。到 GitHub Releases 选这个 tag，上传对应平台的安装包。发布说明写支持的平台、示例命令、测试结果、改变的行为和已知限制。[GitHub Release 文档](https://docs.github.com/en/repositories/releasing-projects-on-github/managing-releases-in-a-repository)

**验收** 别人能用 tag 拉源码、构建并通过 CTest，也能解压对应平台的包直接回放样例。发布包里包含可执行程序、样例和使用说明。

## 4. 桥接 Python 和一个简单前端

### 4.1 先做可导入的 Python 模块

在 `bindings/module.cpp` 中使用 pybind11，先露出一个很小的接口。Python 能创建一个订单簿，调用 `submit`、`cancel`、`modify`，再取盘口快照。输入使用字符串 ID 和整数 tick，状态按枚举或稳定字符串返回。绑定层把快照转成 Python 自己持有的对象。初版保留 pybind11 默认的 GIL 行为，共享订单簿仍通过第 2 节的串行边界访问。[pybind11 构建方式](https://pybind11.readthedocs.io/en/stable/compiling.html) · [GIL 说明](https://pybind11.readthedocs.io/en/stable/advanced/misc.html#global-interpreter-lock-gil)

在根 CMake 的 `engine` 定义后加入一个默认关闭的绑定选项。

```cmake
option(MATCHING_ENGINE_BUILD_PYTHON "Build Python bindings" OFF)
if(MATCHING_ENGINE_BUILD_PYTHON)
    find_package(Python COMPONENTS Interpreter Development.Module REQUIRED)
    find_package(pybind11 CONFIG REQUIRED)
    set_target_properties(engine PROPERTIES POSITION_INDEPENDENT_CODE ON)
    pybind11_add_module(_matching_engine bindings/module.cpp)
    target_link_libraries(_matching_engine PRIVATE engine)
endif()
```

写好模块后，先用 WSL 同一个 Linux 环境里的 Python 和编译器验证 `import`。在仓库根目录运行，示例用 Bash。选定的 Python 需有可用于编译扩展的开发头文件。

```bash
python3 -m venv build/v2-venv
source build/v2-venv/bin/activate
python -m pip install pybind11
cmake -S . -B build/v2-python -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DMATCHING_ENGINE_BUILD_PYTHON=ON \
  -DPython_EXECUTABLE="$(command -v python)" \
  -Dpybind11_DIR="$(python -m pybind11 --cmakedir)"
cmake --build build/v2-python --target _matching_engine
PYTHONPATH="$PWD/build/v2-python" python -c "import _matching_engine; print(_matching_engine.__file__)"
```

写一个 Python smoke test 重用 C++ 的小 fixture。例如两笔同价卖单依次入簿，买单先吃完第一笔，再吃第二笔的一部分，最后核对订单顺序、剩余数量和撤单结果。需要向其他人分发 Python 包时，再用 `pyproject.toml` 和 scikit-build-core 构建 wheel，并在干净虚拟环境安装验证。[pybind11 的 wheel 构建示例](https://pybind11.readthedocs.io/en/stable/compiling.html#build-requirements)

### 4.2 用 FastAPI 和静态页面做最小演示

在 `server/app.py` 中持有一个订单簿实例，让 FastAPI 提供 JSON 接口并从同一服务提供 HTML、CSS 和 JavaScript。服务层把所有读写交给第 2 节的串行入口。并发层尚未完成时，可以先用一把锁保护下单、撤单、改单和生成快照。演示用单个服务进程，因为各 worker 进程会拥有自己的内存订单簿。[FastAPI 静态文件](https://fastapi.tiangolo.com/tutorial/static-files/) · [FastAPI 多进程内存模型](https://fastapi.tiangolo.com/deployment/concepts/#memory-per-process)

| 最小接口 | 请求和结果 |
| --- | --- |
| `POST /orders` | 接收 `order_id`、`side`、`type`、`price_ticks` 和 `quantity`，返回撮合状态。 |
| `PATCH /orders/{id}` | 提交新的价格和剩余量，返回改单结果。 |
| `DELETE /orders/{id}` | 按 ID 撤单，返回撤单结果。 |
| `GET /book` | 返回两侧前几档，每档包含价格 tick、剩余总量和订单笔数。并发入口可附上已处理序号。 |

1. 先用 FastAPI 测试客户端跑通一次「挂单 → 改量 → 撮合 → 撤单 → 查询」。输入模型校验枚举、正数数量和整数 tick。当前 `SUBMIT_RESULT` 表达成交状态，演示先展示状态与盘口。要展示逐笔成交时，先在 C++ 增加可验证的成交记录接口。
2. 前端先做挂单表单、买卖盘口表和结果区。提交后用 `fetch` 调接口并刷新盘口；改单和撤单使用明确的订单 ID。页面可以按项目的 tick 规则把 `10001` 显示为 `100.01`，传给服务的价格仍用整数。先用请求后的刷新验证整条路径，实时推送留给后续独立任务。
3. 给演示准备一组可复算的订单。浏览器里展示的盘口要和同样请求经 Python 直接调用的结果一致。先把 C++ 核心 benchmark 和 HTTP 端到端耗时各自记下，后者包括排队、绑定和 JSON 转换。

接口和页面都接好后，在绑定使用的同一个虚拟环境启动服务。另开一个终端请求 `/book` 检查 JSON，再用浏览器打开 `http://127.0.0.1:8000/`。

```bash
python -m pip install fastapi uvicorn
PYTHONPATH="$PWD/build/v2-python" python -m uvicorn server.app:app --host 127.0.0.1 --port 8000 --workers 1
```

**验收** 新环境可以导入扩展。启动单进程服务后，浏览器能下单、改单、撤单并刷新盘口，固定脚本能核对最终状态。

## 下一步先做什么

先做第 1 节的 FOK 对照实验。在一张记录里写下提交 SHA、原始调用栈、前后两份 JSON、同名用例的中位数与 CV，以及 CTest 结果。完成这项后再开始并发队列，后面的并发基线就有一个可复现的单线程参照。

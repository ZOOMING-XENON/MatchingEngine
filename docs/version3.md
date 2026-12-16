# task
1. 请你使用@include\ThreadPool.hpp 的逻辑帮我实现一个多线程的撮合方式。虽然这个@include\ThreadPool.hpp 可能有点接口不适配，但是因为这是我学习的一个代码模板，所以我想尽可能使用它。
2. 请你尽量少改动原本的代码实现，做增量开发即可。我有一个想法，就是做一个测试逻辑和@bench\bench_engine.cpp 一样，但是使用并行方法的代码（或者直接在bench\bench_engine.cpp里面加上并行实现的BM 测试）
3. 详细告诉我怎么实现上述并行的，如何运行测试（cmd是什么）。因为我不懂并发编程，thread、future、package_task啥都不太懂，请你先列出我需要知道的知识点（例如需要了解1. std::thread, 2....Arg）然后依次用最通俗的语言教我。写在这个md即可。
4. 本md也应当详细记录你修改了什么地方。并且在你新建的大段代码或者新文件上面批注"GPT Generation"

# Version 3 多线程撮合练习

> GPT Generation · 实现指导、练习片段和实测结果

四簿并行基准已实现在 [`bench/bench_engine.cpp`](../bench/bench_engine.cpp)。本页保留循序渐进的练习步骤，实测数据见[性能结果](#性能结果)。

## 先选对并行的单位

用 **一个标的一本 `OrderBook`、一整批买单一个任务**。例如，四本订单簿分别代表四个独立标的。线程池可以同时撮合不同标的。同一本订单簿里的买单仍通过同一个 `for` 循环按顺序提交，沿用引擎原有的价格优先和同价 FIFO。这里用数组下标代表标的，`ORDER` 本身无需新增字段。

读一下 [`OrderBook::submit`](../src/orderbook.cpp) 和 [`OrderBook` 的成员](../include/orderbook.h)。下单可能改动买卖两边的价格档、档内队列和共同的 `location` 索引。FOK（全部立即成交，否则撤销）还会先检查可成交量，然后才尝试成交。想象卖盘只有 10 手，两笔各要 10 手的 FOK 买单同时检查，都可能以为这 10 手属于自己。两个线程同时写容器也会造成数据竞争。给整次 `submit` 加一把锁会把同一本簿的操作串行化，谁先拿到锁也未必符合原本的订单输入顺序。按标的分工可以保留簿内顺序，同时让不同盘口真正独立地工作。

起步用 [`BM_FullMatch/FOK_ExactLiquidity`](../bench/bench_engine.cpp) 的负载。每一本簿预先挂卖单，然后发出数量和价格恰好能吃完卖盘的 FOK 买单。四本簿可以使用同一份只读订单样本，即使两本簿出现相同的 `order_id`，它们也有各自的 `location`。始终用四本簿做对照，分别测主线程直接跑和线程池用 1、2、4 个工作线程跑。原单簿基准可以用来学习测试结构。比较加速比时，以新的四簿串行基准为参照。

## 你需要掌握的知识点

1. `std::thread`、`join()`、线程池和任务粒度。
2. `mutex`、`lock_guard` 和 `unique_lock`。
3. `condition_variable`、带条件的 `wait`、`notify_one` 和 `notify_all`。
4. Lambda 捕获、值和引用，以及被捕获对象的生命周期。
5. `std::future<T>`、`get()` 和任务异常。
6. `std::packaged_task<R()>`、`std::function<void()>`、`shared_ptr` 和 `make_shared`。
7. `template`、`F`、`Arg...`、`&&`、`std::forward` 和 `std::decay_t`。
8. `std::tuple`、`std::apply` 和 `std::move`。
9. 后置返回类型、`std::invoke_result_t` 和 `decltype`。
10. `std::size_t` 和头文件中的 `inline`。

## 按顺序读懂你的 `ThreadPool.hpp`

下面都对应你的 [`ThreadPool.hpp`](../include/ThreadPool.hpp)。先弄清任务如何从提交方到达工作线程，再回来读模板。

### 1. `std::thread` 和 `join()`

在构造函数里，`workers.emplace_back([this] { this->worker(); })` 每执行一次，就创建一个运行 `worker()` 的新线程。工作线程会反复领任务。`pool.enques(...)` 只是提交工作，已有的线程会取任务执行。一次任务给同一本簿处理整批订单，可把入队、唤醒和取结果的开销分摊到整批。`join()` 让调用者等待某条线程执行结束。析构时，线程池设置停止标志、唤醒线程，线程把队列中已有的任务处理完再退出，最后由析构函数逐个 `join()`。如果构造到一半创建线程失败，`catch (...)` 也会先收尾，再把异常向外抛。

### 2. `mutex` 和两种锁对象

`mtx` 像任务队列的一把钥匙。一条线程持有它时，其他线程只能等。`lock_guard` 构造时加锁，离开大括号时自动解锁，适合入队这种很短的操作。`unique_lock` 也会在离开作用域时释放锁，还允许中途解锁和重新加锁，所以 `cv.wait` 能暂时放下它。`mtx` 保护 `myque` 和 `isstop`。`worker()` 取走任务后先离开加锁作用域，再调用 `task()`，这样其他工作线程可以同时领任务。

### 3. 条件变量和唤醒

`cv` 是条件变量。`cv.wait(lock, ...)` 检查的条件是“队列有任务，或者线程池要停了”。条件为假时，线程在等待期间会释放 `mtx`，提交方因而能拿到锁入队。醒来后，工作线程重新拿锁并检查条件，因为空队列也可能发生唤醒，或者任务已经被另一个线程领走。`notify_one()` 通知一个等待中的线程重新检查，用在新增一个任务之后。`notify_all()` 通知所有等待线程，用在停机时。可以把通知理解成门铃，真正决定有没有工作的是锁保护下的队列状态。工作线程看到 `isstop && myque.empty()` 才退出。

### 4. Lambda、捕获和生命周期

`[i, &books, &bids] { ... }` 相当于创建一个可以稍后调用的小函数。它复制当时的 `i`，所以循环继续递增也不会改变这项任务的簿编号。`&books` 和 `&bids` 让任务访问原有对象。`books` 中每个下标只分配一个任务，`bids` 同时只读。不要写 `[&]` 后直接在任务里用循环变量 `i`，线程可能在下标变化后才读取它，甚至在该变量已销毁后访问它。

把订单样本和 `books` **声明在池之前**。C++ 局部对象按声明的反顺序销毁，异常提前退出时也会先销毁线程池、等所有已提交的任务结束，然后再销毁它们所引用的数据。正常路径每轮先收齐 `future`，再检查、清理或重用这些簿。

### 5. `future<T>`

你可以把它当成取结果的凭证。`enques` 返回 `future` 时，任务可能还在排队。`future.get()` 如果发现任务还没有完成，就等到任务产生结果。`future<std::size_t>` 可以取回每本簿全成的买单数。任务内部抛出的异常也会在 `get()` 时重新抛出，同一张凭证只能 `get()` 一次。即使任务返回 `void`，也能通过 `future<void>::get()` 等完成并接收异常。

先把四个任务都提交，再依次 `get()`。按下标取结果只规定主线程的取结果顺序，后台任务可以先后任意完成。如果每次提交后立刻 `get()`，下一个任务就要等前一个做完才有机会入队。

### 6. 包装任务的三层类型

以一个返回 `int` 的任务为例，`functype` 是 `int`，`functype()` 是函数签名 `int()`，意思是“调用时零参数，返回 `int`”。外部参数在入队时已经存好了。

1. `std::packaged_task<int()>` 包装实际工作。通过 `get_future()` 拿到取结果的凭证，工作线程调用包装后的任务时，返回值或异常会存到和凭证共享的状态中。
2. `std::make_shared` 创建 `packaged_task` 并返回 `shared_ptr`。它是一个可复制的智能指针，最后一个持有者离开时才销毁所指对象。`packaged_task` 自己只能移动。这里让 Lambda 捕获可复制的 `shared_ptr`，就满足了 C++17 的 `std::function` 对可复制目标的要求。
3. `myque.emplace([task] { (*task)(); })` 把这个 Lambda 放进 `std::function<void()>` 队列。调用它只负责启动包装任务，Lambda 本身返回 `void`。用户函数仍可返回 `int` 或其他结果，主线程从对应的 `future` 取得它。

### 7. `F`、`Arg...` 和 `forward`

看调用 `pool.enques([](int x) { return x * 2; }, 21)`。`F` 代表这段 Lambda 的类型，`Arg...` 是一包参数类型，这次包里只有 `int`。`typename... Arg` 声明类型包，`Arg&&... arg` 接收相应的一包值。`std::forward<Arg>(arg)...` 的最后三个点表示“每个参数都做一遍 `forward`”，参数包可以有零个元素。`catch (...)` 的三个点单独表示捕获任意类型的 C++ 异常。

形参的 `F&&` 和 `Arg&&` 在这里是转发引用。模板会推断传入的是一个有名字、可继续使用的对象（左值），还是一个临时值等可被移动的对象（右值）。`std::forward` 按推断得到的类别转交，方便在存入任务时从左值复制、从右值移动。`std::decay_t` 把类型处理成适合按值存放的形态，例如 `const int&` 变成 `int`。因此普通参数默认会在任务中存一份值。如果要引用原对象，可像本练习一样用 Lambda 明确捕获引用，也可以在合适的函数参数上用 `std::ref`，两种写法都要保证原对象足够长寿。

### 8. `tuple`、`apply` 和 `move`

`tuple` 是一组可以装不同类型的值。模板把用户参数装进 `args`，把函数存进 `callable`。执行时，`std::apply` 把组里的值按顺序展开来调用函数，例如把 `{21}` 展开成 `callable(21)`。你在注释里提到的 `std::bind` 也能提前绑定一部分参数，当前模板用的是 Lambda 加 `tuple` 和 `apply`。`mutable` 允许 Lambda 在调用时从捕获的成员里移动。

`std::move` 表示“这个对象的内容可以拿走”，它本身只是转换值类别。在 `task = std::move(myque.front())` 中，移动赋值把队头任务交给工作线程的局部变量，随后 `pop()` 删除队头。`std::apply(std::move(callable), std::move(args))` 则让调用使用可移动的函数对象和参数，这和任务只执行一次的设计匹配。

### 9. `invoke_result_t` 和 `decltype`

`auto enques(...) -> std::future<...>` 把返回类型写在箭头后面。`std::invoke_result_t` 问编译器“用这些类型调用这个可调用对象，表达式的结果是什么类型”，据此得到 `future<int>` 等具体类型。你也可以用 `decltype` 对等价的调用表达式取类型，比如 `decltype(std::invoke(std::declval<std::decay_t<F>>(), std::declval<std::decay_t<Arg>>()...))`。它只检查表达式类型。直接写 `decltype(f(arg...))` 会把有名字的参数当作左值来调用，可能与模板实际从 `tuple` 移出参数时选到的重载不同。C++17 的 `std::invoke_result_t` 也可以表达成员指针等 `std::invoke` 支持的调用形式。

### 10. `size_t` 和 `inline`

`std::size_t` 是 `sizeof` 的无符号结果类型，也常拿来表示容器大小和下标。常见 64 位环境中它占 8 字节，常见 32 位环境中占 4 字节，实际值看 `sizeof(std::size_t)`。这里线程数先用有符号的 `int` 检查 `<= 0`，再转成 `size_t` 交给 `reserve`，这样负数不会被转换成很大的无符号数。头文件里类外定义的普通函数加上 `inline`，允许多个包含此头文件的 `.cpp` 各自看到一份相同的定义。

## 动手 1：单独体验一次任务提交

在 PowerShell 里运行下面的命令。这里把短程序通过标准输入交给 GNU C++ 编译器，生成的可执行文件放在 `build/v3-guide-check`。第一次先猜输出，第二次把 `first` 的 Lambda 改成抛出 `std::runtime_error`，再试着用 `try/catch` 在 `first.get()` 周围接住它。

```powershell
# GPT Generation
New-Item -ItemType Directory -Force build/v3-guide-check | Out-Null
$threadPoolExample = @'
// GPT Generation
#include "ThreadPool.hpp"
#include <iostream>

int main() {
    ThreadPool pool{2};
    auto first = pool.enques([](int x) { return x * 2; }, 21);
    auto second = pool.enques([] { return 7; });
    std::cout << first.get() << ' ' << second.get() << '\n';
}
'@
$threadPoolExample | g++ -std=c++17 -I include -x c++ - -o build/v3-guide-check/thread_pool_smoke.exe
if ($LASTEXITCODE -eq 0) { .\build\v3-guide-check\thread_pool_smoke.exe }
```

预期是 `42 7`。即使 `second` 的任务先完成，打印也会先取 `first`。如果要让 `first` 抛异常的练习沿用返回类型 `int`，给 Lambda 写上 `-> int`。

## 动手 2：在现有 benchmark 中加一组四簿测试

### 第一步：先写四簿串行对照

1. 在 [`bench/bench_engine.cpp`](../bench/bench_engine.cpp) 的匿名命名空间内自己新增 `BM_MultiBookFokExact(benchmark::State& state)`。添加 `<array>`、`<future>`、`<memory>` 和 `"ThreadPool.hpp"`，在新增代码块前加 `// GPT Generation`。
2. 参照同文件的 `BM_FullMatch`，用 `SEED`、`price_groups`、`orders_per_group` 和 `make_ask_orders` 生成卖单，按价格做 `std::stable_sort`。为每笔卖单生成一笔同价、同数量的 FOK 买单，并加 `match-` 前缀区分买卖 ID。实现在 `make_full_match_workload` 中共用这段逻辑，在 `for (auto _ : state)` 之前生成订单样本。
3. 声明 `constexpr std::size_t book_count = 4` 和 `std::array<OrderBook, book_count> books`。自己写一个 `submit_bids(OrderBook& book, const std::vector<ORDER>& bids)`，返回 `std::size_t`。它按顺序遍历 `bids`、调用 `book.submit(bid)`，逐笔数出返回 `SUBMIT_RESULT::FULLY_MATCHED` 的订单。
4. 循环的每一轮测一个批次。先 `state.PauseTiming()`，给四本簿都挂上卖单，再 `state.ResumeTiming()`。串行路径让主线程按下标调用四次 `submit_bids`，记录每一本簿的全成数。用 `std::array<std::size_t, book_count> filled{}` 存结果。
5. 撮合完成后再次暂停计时。逐本检查 `filled[i] == bids.size()`，并检查 `books[i].levels(DIRECTION::Ask)` 和 `books[i].levels(DIRECTION::Bid)` 都为空。遇到错误时调用 `state.SkipWithError(...)`，消息中带上簿的下标，然后 `return`。验证成功意味着四本簿已经为空，可以恢复计时并在下一轮重新挂卖单。
6. 循环正常结束后调用 `report(state, book_count * bids.size())`。当前每本簿计时处理 `20 × 100 = 2000` 笔，一轮共 `8000` 笔。挂卖单是准备工作。

### 第二步：加线程池路径

1. 用 `state.range(0)` 读取注册参数。`0` 表示上面的串行路径。参数大于零时，用 `std::make_unique<ThreadPool>(static_cast<int>(state.range(0)))` 构造线程池。可以用 `std::unique_ptr<ThreadPool>` 保存它，参数为 `0` 时让指针保持空。把线程池放在两份订单数据和 `books` 之后声明，并在计时循环前构造一次。`ThreadPool{0}` 会抛出异常。
2. 在原来计时调用 `submit_bids` 的位置加上池的分支。以下片段假设 `pool` 是非空的 `unique_ptr`，`filled` 是第一步中的结果数组。请自己将它接到分支里，并保留串行分支供对照。

   ```cpp
   // GPT Generation
   std::array<std::future<std::size_t>, book_count> pending;
   for (std::size_t i = 0; i < book_count; ++i) {
       pending[i] = pool->enques([i, &books, &bids] {
           return submit_bids(books[i], bids);
       });
   }
   for (std::size_t i = 0; i < book_count; ++i) {
       filled[i] = pending[i].get();
   }
   ```

3. 处理失败路径。用 `try/catch (const std::exception& error)` 包住池的构造和计时循环，失败时用 `state.SkipWithError(error.what())` 结束当前用例并立即返回。此时可能还有任务没取结果，池的析构函数会 `join` 工作线程。上一步的声明顺序保证执行中的任务始终能访问 `books` 和 `bids`。成功路径等所有 `get()` 返回后，主线程才进入第一步的验收。
4. 在文件底部注册。可以先只注册 `Arg(0)` 跑通第一步，然后补齐另外三档。

   ```cpp
   // GPT Generation
   BENCHMARK(BM_MultiBookFokExact)
       ->Arg(0)->Arg(1)->Arg(2)->Arg(4)
       ->Iterations(batches_with_removals)->UseRealTime()->Repetitions(repetitions);
   ```

5. 自己走一遍一轮的顺序。主线程暂停计时并挂卖单 → 恢复计时 → 提交四个任务 → 等待四份结果 → 暂停计时并检查盘口 → 恢复计时进入下一轮。在线程池路径中，入队、工作线程调度和 `get()` 等待都在计时内。`UseRealTime()` 用实际经过的时间统计整个批次。工作线程数由你的池决定，benchmark 的 `Threads(...)` 会让 Google Benchmark 另起线程同时运行基准函数，这里只需 `Arg(...)`。

[`bench/CMakeLists.txt`](../bench/CMakeLists.txt) 已把 `include` 加进搜索路径，通过 `find_package(Threads REQUIRED)` 查找当前工具链的线程支持，并给 `bench_engine` 链接 `Threads::Threads`。

## 在 Windows 终端编译和验证

在 `E:\MatchingEngine` 仓库根目录打开 PowerShell。下面使用项目环境已有的 Ninja 和 GNU C++ 工具链，`build/v3-guide-check` 是这次的构建目录。配置命令生成构建文件，构建命令编译项目，CTest 检查原有五项功能测试。

```powershell
cmake -S . -B build/v3-guide-check -G Ninja -DCMAKE_BUILD_TYPE=Release -DMATCHING_ENGINE_BUILD_BENCHMARKS=ON
cmake --build build/v3-guide-check --parallel 4
ctest --test-dir build/v3-guide-check --output-on-failure --no-tests=error
.\build\v3-guide-check\bench\bench_engine.exe --benchmark_list_tests
.\build\v3-guide-check\bench\bench_engine.exe --benchmark_filter='^BM_FullMatch/FOK_ExactLiquidity/' --benchmark_dry_run=true
```

用下面的命令检查 `BM_MultiBookFokExact` 和运行性能比较。正式运行会交错执行各档的重复测量，并把汇总结果写入 `build/v3-guide-check/bench/version3.json`。

```powershell
.\build\v3-guide-check\bench\bench_engine.exe --benchmark_filter='^BM_MultiBookFokExact/' --benchmark_dry_run=true
.\build\v3-guide-check\bench\bench_engine.exe --benchmark_filter='^BM_MultiBookFokExact/' --benchmark_enable_random_interleaving=true --benchmark_report_aggregates_only=true --benchmark_out=build/v3-guide-check/bench/version3.json --benchmark_out_format=json
```

- 快速检查应列出 `/0/`、`/1/`、`/2/`、`/4/` 四行。每行执行一轮，每本簿都应全成且为空，每轮应报告 `orders_per_batch=8k`。直接检查输出中有没有 `ERROR OCCURRED`。可以临时把第一笔 FOK 买单的价格调到所有卖价以下，确认各档能报错，再恢复原价格。
- 正式跑看 `Time` 的 `median` 或 `items_per_second`。同样是 8000 笔，四线程加速比等于 `/0/` 的 `Time` 中位数除以 `/4/` 的 `Time` 中位数。`/0/` 与 `/1/` 的差值包含把工作交给线程池的开销，也会受到核心调度等因素影响。任务很短时，排队和线程切换可能吃掉并行收益。
- 跑通后可用 `BM_FullMatch/FOK_ExtraLiquidity` 再练一个场景。仍以每本簿一项任务提交买单，验证改成卖盘只剩一笔且剩余量为 1，买盘为空。串行和线程池路径沿用同一套验证。

## 本次改动和验证记录

| 文件 | 本次操作 |
| --- | --- |
| [`bench/bench_engine.cpp`](../bench/bench_engine.cpp) | 提取原有全成负载生成逻辑供两个基准共用。新增 `BM_MultiBookFokExact` 和四档注册，通过 `ThreadPool::enques` 分配任务，并逐簿核对全成数和盘口。 |
| [`bench/CMakeLists.txt`](../bench/CMakeLists.txt) | 为 `bench_engine` 声明线程库依赖。 |
| [`docs/version3.md`](version3.md) | 记录并行设计、线程池源码讲解、构建运行命令和实测结果。 |

Windows Release 构建通过。线程池示例输出 `42 7`，原有 CTest 五项和全部 13 个 benchmark 的 dry run 通过，其中四个新用例均按每批 8000 笔报告。

## 性能结果

Windows、Intel Core Ultra 7 270K Plus、GNU C++ 16.2、Release。四档都撮合四本独立的订单簿，每批 8000 笔 FOK 买单，每次测量 30 批，共重复 5 次。表中时间为每批墙钟耗时的中位数，含任务入队和等待完成。挂卖单、线程池构造和盘口验收在计时区间外。

| 模式 | 每批耗时中位数 | 吞吐量 | 相对主线程串行 |
| --- | ---: | ---: | ---: |
| 主线程串行 | 493.35 µs | 16.22 百万笔/秒 | 1.00× |
| 线程池 1 个工作线程 | 537.19 µs | 14.89 百万笔/秒 | 0.92× |
| 线程池 2 个工作线程 | 362.25 µs | 22.08 百万笔/秒 | 1.36× |
| 线程池 4 个工作线程 | 340.18 µs | 23.52 百万笔/秒 | 1.45× |

本次测试中，4 个工作线程把一批订单的耗时从 493.35 µs 降到 340.18 µs，**耗时减少 31.05%，吞吐量提高约 45.0%**。1 个工作线程仍需依次处理四个任务，并承担排队和唤醒开销，每批耗时比主线程直接处理多 8.89%。

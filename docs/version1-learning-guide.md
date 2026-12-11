# MatchingEngine v1 实作指南

v1 的目标是交付一个可复现的单品种限价撮合项目。完成后，你能用 Python 调用 C++ 内核跑一组固定种子的订单流实验，在图上解释不同到达率或买卖比例对成交率和盘口价差的影响，并让别人从 GitHub Release 的源码复现。

## 0. 从可构建的提交开工

当前本地的 `main` 和 `version1` 都指向 `76baadd`，`ci/bootstrap` 的 `7601354` 包含 CI 和 benchmark 可选开关。之前从 Git 导出干净源码验证过，旧 `main` 会因为缺少本地 `benchmark/` 而配置失败，`ci/bootstrap` 关闭 benchmark 后可构建，CTest 6/6 通过。GitHub Actions 是否通过需要在 PR 上确认。

先检查 `git status --short --branch` 和 `git diff --cached --stat`，识别已有修改与误暂存的文件。让 `ci/bootstrap → main` 的 PR 先通过 Linux CI。从合并后的 `main` 创建功能分支，每阶段用一个小 PR。当前 `version1` 可以保留作旧版参照。

在 WSL 用新构建目录重复这一组命令。每个阶段的 PR 都从这里验收。

```bash
cmake -S . -B build/v1-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/v1-debug --parallel
ctest --test-dir build/v1-debug --output-on-failure --no-tests=error
```
| 参数 | 含义 |
|---|---|
| --test-dir build/v1-debug | 在这个构建目录里查找并运行 CMake 注册的测试。 |
| --output-on-failure | 用例失败时显示它的输出，方便看到哪个检查出了问题。 |
| --no-tests=error | 如果一个测试都没找到，就让命令失败，避免 CI 把“没跑测试”判成成功。 |


阅读 [CTest 命令手册](https://cmake.org/cmake/help/latest/manual/ctest.1.html) 和 [GitHub 受保护分支](https://docs.github.com/en/repositories/configuring-branches-and-merges-in-your-repository/managing-protected-branches/about-protected-branches)。先找出 CTest 如何决定某个进程通过，以及如何让 CMake 的构建任务成为 PR 合并检查。

## 1. 把现有撮合变成自动检查

从 [submit.cpp](../src/submit.cpp)、[test_FOK.cpp](../test/unit/test_FOK.cpp) 和 [main.cpp](../main.cpp) 入手。当前撮合逻辑在 `submit()`，它返回 `void`。有些测试只打印盘口，CLI 目前也只加载 CSV。

1. 先给 `test_FOK.cpp` 增加一个内存构造的双边用例。挂两笔同价卖单 A、B，数量分别为 3、5，提交同价数量 9 的 FOK 买单。逐笔比较执行前后盘口，验证 A、B 顺序和数量一致，买单无挂单。故意改错一个预期，确认 CTest 失败，再恢复。
2. 在 `include/submit.h` 草拟 `SubmitResult` 和 `Trade`。考虑状态、取消或挂簿的余量、maker ID、taker ID、成交 tick 和数量。把 `src/submit.cpp` 每次成交的信息填到结果，展示逻辑由调用方消费结果。定义拒单、IOC 正常撤余量和 FOK 未成交各自的状态。
3. 给两个方向都测一次价格优先和 FIFO。再覆盖跨档部分成交、GTC 余量入簿、IOC 撤余量、FOK 恰好足量和不足。测试直接比较成交序列和最终盘口。用显式检查和非零退出码保证 Release 构建也会执行检查。
4. 两边用例都通过后，再考虑把 `submit.cpp` 中镜像的买卖循环收成一个通用撮合路径。先画图说明如何选本方与对手方，以及成交价取哪边。

**验收** 固定输入能断言每一笔成交的对手方、价格、数量和顺序。把 FIFO 故意改错后，至少一条用例会失败。

## 2. 用 RAII 修清楚所有权，再学习容器替换

先读 [struct.h](../include/struct.h)、[add.cpp](../src/add.cpp)、[loader.cpp](../src/loader.cpp)、[cancel.cpp](../src/cancel.cpp) 和 [bench_engine.cpp](../bench/bench_engine.cpp)。现在档位和订单用 `new` 分配，撤单和全成交时从 vector 擦除指针，指针指向的对象未随之销毁。benchmark 的手动清理只能看到仍在簿里的对象。

RAII 的核心是让资源的生命周期跟随拥有它的 C++ 对象。对象离开作用域时，析构函数释放资源。容器按值保存元素时，容器已经负责元素的生命周期。值对象、`std::unique_ptr` 和后面会用到的 `std::unique_lock` 都可以用来练习这条规则。

1. 先写一个十行左右的本地练习，让对象的析构函数打印 ID。观察正常退出、提前 `return` 和抛异常时的析构顺序，再对比 `vector<T>::erase` 与 `vector<T*>::erase`。
2. 在 `include/struct.h` 把档位和订单改为容器按值持有，先保留 vector。跟着编译错误检查 `add.cpp`、`loader.cpp`、`submit.cpp` 和 `cancel.cpp` 的创建和擦除路径。把 `print_book(ORDER_BOOK book)` 改为按 const 引用读取，删除 benchmark 里与新所有权重复的手工释放。检查 loader 是否会向同一价格插入重复档位。
3. 让 Linux 的 ASan/UBSan 构建跑一遍 CTest 和短回放，覆盖全成交、撤掉最后一单、订单簿销毁三个路径。回看每一条路径上谁持有对象、谁只临时读取对象。
4. 在独立改动中把每档的订单队列换成 `std::list<ORDER>`，用 `push_back` 入队、`front` 取 maker。为了让档位定位也清楚，再评估用两个有序 `std::map<Price, PriceLevel>`，卖盘升序、买盘降序，两边都从 `begin()` 拿最优价。一次只换一层容器，沿用阶段 1 的成交序列测试。

list 已知节点迭代器时可以常数时间删除，但查找未知节点依然是线性的。map 能用对数时间查找或插入档位。链表节点的分配和指针跳转可能抵消收益，尤其在浅队列里。保留阶段 2 中修好所有权的 vector 版本作为 A/B 参照，复用 `bench/` 的固定 workload，以 Release 构建比较同价深队列、多档位、撤单密集三种场景，记录编译器、机器、seed 和重复次数。

阅读 [C++ Core Guidelines 的 RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)、[Rule of Zero](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rc-zero)、[std::list::erase](https://en.cppreference.com/w/cpp/container/list/erase.html)、[std::map](https://en.cppreference.com/w/cpp/container/map.html) 和 [Clang AddressSanitizer](https://clang.llvm.org/docs/AddressSanitizer.html)。

## 3. 按 ID 撤单，再实现 Modify

建议新建 `include/order_book.h` 和 `src/order_book.cpp`，让一个双边 `OrderBook` 持有两侧盘口和统一的活动订单索引。先写接口草图，在 `test/unit/` 写调用方，再确定私有表示。

```cpp
SubmitResult submit(ORDER order);
CancelResult cancel(const OrderId& id);
ModifyResult modify(const OrderId& id, Price new_price, Quantity new_remaining);
```

1. 用 `unordered_map<OrderId, OrderLocation>` 存活动订单的位置。先用方向、价格和对应 list 迭代器作为位置。于是按 ID 定位平均 O(1)，找档位 O(log L)，已知节点的擦除 O(1)，其中 L 是该侧档位数。覆盖最后一单被删除时的档位清理。想继续优化时再考虑保存档位迭代器，并写清相应失效规则。
2. 把挂单入簿、全成交删除、主动撤单和改单重新入队集中到少量内部操作。活动订单每个 ID 在簿中恰好出现一次，索引恰好指到那一个节点。重复活动 ID 在任何撮合或状态更新前拒绝，撤不存在的 ID 返回明确状态。索引只存 list 迭代器，避免缓存会因哈希表 rehash 失效的哈希迭代器。
3. 写一个测试检查函数，逐档遍历并核对索引，还要检查空档位、正剩余量、遍历顺序。考虑订单簿的复制语义。默认复制会把迭代器句柄也复制过去，可以先禁用复制和移动。插入可能在 list 或哈希表分配时失败，想清楚哪一次修改需要回滚；区分「索引保持一致」与「整条命令具备强异常保证」。
4. Modify 的第一条规则用同价减量保留位置。先约定参数是**新的剩余量**，同价同量返回成功且状态不变，零量按无效参数拒绝，客户端可显式撤单。再实现同价增量排到队尾、改价撤旧位置后用同 ID 重新进入撮合。先验证参数和订单状态，再移除旧节点。把重新撮合后全成、部分成后重新挂单、旧价位清空三个分支分别测试。
5. 让 CSV 回放通过同一应用入口按顺序提交命令。若保留独立盘口 fixture 加载，则也要走维护索引的插入路径。测试重复 ID、跨档全成交后的旧 ID 撤单、同价减量/增量后的下一笔 maker、改单拒绝后原单仍在。

阅读 [std::unordered_map 的复杂度与迭代器失效](https://en.cppreference.com/cpp/container/unordered_map.html) 和 [半开区间与节点删除的 list 手册](https://en.cppreference.com/w/cpp/container/list/erase.html)。

**自查题** 如果 A、B 同价且 A 在前，分别对 A 减量、增量、改价，下一笔主动单会先打谁？用三个小测试回答。

## 4. 先跑单线程 Monte Carlo，再用线程池并行

### 4.1 订单流模型

建议把输入和输出的纯 C++ 类型放在 `include/simulation.h`，生成与回放放在 `src/simulation.cpp`。先在 CLI 或测试里运行单条轨迹。

1. 草拟 `ScenarioConfig`，包含 `seed`、时长（秒）、到达率（单/秒）、买单概率、中心价格 tick、价格偏移与数量范围。用 `std::mt19937`、指数分布生成相邻到达间隔（均值为 `1 / 到达率`）、Bernoulli 选方向、整数分布选 tick 和数量。按累计模拟时间生成命令，遇到相同时间戳时按生成序号处理。每条轨迹有自己的随机引擎和订单簿。
2. 先用小固定盘口预热，以 `submit()` 喂限价单。输出每条轨迹的一行摘要，再为一条轨迹保留成交与采样盘口。定义主动成交量占比为实验阶段主动成交数量之和除以实验阶段有效提交量，每笔成交只计一次，零分母记缺失。spread 用双边都非空时的 `best_ask - best_bid`，同时记录有效采样数。先固定模拟时长和预热规则，再比较低/高到达率与平衡/偏买两组配置。
3. 用每种配置多个独立 seed，报告每轨迹指标的均值和跨 seed 分位数，并记录样本数。固定同一构建环境测试同一 seed 的成交序列；跨平台要精确复现时，保存生成后的命令流作为实验输入。把模拟时间和运行程序的真实耗时分别记录。
4. 写边界测试覆盖无订单、仅买单、单边空簿。先校验参数范围，再构造分布。用手算的小订单序列核对统计，再跑大规模情景。

阅读 [标准库随机数总览](https://en.cppreference.com/w/cpp/numeric/random.html)、[std::exponential_distribution](https://en.cppreference.com/w/cpp/numeric/random/exponential_distribution.html) 和 [std::bernoulli_distribution](https://en.cppreference.com/w/cpp/numeric/random/bernoulli_distribution.html)。

### 4.2 并发练习

用线程池并行执行独立的 `run_one(config, seed)`。一条轨迹的撮合仍由一个 worker 按序完成，任务之间只汇总结果。

1. 在 `include/bounded_queue.h` 先做固定容量队列。用一个 mutex 保护队列和关闭标志，以带谓词的 `condition_variable::wait` 实现等待。先选定队满立即返回 `Full` 的策略。关闭后拒绝提交，已入队任务允许取完，`close()` 唤醒等待者。用小容量测试队满和关闭两条路径。
2. 在 `src/thread_pool.cpp` 做 C++17 worker 循环，取到任务后在锁外执行。先用简单任务验证多 worker 和 drain，再用 `packaged_task/future` 传回返回值和异常。设计部分 worker 启动失败时的回收路径；析构先关闭队列，再 join 所有已启动线程。想清楚 `close()` 和 `submit()` 并发时以哪个锁内动作决定任务是否被接收。
3. 给每个任务预分配逻辑索引和 seed，按索引汇总结果，避免完成顺序改变报告。提交遇到 `Full` 时，协调线程可以先收完一条在途任务，再重试同一条轨迹。验收用例比对同一实验在 1 个与 N 个 worker 下的输出，测试正常任务、抛异常任务、队满和关闭，给并发测试配置超时并在 Linux TSan 构建运行。

阅读 [condition_variable::wait](https://en.cppreference.com/w/cpp/thread/condition_variable/wait.html)、[std::thread::join](https://en.cppreference.com/w/cpp/thread/thread/join.html)、[std::packaged_task](https://en.cppreference.com/w/cpp/thread/packaged_task.html) 和 [Clang ThreadSanitizer](https://clang.llvm.org/docs/ThreadSanitizer.html)。

## 5. Python 桥接与可视化

1. 先让 C++ 命令行导出情景摘要 CSV，写 `python/plot_scenarios.py` 用 Matplotlib 读取并生成一张成交率和一张 spread 对比图。用含单边空簿的小 fixture 校验空值处理和坐标单位。
2. 新建 `bindings/module.cpp`，用 pybind11 绑定一个批量函数，例如 `run_scenarios(configs, seeds, workers)`。CMake 中用可选开关包住绑定目标，开启时用 `find_package(pybind11 CONFIG REQUIRED)` 和 `pybind11_add_module`，链接现有 C++ 内核。若 Linux 上静态库链接扩展时要求位置无关代码，就在该库目标设置 `POSITION_INDEPENDENT_CODE`。先在 WSL 用同一环境的 Python、编译工具和依赖完成 `import`。
3. 参数在 Python 边界校验并转成纯 C++ 数据。返回按值的结果，给 Python 绘图使用。先保留默认 GIL 行为，批量计算如果需要允许其他 Python 线程运行，再把释放范围限制在纯 C++ 计算区间，转换回 Python 对象前恢复 GIL。C++ worker 只接触 C++ 数据。
4. 写一个 Python smoke test，固定 seed 调用扩展并核对关键数字和 C++ CLI 一致。README 给一条可复制的运行命令，输出表格和 PNG。先完成一条「导入扩展、运行情景、生成图」的演示路径。

阅读 [pybind11 First steps](https://pybind11.readthedocs.io/en/stable/basics.html)、[CMake 与构建](https://pybind11.readthedocs.io/en/stable/compiling.html)、[GIL](https://pybind11.readthedocs.io/en/stable/advanced/misc.html) 和 [Matplotlib subplots](https://matplotlib.org/stable/api/_as_gen/matplotlib.pyplot.subplots.html)。

## 6. 用 GitHub Release 交付

1. 现在就为每阶段开 Issue，每个 Issue 写输入、预期输出和验收测试。PR 里写一条可复跑的命令，附测试或 benchmark 输出。合并前审查 diff，留意目录里已有的构建产物和 Excel 临时锁文件，例如 `~$dev_plan.xlsx`。
2. 基础 Linux CMake/CTest 每个 PR 都跑。订单簿改动加 ASan/UBSan，并发阶段加独立 TSan job，绑定阶段加 Python smoke job。README 写清默认构建和可选 benchmark、Python 模块的依赖及命令。
3. 候选版从干净源码跑测试和 Python 演示，记录编译器、Python 版本、实验配置与 seed。整理 `CHANGELOG.md`，决定公开许可。GitHub Release 说明支持的订单规则、复现命令、代表性图和已知限制。
4. CI 通过后给已验证提交打 `v1.0.0-rc.1` 候选标签，发布预发行版并从 Release 下载源码复跑。候选通过后，从最终已验证提交发布 `v1.0.0` 并附上小型实验配置和示例输出。

阅读 [GitHub 管理 Release](https://docs.github.com/en/repositories/releasing-projects-on-github/managing-releases-in-a-repository)、[Git tag 手册](https://git-scm.com/docs/git-tag) 和 [Semantic Versioning](https://semver.org/)。

## 第一张 Issue

**让 FOK 流动性不足用例自动验证盘口不变。** 从 `test/unit/test_FOK.cpp` 动手。先写 A、B 两笔同价挂单和一笔数量 9 的 FOK，再比较买卖盘的前后快照，确认故意写错预期时 CTest 会失败。做完后，用一句话解释为什么这个用例在换容器前就该具备。接着再给 `submit()` 加结构化结果。

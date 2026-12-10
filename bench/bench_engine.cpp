#include <benchmark/benchmark.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "cancel.h"
#include "submit.h"
#include "workloads.h"

namespace { //这个用法叫做匿名命名空间，其中的函数只有这个cpp可以使用，链接时不会和其他文件同名函数冲突，功能类似static

constexpr int price_groups = 20;
constexpr int orders_per_group = 100;
constexpr int repetitions = 5;
// Bound allocations lost by the engine's current match and cancel paths.
constexpr int batches_with_removals = 30;
/**
 * 
 * constexpr int batches_with_removals = 30; 定义了一个值为 30 的编译期整数常量。
 * 它用在 Google Benchmark 的注册配置里：->Iterations(batches_with_removals)->Repetitions(repetitions);
 * itoration是每次执行重复的次数
 */

void clear_book(ORDER_BOOK& book) {//每次清空
    for (auto* level : book.price_level) {
        for (auto* order : level->order_list) {
            delete order;
        }
        delete level;
    }
    book.price_level.clear();
}
// 统计剩余的order数量
std::size_t resting_orders(const ORDER_BOOK& book) {
    std::size_t count = 0;
    for (const auto* level : book.price_level) {
        count += level->order_list.size();
    }
    return count;
}

void report(benchmark::State& state, std::size_t batch_size) {
    const auto operations = state.iterations() * static_cast<std::int64_t>(batch_size);
    state.SetItemsProcessed(operations); //这个是告诉bm一共处理的多少单
    state.counters["orders_per_batch"] = static_cast<double>(batch_size);//在报告里输出每个批次处理多少单
    state.counters["time_per_order"] = benchmark::Counter(
        static_cast<double>(operations),
        benchmark::Counter::kIsRate | benchmark::Counter::kInvert);
    /**
     * | 同时启用两个选项。kIsRate 先算 总单数 ÷ 总计时时间，得到单/秒。
     * kInvert 再取倒数，得到秒/单，也就是 time_per_order。
     */
}

void BM_CrossMatchFromScratch(benchmark::State& state) {
    std::mt19937 rng{SEED};
    const auto asks = make_ask_orders(price_groups, orders_per_group, rng);
    const auto bids = make_bid_orders(price_groups, orders_per_group, rng);
    if (asks.empty() || asks.size() != bids.size()) {
        state.SkipWithError("Expected equally sized, nonempty ask and bid workloads");
        return;
    }

    ORDER_BOOK ask{DIRECTION::Ask, {}};
    ORDER_BOOK bid{DIRECTION::Bid, {}};
    for (auto _ : state) {
        for (std::size_t i = 0; i < asks.size(); ++i) {
            submit(asks[i], ask, bid);
            submit(bids[i], ask, bid);
        }
        state.PauseTiming(); //这个清空操作不应该记时间
        clear_book(ask);
        clear_book(bid);
        state.ResumeTiming();
    }
    report(state, asks.size() + bids.size());//优化报告内容，这个state结构体应该就是benchmark的大脑核心
}

void BM_PureSubmit(benchmark::State& state) {
    std::mt19937 rng{SEED};
    const auto orders = make_ask_orders(price_groups, orders_per_group, rng);
    ORDER_BOOK ask{DIRECTION::Ask, {}};
    ORDER_BOOK bid{DIRECTION::Bid, {}};

    for (auto _ : state) {
        for (const auto& order : orders) {
            submit(order, ask, bid);
        }
        state.PauseTiming();//校验是不是所有submit都成功，有无没有挂上的
        const bool all_resting = resting_orders(ask) == orders.size() && bid.price_level.empty();
        clear_book(ask);
        clear_book(bid);
        if (!all_resting) {
            state.SkipWithError("Expected all GTC orders to rest on the ask book");
            return;
        }
        state.ResumeTiming();
    }
    report(state, orders.size());
}

void BM_FullMatch(benchmark::State& state, TYPE type, bool extra_liquidity) {
    std::mt19937 rng{SEED};
    auto asks = make_ask_orders(price_groups, orders_per_group, rng);
    // Bids consume the lowest ask first and preserve FIFO at each price.
    std::stable_sort(asks.begin(), asks.end(), [](const ORDER& left, const ORDER& right) {
        return left.price < right.price;
    });
    std::vector<ORDER> bids;
    bids.reserve(asks.size());
    for (const auto& order : asks) {
        bids.push_back({"match-" + order.order_id, type, order.price,
                        order.quantity, DIRECTION::Bid});
    }

    if (extra_liquidity) {
        asks.insert(asks.begin(), ORDER{"extra-ask", TYPE::GTC, asks.front().price,
                                       1, DIRECTION::Ask});
    }

    ORDER_BOOK ask{DIRECTION::Ask, {}};
    ORDER_BOOK bid{DIRECTION::Bid, {}};
    for (auto _ : state) {
        state.PauseTiming();
        for (const auto& order : asks) {
            submit(order, ask, bid);
        }
        state.ResumeTiming();

        for (const auto& order : bids) {
            submit(order, ask, bid);
        }

        state.PauseTiming();
        // 新增的检验逻辑
        const bool expected_ask = extra_liquidity
            ? ask.price_level.size() == 1 &&
                  ask.price_level.front()->order_list.size() == 1 &&
                  ask.price_level.front()->order_list.front()->quantity == 1
            : ask.price_level.empty();
        const bool matched = expected_ask && bid.price_level.empty();
        clear_book(ask);
        clear_book(bid);
        if (!matched) {
            state.SkipWithError("Unexpected resting liquidity after the matching batch");
            return;
        }
        state.ResumeTiming();
    }
    report(state, bids.size());
}
//订单簿为空时，IOC 和 FOK 买单的处理速度。这里“无流动性”具体指卖方簿里没有任何可供成交的订单
void BM_NoLiquidity(benchmark::State& state, TYPE type) {
    std::mt19937 rng{SEED};//主要用来测试FOK和IOC逻辑是否正确
    const auto orders = make_general_orders(price_groups, orders_per_group,
                                            DIRECTION::Bid, type, "no-liquidity", rng);
    ORDER_BOOK ask{DIRECTION::Ask, {}};
    ORDER_BOOK bid{DIRECTION::Bid, {}};
    for (auto _ : state) {
        for (const auto& order : orders) {
            submit(order, ask, bid);
        }
        state.PauseTiming();
        if (!ask.price_level.empty() || !bid.price_level.empty()) {
            clear_book(ask);
            clear_book(bid);
            state.SkipWithError("Expected no resting orders without liquidity");
            return;
        }
        state.ResumeTiming();
    }
    report(state, orders.size());
}
//撤单
void BM_Cancel(benchmark::State& state) {
    std::mt19937 rng{SEED};
    auto orders = make_ask_orders(price_groups, orders_per_group, rng);
    ORDER_BOOK ask{DIRECTION::Ask, {}};
    ORDER_BOOK bid{DIRECTION::Bid, {}};

    for (auto _ : state) {
        state.PauseTiming();
        for (const auto& order : orders) {
            submit(order, ask, bid);
        }
        state.ResumeTiming();

        for (auto& order : orders) {
            _cancel(order, ask, bid);
        }

        state.PauseTiming();
        if (!ask.price_level.empty() || !bid.price_level.empty()) {
            clear_book(ask);
            clear_book(bid);
            state.SkipWithError("Expected all seeded orders to be canceled");
            return;
        }
        state.ResumeTiming();
    }
    report(state, orders.size());
}

BENCHMARK(BM_CrossMatchFromScratch) //->UseRealTime() 告诉 Google Benchmark 用实际经过时间来衡量性能，也叫墙钟时间
    ->Iterations(batches_with_removals)->UseRealTime()->Repetitions(repetitions);
BENCHMARK(BM_PureSubmit)->UseRealTime()->Repetitions(repetitions);
BENCHMARK_CAPTURE(BM_FullMatch, GTC, TYPE::GTC, false)
    ->Iterations(batches_with_removals)->UseRealTime()->Repetitions(repetitions);
BENCHMARK_CAPTURE(BM_FullMatch, IOC, TYPE::IOC, false)
    ->Iterations(batches_with_removals)->UseRealTime()->Repetitions(repetitions);
BENCHMARK_CAPTURE(BM_FullMatch, FOK_ExactLiquidity, TYPE::FOK, false)
    ->Iterations(batches_with_removals)->UseRealTime()->Repetitions(repetitions);
BENCHMARK_CAPTURE(BM_FullMatch, FOK_ExtraLiquidity, TYPE::FOK, true)
    ->Iterations(batches_with_removals)->UseRealTime()->Repetitions(repetitions);
BENCHMARK_CAPTURE(BM_NoLiquidity, IOC, TYPE::IOC)->UseRealTime()->Repetitions(repetitions);
BENCHMARK_CAPTURE(BM_NoLiquidity, FOK, TYPE::FOK)->UseRealTime()->Repetitions(repetitions);
BENCHMARK(BM_Cancel)
    ->Iterations(batches_with_removals)->UseRealTime()->Repetitions(repetitions);

}  // namespace

#pragma once
#include <benchmark/benchmark.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>
#include "orderbook.h"
#include "struct.h"
#include "workloads.h"
#include <initializer_list>
#include <stdexcept>

// GPT Generation
#include <array>
#include <exception>
#include <future>
#include <memory>
#include "ThreadPool.hpp"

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

void clear_book(OrderBook& book) {
    for (const auto side : {DIRECTION::Ask, DIRECTION::Bid}) {
        const auto& levels = book.levels(side);

        while (!levels.empty()) {
            const OrderID id = levels.begin()->second.order_list.front().order_id;
            if (book.cancel(id) != CANCEL_RESULT::CANCEL_SUCCESS) {
                throw std::logic_error("Failed to clear order " + id);
            }
        }
    }
}
// 统计剩余的order数量
std::size_t resting_orders(const ORDER_BOOK& book) {
    std::size_t count = 0;
    for (const auto level : book.levels()) {
        count += level.second.order_list.size();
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

    OrderBook book;
    for (auto _ : state) {
        for (std::size_t i = 0; i < asks.size(); ++i) {
            book.submit(asks[i]);
            book.submit(bids[i]);
        }
        state.PauseTiming(); //这个清空操作不应该记时间
        clear_book(book);
        state.ResumeTiming();
    }
    report(state, asks.size() + bids.size());//优化报告内容，这个state结构体应该就是benchmark的大脑核心
}

void BM_PureSubmit(benchmark::State& state) {
    std::mt19937 rng{SEED};
    const auto orders = make_ask_orders(price_groups, orders_per_group, rng);
    OrderBook book;
    const ORDER_BOOK& ask = book.sub_book(DIRECTION::Ask);
    const ORDER_BOOK& bid = book.sub_book(DIRECTION::Bid);

    for (auto _ : state) {
        for (const auto& order : orders) {
            book.submit(order);
        }
        state.PauseTiming();//校验是不是所有submit都成功，有无没有挂上的
        const bool all_resting = resting_orders(ask) == orders.size() && bid.levels().empty();
        clear_book(book);
        if (!all_resting) {
            state.SkipWithError("Expected all GTC orders to rest on the ask book");
            return;
        }
        state.ResumeTiming();
    }
    report(state, orders.size());
}

// GPT Generation
struct FullMatchWorkload {
    std::vector<ORDER> asks;
    std::vector<ORDER> bids;
};

FullMatchWorkload make_full_match_workload(TYPE type) {
    std::mt19937 rng{SEED};
    FullMatchWorkload workload{make_ask_orders(price_groups, orders_per_group, rng), {}};
    // Bids consume the lowest ask first and preserve FIFO at each price.
    std::stable_sort(workload.asks.begin(), workload.asks.end(), [](const ORDER& left, const ORDER& right) {
        return left.price < right.price;
    });
    workload.bids.reserve(workload.asks.size());
    for (const auto& order : workload.asks) {
        workload.bids.push_back({"match-" + order.order_id, type, order.price,
                                 order.quantity, DIRECTION::Bid});
    }
    return workload;
}

void BM_FullMatch(benchmark::State& state, TYPE type, bool extra_liquidity) {
    auto [asks, bids] = make_full_match_workload(type);
    if (extra_liquidity) {
        asks.insert(asks.begin(), ORDER{"extra-ask", TYPE::GTC, asks.front().price,
                                       1, DIRECTION::Ask});
    }
    OrderBook book;
    const ORDER_BOOK& ask = book.sub_book(DIRECTION::Ask);
    const ORDER_BOOK& bid = book.sub_book(DIRECTION::Bid);
    for (auto _ : state) {
        state.PauseTiming();
        for (const auto& order : asks) {
            book.submit(order);
        }
        state.ResumeTiming();

        for (const auto& order : bids) {
            book.submit(order);
        }

        state.PauseTiming();
        // 新增的检验逻辑
        const bool expected_ask = extra_liquidity
            ? ask.levels().size() == 1 &&
                  ask.levels().begin()->second.order_list.size() == 1 &&
                  ask.levels().begin()->second.order_list.front().quantity == 1
            : ask.levels().empty();
        const bool matched = expected_ask && bid.levels().empty();
        clear_book(book);
        if (!matched) {
            state.SkipWithError("Unexpected resting liquidity after the matching batch");
            return;
        }
        state.ResumeTiming();
    }
    report(state, bids.size());
}

// GPT Generation
std::size_t submit_bids(OrderBook& book, const std::vector<ORDER>& bids) {
    std::size_t filled = 0;
    for (const auto& bid : bids) {
        if (book.submit(bid) == SUBMIT_RESULT::FULLY_MATCHED) {
            ++filled;
        }
    }
    return filled;
}

void BM_MultiBookFokExact(benchmark::State& state) {
    constexpr std::size_t book_count = 4;
    const auto workload = make_full_match_workload(TYPE::FOK);
    const auto& bids = workload.bids;
    std::array<OrderBook, book_count> books;
    // Destroy the pool before the books and orders it may still be using.
    std::unique_ptr<ThreadPool> pool;

    try {
        if (const auto workers = state.range(0); workers > 0) {
            pool = std::make_unique<ThreadPool>(static_cast<int>(workers));
        }

        for (auto _ : state) {
            state.PauseTiming();
            for (auto& book : books) {
                for (const auto& ask : workload.asks) {
                    book.submit(ask);
                }
            }
            state.ResumeTiming();

            std::array<std::size_t, book_count> filled{};
            if (pool) {
                std::array<std::future<std::size_t>, book_count> pending;
                for (std::size_t i = 0; i < book_count; ++i) {
                    pending[i] = pool->enques([i, &books, &bids] {
                        return submit_bids(books[i], bids);
                    });
                }
                for (std::size_t i = 0; i < book_count; ++i) {
                    filled[i] = pending[i].get();
                }
            } else {
                for (std::size_t i = 0; i < book_count; ++i) {
                    filled[i] = submit_bids(books[i], bids);
                }
            }

            state.PauseTiming();
            for (std::size_t i = 0; i < book_count; ++i) {
                if (filled[i] != bids.size() || !books[i].levels(DIRECTION::Ask).empty() ||
                    !books[i].levels(DIRECTION::Bid).empty()) {
                    state.SkipWithError("Expected all FOK bids to fill and book " +
                                        std::to_string(i) + " to be empty");
                    return;
                }
            }
            state.ResumeTiming();
        }
    } catch (const std::exception& error) {
        state.SkipWithError(error.what());
        return;
    }

    report(state, book_count * bids.size());
}

//订单簿为空时，IOC 和 FOK 买单的处理速度。这里“无流动性”具体指卖方簿里没有任何可供成交的订单
void BM_NoLiquidity(benchmark::State& state, TYPE type) {
    std::mt19937 rng{SEED};//主要用来测试FOK和IOC逻辑是否正确
    const auto orders = make_general_orders(price_groups, orders_per_group,
                                            DIRECTION::Bid, type, "no-liquidity", rng);

    OrderBook book;
    const ORDER_BOOK& ask = book.sub_book(DIRECTION::Ask);
    const ORDER_BOOK& bid = book.sub_book(DIRECTION::Bid);
    for (auto _ : state) {
        for (const auto& order : orders) {
            book.submit(order);
        }
        state.PauseTiming();
        if (!ask.levels().empty() || !bid.levels().empty()) {
            clear_book(book);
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
    OrderBook book;
    const ORDER_BOOK& ask = book.sub_book(DIRECTION::Ask);
    const ORDER_BOOK& bid = book.sub_book(DIRECTION::Bid);

    for (auto _ : state) {
        state.PauseTiming();
        for (const auto& order : orders) {
            book.submit(order);
        }
        state.ResumeTiming();

        for (auto& order : orders) {
            book.cancel(order.order_id);
        }

        state.PauseTiming();
        if (!ask.levels().empty() || !bid.levels().empty()) {
            clear_book(book);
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
// GPT Generation
BENCHMARK(BM_MultiBookFokExact)
    ->Arg(0)->Arg(1)->Arg(2)->Arg(4)
    ->Iterations(batches_with_removals)->UseRealTime()->Repetitions(repetitions);
BENCHMARK_CAPTURE(BM_NoLiquidity, IOC, TYPE::IOC)->UseRealTime()->Repetitions(repetitions);
BENCHMARK_CAPTURE(BM_NoLiquidity, FOK, TYPE::FOK)->UseRealTime()->Repetitions(repetitions);
BENCHMARK(BM_Cancel)
    ->Iterations(batches_with_removals)->UseRealTime()->Repetitions(repetitions);

}  // namespace

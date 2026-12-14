#ifndef CASE_DIR
#error "CASE_DIR not defined, please configure via CMake"
#endif

#include "loader.h"
#include "orderbook.h"

#include <filesystem>
#include <iostream>

int main() {
    OrderBook book;
    const auto path = std::filesystem::path(CASE_DIR) / "01_simple_match" / "test.csv";

    // Seed just the ask side. The lowest price has orders 13 and 76 in FIFO order.
    for (const auto& order : read_orders(path)) {
        if (order.direction == DIRECTION::Ask) {
            book.submit(order);
        }
    }

    const auto& asks = book.levels(DIRECTION::Ask);
    const auto& bids = book.levels(DIRECTION::Bid);
    if (asks.empty() || asks.begin()->first != 9995) {
        std::cerr << "Load: expected best ask at 9995\n";
        return 1;
    }
    const auto& orders = asks.begin()->second.order_list;
    if (orders.size() != 2 || orders.front().order_id != "13" || orders.front().quantity != 141 ||
        orders.back().order_id != "76" || orders.back().quantity != 235) {
        std::cerr << "Load: expected asks 13 (141) and 76 (235) in FIFO order\n";
        return 1;
    }

    const auto result = book.submit({"E2E-buy", TYPE::IOC, 9995, 100, DIRECTION::Bid});
    if (result != SUBMIT_RESULT::FULLY_MATCHED || asks.empty() || asks.begin()->first != 9995) {
        std::cerr << "Submit: expected the IOC to fill and its ask level to remain at 9995\n";
        return 1;
    }
    const auto& remaining = asks.begin()->second.order_list;
    if (remaining.size() != 2 || remaining.front().order_id != "13" || remaining.front().quantity != 41 ||
        remaining.back().order_id != "76" || remaining.back().quantity != 235 || !bids.empty()) {
        std::cerr << "Submit: expected asks 13 (41) and 76 (235), with no resting bid\n";
        return 1;
    }

    if (book.cancel("13") != CANCEL_RESULT::CANCEL_SUCCESS || asks.empty() ||
        asks.begin()->first != 9995) {
        std::cerr << "Cancel: expected to remove 13 and keep the ask level at 9995\n";
        return 1;
    }
    const auto& survivors = asks.begin()->second.order_list;
    if (survivors.size() != 1 || survivors.front().order_id != "76" ||
        survivors.front().quantity != 235 || !bids.empty()) {
        std::cerr << "Cancel: expected only ask 76 (235) at 9995, with no resting bid\n";
        return 1;
    }
    return 0;
}

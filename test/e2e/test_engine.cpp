#ifndef CASE_DIR
#error "CASE_DIR not defined, please configure via CMake"
#endif

#include "cancel.h"
#include "loader.h"
#include "submit.h"

#include <filesystem>
#include <iostream>

int main() {
    ORDER_BOOK ask;
    ORDER_BOOK bid;
    const auto path = std::filesystem::path(CASE_DIR) / "01_simple_match" / "test.csv";

    // 单独加载卖盘。CSV 中最低价 9995 有两笔单，按文件顺序为 13、76。
    load(path, ask, DIRECTION::Ask);
    bid.direction = DIRECTION::Bid;
    if (ask.price_level.empty() || ask.price_level.front()->price != 9995) {
        std::cerr << "Load: expected best ask at 9995\n";
        return 1;
    }
    const auto& orders = ask.price_level.front()->order_list;
    if (orders.size() != 2 || orders[0]->order_id != "13" || orders[0]->quantity != 141 ||
        orders[1]->order_id != "76" || orders[1]->quantity != 235) {
        std::cerr << "Load: expected asks 13 (141) and 76 (235) in FIFO order\n";
        return 1;
    }

    // IOC 买单成交 100 手后，第一笔余 41 手，第二笔与买盘保持原样。
    submit(ORDER{"E2E-buy", TYPE::IOC, 9995, 100, DIRECTION::Bid}, ask, bid);
    if (ask.price_level.empty() || ask.price_level.front()->price != 9995) {
        std::cerr << "Submit: expected partially filled ask level to remain at 9995\n";
        return 1;
    }
    const auto& remaining = ask.price_level.front()->order_list;
    if (remaining.size() != 2 ||
        remaining[0]->order_id != "13" || remaining[0]->quantity != 41 ||
        remaining[1]->order_id != "76" || remaining[1]->quantity != 235 ||
        !bid.price_level.empty()) {
        std::cerr << "Submit: expected asks 13 (41) and 76 (235), with no resting bid\n";
        return 1;
    }

    // 按现有接口撤掉部分成交的 13，档位中应只剩数量未变的 76。
    ORDER cancel_request = *remaining.front();
    _cancel(cancel_request, ask, bid);
    if (ask.price_level.empty() || ask.price_level.front()->price != 9995) {
        std::cerr << "Cancel: expected ask level 9995 to remain\n";
        return 1;
    }
    const auto& survivors = ask.price_level.front()->order_list;
    if (survivors.size() != 1 || survivors.front()->order_id != "76" ||
        survivors.front()->quantity != 235 || !bid.price_level.empty()) {
        std::cerr << "Cancel: expected only ask 76 (235) at 9995, with no resting bid\n";
        return 1;
    }
    return 0;
}

#include "loader.h"

#include <iostream>

int main() {
    ORDER_BOOK ask;
    ORDER_BOOK bid;
    load("../data/test.csv", ask, DIRECTION::Ask);
    load("../data/test.csv", bid, DIRECTION::Bid);

    // CSV 含一笔卖单和一笔买单。按方向加载后，各侧只应有一个档位。
    if (ask.direction != DIRECTION::Ask || bid.direction != DIRECTION::Bid ||
        ask.price_level.size() != 1 || bid.price_level.size() != 1) {
        std::cerr << "Expected one CSV price level per side\n";
        return 1;
    }
    const auto& ask_level = *ask.price_level.front();
    const auto& bid_level = *bid.price_level.front();

    // 小数价格应转成整数 tick，且另一方向的订单不会被读进本侧。
    if (ask_level.price != 10001 || bid_level.price != 10020 ||
        ask_level.order_list.size() != 1 || bid_level.order_list.size() != 1) {
        std::cerr << "Expected one ask at 10001 and one bid at 10020\n";
        return 1;
    }

    // ID 的前导零应保留，价格、数量和方向应与 CSV 对应。
    const auto& ask_order = *ask_level.order_list.front();
    const auto& bid_order = *bid_level.order_list.front();
    if (ask_order.order_id != "00000001" || ask_order.price != 10001 ||
        ask_order.quantity != 99 || ask_order.direction != DIRECTION::Ask) {
        std::cerr << "Unexpected fields for CSV ask 00000001\n";
        return 1;
    }
    if (bid_order.order_id != "00000007" || bid_order.price != 10020 ||
        bid_order.quantity != 120 || bid_order.direction != DIRECTION::Bid) {
        std::cerr << "Unexpected fields for CSV bid 00000007\n";
        return 1;
    }
    return 0;
}

#include "loader.h"

#include <iostream>

int main() {
    const auto orders = read_orders("../data/test.csv");
    if (orders.size() != 2) {
        std::cerr << "Expected two orders in CSV\n";
        return 1;
    }

    // CSV order, leading zeros, tick conversion, and direction are preserved.
    const auto& ask = orders.front();
    const auto& bid = orders.back();
    if (ask.order_id != "00000001" || ask.price != 10001 || ask.quantity != 99 ||
        ask.direction != DIRECTION::Ask || ask.type != TYPE::GTC) {
        std::cerr << "Unexpected fields for CSV ask 00000001\n";
        return 1;
    }
    if (bid.order_id != "00000007" || bid.price != 10020 || bid.quantity != 120 ||
        bid.direction != DIRECTION::Bid || bid.type != TYPE::GTC) {
        std::cerr << "Unexpected fields for CSV bid 00000007\n";
        return 1;
    }
    return 0;
}

#include "cancel.h"
#include "submit.h"

#include <iostream>

int main() {
    ORDER_BOOK ask{DIRECTION::Ask, {}};
    ORDER_BOOK bid{DIRECTION::Bid, {}};
    ORDER first{"A", TYPE::GTC, 10000, 3, DIRECTION::Ask};
    ORDER second{"B", TYPE::GTC, 10000, 5, DIRECTION::Ask};
    submit(first, ask, bid);
    submit(second, ask, bid);

    // 撤掉 A 后，该价格档仍在，档内只剩 B。
    _cancel(first, ask, bid);
    if (ask.price_level.size() != 1 || ask.price_level.front()->price != 10000) {
        std::cerr << "Expected one ask level at 10000 after cancelling A\n";
        return 1;
    }
    const auto& orders = ask.price_level.front()->order_list;
    if (orders.size() != 1 || orders.front()->order_id != "B" ||
        orders.front()->quantity != 5) {
        std::cerr << "Expected only B with quantity 5 after cancelling A\n";
        return 1;
    }

    // 撤掉最后一笔挂单后，空价格档应被移除，买盘仍为空。
    _cancel(second, ask, bid);
    if (!ask.price_level.empty() || !bid.price_level.empty()) {
        std::cerr << "Expected both sides to be empty after cancelling B\n";
        return 1;
    }
    return 0;
}

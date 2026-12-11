#include "submit.h"

#include <iostream>

int main() {
    ORDER_BOOK ask{DIRECTION::Ask, {}};
    ORDER_BOOK bid{DIRECTION::Bid, {}};
    submit(ORDER{"Ask-1", TYPE::GTC, 10000, 3, DIRECTION::Ask}, ask, bid);
    submit(ORDER{"Bid-1", TYPE::GTC, 10100, 5, DIRECTION::Bid}, ask, bid);

    // 买单吃掉卖单的全部 3 手，卖盘应清除这个空档。
    if (!ask.price_level.empty()) {
        std::cerr << "Expected the ask level to be fully consumed\n";
        return 1;
    }

    // 买单剩余 2 手应以自己的限价挂簿，先检查档位再读取订单。
    if (bid.price_level.size() != 1 || bid.price_level.front()->price != 10100) {
        std::cerr << "Expected one bid level at the original limit 10100\n";
        return 1;
    }
    const auto& orders = bid.price_level.front()->order_list;
    if (orders.size() != 1 || orders.front()->order_id != "Bid-1" ||
        orders.front()->quantity != 2 || orders.front()->type != TYPE::GTC) {
        std::cerr << "Expected only the GTC Bid-1 with quantity 2\n";
        return 1;
    }
    return 0;
}

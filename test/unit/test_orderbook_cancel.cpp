#include "orderbook.h"
#include <iostream>

int main() {
    OrderBook grand;
    
    ORDER first{"A", TYPE::GTC, 10000, 3, DIRECTION::Ask};
    ORDER second{"B", TYPE::GTC, 10000, 5, DIRECTION::Ask};
    grand.submit(first);
    grand.submit(second);
    // 撤掉 A 后，该价格档仍在，档内只剩 B。
    grand.cancel("A");
    if (grand.levels(DIRECTION::Ask).size() != 1 || grand.levels(DIRECTION::Ask).begin()->first != 10000) {
        std::cerr << "Expected one ask level at 10000 after cancelling A\n";
        return 1;
    }
    const auto& orders = grand.levels(DIRECTION::Ask).begin()->second.order_list;
    if (orders.size() != 1 || orders.front().order_id != "B" ||
        orders.front().quantity != 5) {
        std::cerr << "Expected only B with quantity 5 after cancelling A\n";
        return 1;
    }

    // 撤掉最后一笔挂单后，空价格档应被移除，买盘仍为空。
    grand.cancel("B");
    
    if (!grand.levels(DIRECTION::Ask).empty()|| !grand.levels(DIRECTION::Bid).empty()) {
        std::cerr << "Expected both sides to be empty after cancelling B\n";
        return 1;
    }
    return 0;
}

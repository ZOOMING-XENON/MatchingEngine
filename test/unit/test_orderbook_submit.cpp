#include "orderbook.h"
#include <iostream>

int main() {
    OrderBook book;
    ORDER worse{"Worse", TYPE::GTC, 10100, 7, DIRECTION::Ask};
    book.submit(worse);
    book.submit(ORDER{"First", TYPE::GTC, 10000, 3, DIRECTION::Ask});
    book.submit(ORDER{"Second", TYPE::GTC, 10000, 5, DIRECTION::Ask});
    book.submit(ORDER{"Bid-1", TYPE::IOC, 10100, 4, DIRECTION::Bid});

    const auto& asks = book.levels(DIRECTION::Ask);
    const auto& bids = book.levels(DIRECTION::Bid);
    const auto best_ask = asks.begin();
    const auto worse_ask = asks.find(worse.price);

    // 价格优先。先挂的高价卖单虽然也能成交，但低价档有足够数量。
    if (asks.size() != 2 || best_ask->first != 10000 || worse_ask == asks.end()) {
        std::cerr << "Expected ask levels at 10000 and 10100\n";
        return 1;
    }
    const auto& worse_orders = worse_ask->second.order_list;
    if (worse_orders.size() != 1 || worse_orders.front().order_id != "Worse" ||
        worse_orders.front().quantity != 7) {
        std::cerr << "Expected the worse-priced ask to be untouched\n";
        return 1;
    }

    // 同价 FIFO。买单先吃完 First 的 3 手，再吃掉 Second 的 1 手。
    const auto& best_orders = best_ask->second.order_list;
    if (best_orders.size() != 1 || best_orders.front().order_id != "Second" ||
        best_orders.front().quantity != 4 || !bids.empty()) {
        std::cerr << "Expected only Second with quantity 4 at the best ask, and no bids\n";
        return 1;
    }

    // IOC 无可成交对手时应撤掉全部余量，不在买盘挂单。
    book.submit(ORDER{"Bid-2", TYPE::IOC, 9900, 2, DIRECTION::Bid});
    if (!bids.empty()) {
        std::cerr << "Expected the non-crossing IOC bid to leave no resting order\n";
        return 1;
    }
    return 0;
}

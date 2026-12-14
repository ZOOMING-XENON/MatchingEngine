#include "orderbook.h"

#include <iostream>
#include <type_traits>

static_assert(!std::is_copy_constructible_v<OrderBook>);
static_assert(!std::is_copy_assignable_v<OrderBook>);

namespace {

bool price_priority_and_fifo() {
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
        return false;
    }
    const auto& worse_orders = worse_ask->second.order_list;
    if (worse_orders.size() != 1 || worse_orders.front().order_id != "Worse" ||
        worse_orders.front().quantity != 7) {
        std::cerr << "Expected the worse-priced ask to be untouched\n";
        return false;
    }

    // 同价 FIFO。买单先吃完 First 的 3 手，再吃掉 Second 的 1 手。
    const auto& best_orders = best_ask->second.order_list;
    if (best_orders.size() != 1 || best_orders.front().order_id != "Second" ||
        best_orders.front().quantity != 4 || !bids.empty()) {
        std::cerr << "Expected only Second with quantity 4 at the best ask, and no bids\n";
        return false;
    }

    // IOC 无可成交对手时应撤掉全部余量，不在买盘挂单。
    book.submit(ORDER{"Bid-2", TYPE::IOC, 9900, 2, DIRECTION::Bid});
    if (!bids.empty()) {
        std::cerr << "Expected the non-crossing IOC bid to leave no resting order\n";
        return false;
    }
    return true;
}

bool gtc_remainder_rests_at_its_limit() {
    OrderBook book;
    book.submit({"Ask-1", TYPE::GTC, 10000, 3, DIRECTION::Ask});
    const auto result = book.submit({"Bid-1", TYPE::GTC, 10100, 5, DIRECTION::Bid});

    const auto& bids = book.levels(DIRECTION::Bid);
    if (result != SUBMIT_RESULT::PARTLY_MATCHED || !book.levels(DIRECTION::Ask).empty() ||
        bids.size() != 1 || bids.begin()->first != 10100) {
        std::cerr << "Expected the ask to fill and the GTC remainder to rest at 10100\n";
        return false;
    }
    const auto& level = bids.begin()->second;
    if (level.order_list.size() != 1 || level.order_list.front().order_id != "Bid-1" ||
        level.order_list.front().quantity != 2 || level.order_list.front().type != TYPE::GTC ||
        level.level_total_quantity != 2) {
        std::cerr << "Expected only the GTC Bid-1 with quantity 2\n";
        return false;
    }
    return true;
}

bool insufficient_fok_leaves_book_unchanged() {
    OrderBook book;
    book.submit({"Ask-1", TYPE::GTC, 10000, 3, DIRECTION::Ask});
    book.submit({"Ask-2", TYPE::GTC, 10000, 5, DIRECTION::Ask});
    const auto result = book.submit({"Bid-FOK", TYPE::FOK, 10100, 9, DIRECTION::Bid});

    const auto& asks = book.levels(DIRECTION::Ask);
    if (result != SUBMIT_RESULT::NOT_MATCHED || !book.levels(DIRECTION::Bid).empty() ||
        asks.size() != 1 || asks.begin()->first != 10000) {
        std::cerr << "Expected an unfilled FOK to preserve the ask level and leave no bid\n";
        return false;
    }
    const auto& level = asks.begin()->second;
    const auto& orders = level.order_list;
    if (orders.size() != 2 || level.level_total_quantity != 8 ||
        orders.front().order_id != "Ask-1" || orders.front().quantity != 3 ||
        orders.front().type != TYPE::GTC || orders.back().order_id != "Ask-2" ||
        orders.back().quantity != 5 || orders.back().type != TYPE::GTC) {
        std::cerr << "Expected both asks to retain their quantities and FIFO order\n";
        return false;
    }
    return true;
}

bool duplicate_id_is_rejected_before_matching() {
    OrderBook book;
    book.submit({"A", TYPE::GTC, 10000, 3, DIRECTION::Ask});
    const auto result = book.submit({"A", TYPE::GTC, 10100, 1, DIRECTION::Bid});

    const auto& asks = book.levels(DIRECTION::Ask);
    const auto& bids = book.levels(DIRECTION::Bid);
    if (result != SUBMIT_RESULT::NOT_MATCHED || asks.size() != 1 || !bids.empty()) {
        std::cerr << "Expected an active ID to be rejected on either side of the book\n";
        return false;
    }
    const auto& orders = asks.begin()->second.order_list;
    if (orders.size() != 1 || orders.front().order_id != "A" || orders.front().quantity != 3 ||
        book.cancel("A") != CANCEL_RESULT::CANCEL_SUCCESS || !asks.empty()) {
        std::cerr << "Expected the original order to remain intact and cancellable\n";
        return false;
    }
    book.submit({"A", TYPE::GTC, 10100, 1, DIRECTION::Bid});
    if (bids.size() != 1 || book.cancel("A") != CANCEL_RESULT::CANCEL_SUCCESS || !bids.empty()) {
        std::cerr << "Expected a cancelled ID to be reusable\n";
        return false;
    }
    return true;
}

} // namespace

int main() {
    const bool passed = price_priority_and_fifo() && gtc_remainder_rests_at_its_limit() &&
                        insufficient_fok_leaves_book_unchanged() && duplicate_id_is_rejected_before_matching();
    return passed ? 0 : 1;
}

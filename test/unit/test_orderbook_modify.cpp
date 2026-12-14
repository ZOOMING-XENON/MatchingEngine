#include "orderbook.h"

#include <initializer_list>
#include <iostream>
#include <utility>

namespace {

bool expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << message << '\n';
    }
    return condition;
}

bool expect_only_level(const OrderBook& book, DIRECTION side, Price price,
                       std::initializer_list<std::pair<const char*, Quantity>> expected_orders) {
    const auto& levels = book.levels(side);
    const auto level_it = levels.find(price);
    if (levels.size() != 1 || level_it == levels.end()) {
        std::cerr << "Expected exactly one price level at " << price << '\n';
        return false;
    }

    const auto& level = level_it->second;
    if (level.order_list.size() != expected_orders.size()) {
        std::cerr << "Expected " << expected_orders.size() << " orders at " << price << '\n';
        return false;
    }

    Quantity expected_total = 0;
    auto order = level.order_list.begin();
    for (const auto& [id, quantity] : expected_orders) {
        if (order->order_id != id || order->quantity != quantity || order->price != price) {
            std::cerr << "Expected " << id << ' ' << price << " x " << quantity
                      << ", got " << order->order_id << ' ' << order->price
                      << " x " << order->quantity << '\n';
            return false;
        }
        expected_total += quantity;
        ++order;
    }

    if (level.level_total_quantity != expected_total) {
        std::cerr << "Expected level total " << expected_total
                  << ", got " << level.level_total_quantity << '\n';
        return false;
    }
    return true;
}

bool decrease_keeps_priority() {
    // A、B 依次挂在同一卖价。A 减到 3 手后应仍排在 B 前，总量为 8 手。
    // 再提交 1 手 IOC 买单，应先成交 A，留下 A 2 手、B 5 手。
    OrderBook book;
    book.submit({"A", TYPE::GTC, 10000, 5, DIRECTION::Ask});
    book.submit({"B", TYPE::GTC, 10000, 5, DIRECTION::Ask});
    if (!expect(book.modify("A", 10000, 3) == MODIFY_RESULT::STAY_ORDER,
                "Expected STAY_ORDER after decreasing A") ||
        !expect_only_level(book, DIRECTION::Ask, 10000, {{"A", 3}, {"B", 5}})) {
        return false;
    }

    book.submit({"Buy", TYPE::IOC, 10000, 1, DIRECTION::Bid});
    return expect_only_level(book, DIRECTION::Ask, 10000, {{"A", 2}, {"B", 5}});
}

bool increase_moves_to_tail() {
    // A、B 依次挂在同一买价。A 增到 8 手后应排到 B 后，总量为 13 手。
    // 再提交 1 手 IOC 卖单，应先成交 B。随后按 ID 撤 A，应只剩 B 4 手。
    OrderBook book;
    book.submit({"A", TYPE::GTC, 10000, 5, DIRECTION::Bid});
    book.submit({"B", TYPE::GTC, 10000, 5, DIRECTION::Bid});
    if (!expect(book.modify("A", 10000, 8) == MODIFY_RESULT::MOVE_TO_TAIL,
                "Expected MOVE_TO_TAIL after increasing A") ||
        !expect_only_level(book, DIRECTION::Bid, 10000, {{"B", 5}, {"A", 8}})) {
        return false;
    }

    book.submit({"Sell", TYPE::IOC, 10000, 1, DIRECTION::Ask});
    return expect_only_level(book, DIRECTION::Bid, 10000, {{"B", 4}, {"A", 8}}) &&
           expect(book.cancel("A") == CANCEL_RESULT::CANCEL_SUCCESS,
                  "Expected A to remain cancellable after moving to the tail") &&
           expect_only_level(book, DIRECTION::Bid, 10000, {{"B", 4}});
}

bool zero_quantity_cancels() {
    // 数量改为 0 时应撤单，即使请求也带了新价格。撤掉 A 后只剩 B。
    // 再撤掉最后一笔 B，卖价档应消失，两笔订单都应无法再按 ID 修改。
    OrderBook book;
    book.submit({"A", TYPE::GTC, 10000, 3, DIRECTION::Ask});
    book.submit({"B", TYPE::GTC, 10000, 5, DIRECTION::Ask});
    return expect(book.modify("A", 10100, 0) == MODIFY_RESULT::CANCEL,
                  "Expected changing A to zero to cancel it") &&
           expect_only_level(book, DIRECTION::Ask, 10000, {{"B", 5}}) &&
           expect(book.modify("B", 10000, 0) == MODIFY_RESULT::CANCEL,
                  "Expected changing B to zero to cancel it") &&
           expect(book.levels(DIRECTION::Ask).empty(), "Expected the empty ask level to be removed") &&
           expect(book.modify("A", 10000, 1) == MODIFY_RESULT::NOT_FIND,
                  "Expected cancelled A to be absent from the index") &&
           expect(book.modify("B", 10000, 1) == MODIFY_RESULT::NOT_FIND,
                  "Expected cancelled B to be absent from the index");
}

bool price_change_joins_new_level() {
    // 把 A 从 10200 改到 B 所在的 10100，数量不变。旧档应删除，A 应排在 B 后。
    OrderBook book;
    book.submit({"A", TYPE::GTC, 10200, 2, DIRECTION::Ask});
    book.submit({"B", TYPE::GTC, 10100, 3, DIRECTION::Ask});
    return expect(book.modify("A", 10100, 2) == MODIFY_RESULT::SUBMIT_AGAIN,
                  "Expected a price change to resubmit A") &&
           expect_only_level(book, DIRECTION::Ask, 10100, {{"B", 3}, {"A", 2}});
}

bool price_and_quantity_change_partially_matches() {
    // 把卖单 A 从 10200 × 5 改成 10000 × 4，应吃完 10100 × 2 的 B。
    // A 的余量应在新价挂 2 手，旧价档和 B 的索引应删除，A 应仍能按 ID 撤单。
    OrderBook book;
    book.submit({"A", TYPE::GTC, 10200, 5, DIRECTION::Ask});
    book.submit({"B", TYPE::GTC, 10100, 2, DIRECTION::Bid});
    return expect(book.modify("A", 10000, 4) == MODIFY_RESULT::SUBMIT_AGAIN,
                  "Expected changing both price and quantity to resubmit A") &&
           expect_only_level(book, DIRECTION::Ask, 10000, {{"A", 2}}) &&
           expect(book.levels(DIRECTION::Bid).empty(), "Expected B to be fully matched") &&
           expect(book.modify("B", 10100, 1) == MODIFY_RESULT::NOT_FIND,
                  "Expected filled maker B to be absent from the index") &&
           expect(book.cancel("A") == CANCEL_RESULT::CANCEL_SUCCESS,
                  "Expected the remainder of A to be cancellable at the new price") &&
           expect(book.levels(DIRECTION::Ask).empty(), "Expected the new ask level to be removed");
}

bool price_change_fully_matches() {
    // 将 A 降到与 B 相同的价格，两单各 2 手，应全部成交。
    // 成交后买卖两侧都应为空，按任一 ID 改单都应返回 NOT_FIND。
    OrderBook book;
    book.submit({"A", TYPE::GTC, 10200, 2, DIRECTION::Ask});
    book.submit({"B", TYPE::GTC, 10100, 2, DIRECTION::Bid});
    return expect(book.modify("A", 10100, 2) == MODIFY_RESULT::SUBMIT_AGAIN,
                  "Expected changing the price of A to trigger matching") &&
           expect(book.levels(DIRECTION::Ask).empty() && book.levels(DIRECTION::Bid).empty(),
                  "Expected an empty book after both orders fully match") &&
           expect(book.modify("A", 10100, 1) == MODIFY_RESULT::NOT_FIND,
                  "Expected filled taker A to be absent from the index") &&
           expect(book.modify("B", 10100, 1) == MODIFY_RESULT::NOT_FIND,
                  "Expected filled maker B to be absent from the index");
}

bool rejected_or_unchanged_requests_preserve_orders() {
    // 不存在的 ID 应返回 NOT_FIND，单独的负价格或负数量各应返回 NOT_ALLOWED。
    // 同价同量应返回 UNCHANGED，盘口仍应为原顺序 A、B，总量 8 手。
    OrderBook book;
    book.submit({"A", TYPE::GTC, 10000, 3, DIRECTION::Ask});
    book.submit({"B", TYPE::GTC, 10000, 5, DIRECTION::Ask});
    return expect(book.modify("missing", 10000, 1) == MODIFY_RESULT::NOT_FIND,
                  "Expected NOT_FIND for an unknown order ID") &&
           expect(book.modify("A", -1, 3) == MODIFY_RESULT::NOT_ALLOWED,
                  "Expected NOT_ALLOWED for a negative price") &&
           expect(book.modify("A", 10000, -1) == MODIFY_RESULT::NOT_ALLOWED,
                  "Expected NOT_ALLOWED for a negative quantity") &&
           expect(book.modify("A", 10000, 3) == MODIFY_RESULT::UNCHANGED,
                  "Expected UNCHANGED for the same price and quantity") &&
           expect_only_level(book, DIRECTION::Ask, 10000, {{"A", 3}, {"B", 5}});
}

} // namespace

int main() {
    const std::pair<const char*, bool (*)()> cases[] = {
        {"decrease keeps priority", decrease_keeps_priority},
        {"increase moves to tail", increase_moves_to_tail},
        {"zero quantity cancels", zero_quantity_cancels},
        {"price change joins new level", price_change_joins_new_level},
        {"price and quantity change partially matches", price_and_quantity_change_partially_matches},
        {"price change fully matches", price_change_fully_matches},
        {"rejected or unchanged requests preserve orders", rejected_or_unchanged_requests_preserve_orders},
    };

    int result = 0;
    for (const auto& [name, run] : cases) {
        if (!run()) {
            std::cerr << "FAILED: " << name << '\n';
            result = 1;
        }
    }
    return result;
}

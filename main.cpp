#include "loader.h"
#include "orderbook.h"

#include <exception>
#include <iostream>

int main() {
    try {
        OrderBook book;
        for (const auto& order : read_orders("data/test.csv")) {
            book.submit(order);
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}

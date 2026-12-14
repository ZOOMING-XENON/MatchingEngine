#include "loader.h"

#include <cmath>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

ORDER parse_order(const std::string& line) {
    std::istringstream fields(line);
    std::string id, price_text, quantity_text, side;
    if (!std::getline(fields, id, ',') || !std::getline(fields, price_text, ',') ||
        !std::getline(fields, quantity_text, ',') || !std::getline(fields, side) ||
        id.empty() || (side != "Ask" && side != "Bid")) {
        throw std::invalid_argument("expected OrderId,Price,Quantity,Direction");
    }

    std::size_t price_end = 0;
    const auto ticks = std::round(std::stold(price_text, &price_end) * 100);
    const auto price_limit = std::ldexp(1.0L, std::numeric_limits<Price>::digits);
    if (price_end != price_text.size() || !std::isfinite(ticks) ||
        ticks < -price_limit || ticks >= price_limit) {
        throw std::invalid_argument("invalid price");
    }

    std::size_t quantity_end = 0;
    const auto quantity = std::stoll(quantity_text, &quantity_end);
    if (quantity_end != quantity_text.size()) {
        throw std::invalid_argument("invalid quantity");
    }

    return {id, TYPE::GTC, static_cast<Price>(ticks), quantity,
            side == "Ask" ? DIRECTION::Ask : DIRECTION::Bid};
}

} // namespace

std::vector<ORDER> read_orders(const std::filesystem::path& file_path) {
    std::ifstream file(file_path);
    if (!file) {
        throw std::runtime_error("cannot open " + file_path.string());
    }

    std::vector<ORDER> orders;
    std::string line;
    std::getline(file, line); // Header
    std::size_t line_number = 1;
    while (std::getline(file, line)) {
        ++line_number;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) {
            continue;
        }
        try {
            orders.push_back(parse_order(line));
        } catch (const std::logic_error& error) {
            throw std::runtime_error(file_path.string() + ":" + std::to_string(line_number) +
                                     ": " + error.what());
        }
    }
    if (file.bad()) {
        throw std::runtime_error("cannot read " + file_path.string());
    }
    return orders;
}

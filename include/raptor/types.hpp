#pragma once

#include <cstdint>
#include <ostream>
#include <string>

namespace raptor {

using OrderId = std::uint64_t;
using Price = std::int64_t;      // Store prices as integer ticks/cents.
using Quantity = std::int64_t;
using Timestamp = std::uint64_t;

enum class Side {
    Buy,
    Sell
};

inline std::string to_string(Side side) {
    return side == Side::Buy ? "BUY" : "SELL";
}

inline std::ostream& operator<<(std::ostream& os, Side side) {
    os << to_string(side);
    return os;
}

inline Side parse_side(const std::string& value) {
    if (value == "BUY" || value == "B" || value == "buy" || value == "b") {
        return Side::Buy;
    }
    if (value == "SELL" || value == "S" || value == "sell" || value == "s") {
        return Side::Sell;
    }
    throw std::invalid_argument("invalid side: " + value);
}

} // namespace raptor

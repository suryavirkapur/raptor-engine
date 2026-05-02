#pragma once

#include <cstdint>
#include <ostream>
#include <stdexcept>
#include <string>

namespace raptor {

using std::int64_t;
using std::invalid_argument;
using std::ostream;
using std::string;
using std::uint64_t;

using OrderId = uint64_t;
using Price = int64_t; // Store prices as integer ticks/cents.
using Quantity = int64_t;
using Timestamp = uint64_t;

enum class Side { Buy, Sell };

inline string to_string(Side side) {
  return side == Side::Buy ? "BUY" : "SELL";
}

inline ostream &operator<<(ostream &os, Side side) {
  os << to_string(side);
  return os;
}

inline Side parse_side(const string &value) {
  if (value == "BUY" || value == "B" || value == "buy" || value == "b") {
    return Side::Buy;
  }
  if (value == "SELL" || value == "S" || value == "sell" || value == "s") {
    return Side::Sell;
  }
  throw invalid_argument("invalid side: " + value);
}

} // namespace raptor

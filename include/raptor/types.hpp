#pragma once

#include <cstdint>
#include <ostream>
#include <string>

namespace raptor {

using OrderId = std::uint64_t;
using Price = std::int64_t; // Store prices as integer ticks/cents.
using Quantity = std::int64_t;
using Timestamp = std::uint64_t;

enum class Side { Buy, Sell };

enum class OrderType { Limit, Market };

enum class TimeInForce { GTC, IOC, FOK };

inline std::string to_string(Side side) {
  return side == Side::Buy ? "BUY" : "SELL";
}

inline std::string to_string(OrderType type) {
  return type == OrderType::Limit ? "LIMIT" : "MARKET";
}

inline std::string to_string(TimeInForce tif) {
  switch (tif) {
  case TimeInForce::GTC:
    return "GTC";
  case TimeInForce::IOC:
    return "IOC";
  case TimeInForce::FOK:
    return "FOK";
  }
  return "UNKNOWN";
}

inline std::ostream &operator<<(std::ostream &os, Side side) {
  os << to_string(side);
  return os;
}

inline std::ostream &operator<<(std::ostream &os, OrderType type) {
  os << to_string(type);
  return os;
}

inline std::ostream &operator<<(std::ostream &os, TimeInForce tif) {
  os << to_string(tif);
  return os;
}

inline Side parse_side(const std::string &value) {
  if (value == "BUY" || value == "B" || value == "buy" || value == "b") {
    return Side::Buy;
  }
  if (value == "SELL" || value == "S" || value == "sell" || value == "s") {
    return Side::Sell;
  }
  throw std::invalid_argument("invalid side: " + value);
}

inline OrderType parse_order_type(const std::string &value) {
  if (value == "LIMIT" || value == "L" || value == "limit" || value == "l") {
    return OrderType::Limit;
  }
  if (value == "MARKET" || value == "MKT" || value == "market" ||
      value == "m") {
    return OrderType::Market;
  }
  throw std::invalid_argument("invalid order type: " + value);
}

inline TimeInForce parse_time_in_force(const std::string &value) {
  if (value == "GTC" || value == "gtc" || value == "0") {
    return TimeInForce::GTC;
  }
  if (value == "IOC" || value == "ioc") {
    return TimeInForce::IOC;
  }
  if (value == "FOK" || value == "fok") {
    return TimeInForce::FOK;
  }
  throw std::invalid_argument("invalid time-in-force: " + value);
}

} // namespace raptor

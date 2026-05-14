#pragma once

#include "raptor/types.hpp"

namespace raptor {

struct Order {
  OrderId id{};
  Side side{Side::Buy};
  OrderType order_type{OrderType::Limit};
  Price price{};
  Quantity quantity{};
  Timestamp timestamp{};
  TimeInForce time_in_force{TimeInForce::GTC};
};

} // namespace raptor

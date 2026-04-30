#pragma once

#include "raptor/types.hpp"

namespace raptor {

struct Trade {
    OrderId taker_order_id{};
    OrderId maker_order_id{};
    Price price{};
    Quantity quantity{};
};

} // namespace raptor

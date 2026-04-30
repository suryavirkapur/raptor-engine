#pragma once

#include "raptor/types.hpp"

namespace raptor {

struct Order {
    OrderId id{};
    Side side{Side::Buy};
    Price price{};
    Quantity quantity{};
    Timestamp timestamp{};
};

} // namespace raptor

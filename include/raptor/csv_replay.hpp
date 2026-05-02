#pragma once

#include "raptor/order_book.hpp"

#include <istream>
#include <ostream>

namespace raptor {

// Replays a tiny CSV command format:
//   ADD,id,BUY,price,quantity
//   ADD,id,SELL,price,quantity
//   CANCEL,id
//   MODIFY,id,new_quantity
void replay_csv(std::istream &input, OrderBook &book, std::ostream &output);

} // namespace raptor

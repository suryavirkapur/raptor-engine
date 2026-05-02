#pragma once

#include "raptor/order_book.hpp"

#include <istream>
#include <ostream>

namespace raptor {

using std::istream;
using std::ostream;

// Replays a tiny CSV command format:
//   ADD,id,BUY,price,quantity
//   ADD,id,SELL,price,quantity
//   CANCEL,id
//   MODIFY,id,new_quantity
void replay_csv(istream &input, OrderBook &book, ostream &output);

} // namespace raptor

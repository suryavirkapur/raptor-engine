#include "raptor/order_book.hpp"

#include <cassert>
#include <iostream>

using std::cout;

using namespace raptor;

void test_posts_non_crossing_orders() {
  OrderBook book;
  auto trades = book.add_limit_order(Order{1, Side::Buy, 100, 10, 0});

  assert(trades.empty());
  assert(book.order_count() == 1);
  assert(book.best_bid().has_value());
  assert(book.best_bid().value() == 100);
  assert(!book.best_ask().has_value());
}

void test_crossing_order_trades_at_resting_price() {
  OrderBook book;
  (void)book.add_limit_order(Order{1, Side::Sell, 99, 5, 0});
  auto trades = book.add_limit_order(Order{2, Side::Buy, 100, 5, 0});

  assert(trades.size() == 1);
  assert(trades[0].taker_order_id == 2);
  assert(trades[0].maker_order_id == 1);
  assert(trades[0].price == 99);
  assert(trades[0].quantity == 5);
  assert(book.order_count() == 0);
}

void test_partial_fill_posts_remainder() {
  OrderBook book;
  (void)book.add_limit_order(Order{1, Side::Sell, 99, 5, 0});
  auto trades = book.add_limit_order(Order{2, Side::Buy, 100, 8, 0});

  assert(trades.size() == 1);
  assert(trades[0].quantity == 5);
  assert(book.order_count() == 1);
  assert(book.contains(2));
  assert(book.best_bid().value() == 100);
}

void test_fifo_priority_at_same_price() {
  OrderBook book;
  (void)book.add_limit_order(Order{1, Side::Sell, 100, 5, 0});
  (void)book.add_limit_order(Order{2, Side::Sell, 100, 5, 0});

  auto trades = book.add_limit_order(Order{3, Side::Buy, 100, 8, 0});

  assert(trades.size() == 2);
  assert(trades[0].maker_order_id == 1);
  assert(trades[0].quantity == 5);
  assert(trades[1].maker_order_id == 2);
  assert(trades[1].quantity == 3);
  assert(book.contains(2));
  assert(!book.contains(1));
}

void test_cancel_order() {
  OrderBook book;
  (void)book.add_limit_order(Order{1, Side::Buy, 100, 10, 0});

  assert(book.cancel_order(1));
  assert(!book.cancel_order(1));
  assert(book.order_count() == 0);
  assert(!book.best_bid().has_value());
}

void test_multi_level_cross() {
  OrderBook book;

  // Post two sell orders at different price levels.
  (void)book.add_limit_order(Order{1, Side::Sell, 100, 5, 0});
  (void)book.add_limit_order(Order{2, Side::Sell, 101, 5, 0});

  assert(book.order_count() == 2);
  assert(book.best_ask().has_value());
  assert(book.best_ask().value() == 100);

  // Buy at 102 crosses both resting sell levels.
  auto trades = book.add_limit_order(Order{3, Side::Buy, 102, 10, 0});

  assert(trades.size() == 2);
  assert(trades[0].taker_order_id == 3);
  assert(trades[0].maker_order_id == 1);
  assert(trades[0].price == 100);
  assert(trades[0].quantity == 5);
  assert(trades[1].taker_order_id == 3);
  assert(trades[1].maker_order_id == 2);
  assert(trades[1].price == 101);
  assert(trades[1].quantity == 5);

  // Both asks fully filled, book should be empty.
  assert(book.order_count() == 0);
  assert(!book.best_ask().has_value());
}

void test_modify_order_quantity() {
  OrderBook book;
  (void)book.add_limit_order(Order{1, Side::Buy, 100, 10, 0});

  assert(book.modify_order(1, 3));
  auto trades = book.add_limit_order(Order{2, Side::Sell, 100, 10, 0});

  assert(trades.size() == 1);
  assert(trades[0].quantity == 3);
  assert(book.contains(2));
  assert(!book.contains(1));
}

int main() {
  test_posts_non_crossing_orders();
  test_crossing_order_trades_at_resting_price();
  test_partial_fill_posts_remainder();
  test_fifo_priority_at_same_price();
  test_cancel_order();
  test_multi_level_cross();
  test_modify_order_quantity();

  cout << "All Raptor Engine tests passed.\n";
  return 0;
}

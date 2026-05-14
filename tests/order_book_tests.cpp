#include "raptor/order_book.hpp"

#include <cassert>
#include <iostream>
#include <stdexcept>

using namespace raptor;

// --- Existing limit-order tests (unchanged) ---

void test_posts_non_crossing_orders() {
  OrderBook book;
  auto trades = book.add_limit_order(
      Order{1, Side::Buy, OrderType::Limit, 100, 10, 0, TimeInForce::GTC});

  assert(trades.empty());
  assert(book.order_count() == 1);
  assert(book.best_bid().has_value());
  assert(book.best_bid().value() == 100);
  assert(!book.best_ask().has_value());
}

void test_crossing_order_trades_at_resting_price() {
  OrderBook book;
  (void)book.add_limit_order(
      Order{1, Side::Sell, OrderType::Limit, 99, 5, 0, TimeInForce::GTC});
  auto trades = book.add_limit_order(
      Order{2, Side::Buy, OrderType::Limit, 100, 5, 0, TimeInForce::GTC});

  assert(trades.size() == 1);
  assert(trades[0].taker_order_id == 2);
  assert(trades[0].maker_order_id == 1);
  assert(trades[0].price == 99);
  assert(trades[0].quantity == 5);
  assert(book.order_count() == 0);
}

void test_partial_fill_posts_remainder() {
  OrderBook book;
  (void)book.add_limit_order(
      Order{1, Side::Sell, OrderType::Limit, 99, 5, 0, TimeInForce::GTC});
  auto trades = book.add_limit_order(
      Order{2, Side::Buy, OrderType::Limit, 100, 8, 0, TimeInForce::GTC});

  assert(trades.size() == 1);
  assert(trades[0].quantity == 5);
  assert(book.order_count() == 1);
  assert(book.contains(2));
  assert(book.best_bid().value() == 100);
}

void test_fifo_priority_at_same_price() {
  OrderBook book;
  (void)book.add_limit_order(
      Order{1, Side::Sell, OrderType::Limit, 100, 5, 0, TimeInForce::GTC});
  (void)book.add_limit_order(
      Order{2, Side::Sell, OrderType::Limit, 100, 5, 0, TimeInForce::GTC});

  auto trades = book.add_limit_order(
      Order{3, Side::Buy, OrderType::Limit, 100, 8, 0, TimeInForce::GTC});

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
  (void)book.add_limit_order(
      Order{1, Side::Buy, OrderType::Limit, 100, 10, 0, TimeInForce::GTC});

  assert(book.cancel_order(1));
  assert(!book.cancel_order(1));
  assert(book.order_count() == 0);
  assert(!book.best_bid().has_value());
}

void test_modify_order_quantity() {
  OrderBook book;
  (void)book.add_limit_order(
      Order{1, Side::Buy, OrderType::Limit, 100, 10, 0, TimeInForce::GTC});

  assert(book.modify_order(1, 3));
  auto trades = book.add_limit_order(
      Order{2, Side::Sell, OrderType::Limit, 100, 10, 0, TimeInForce::GTC});

  assert(trades.size() == 1);
  assert(trades[0].quantity == 3);
  assert(book.contains(2));
  assert(!book.contains(1));
}

// --- Market order tests ---

void test_market_order_executes_at_best_price() {
  OrderBook book;
  (void)book.add_limit_order(
      Order{1, Side::Sell, OrderType::Limit, 99, 5, 0, TimeInForce::GTC});

  auto trades = book.add_limit_order(
      Order{2, Side::Buy, OrderType::Market, 0, 5, 0, TimeInForce::GTC});

  assert(trades.size() == 1);
  assert(trades[0].taker_order_id == 2);
  assert(trades[0].maker_order_id == 1);
  assert(trades[0].price == 99);
  assert(trades[0].quantity == 5);
  assert(book.order_count() == 0);
}

void test_market_order_sweeps_multiple_levels() {
  OrderBook book;
  (void)book.add_limit_order(
      Order{1, Side::Sell, OrderType::Limit, 99, 3, 0, TimeInForce::GTC});
  (void)book.add_limit_order(
      Order{2, Side::Sell, OrderType::Limit, 100, 4, 0, TimeInForce::GTC});
  (void)book.add_limit_order(
      Order{3, Side::Sell, OrderType::Limit, 101, 5, 0, TimeInForce::GTC});

  auto trades = book.add_limit_order(
      Order{4, Side::Buy, OrderType::Market, 0, 10, 0, TimeInForce::GTC});

  // Should sweep through 99 (3), 100 (4), 101 (3 of 5).
  assert(trades.size() == 3);
  assert(trades[0].price == 99);
  assert(trades[0].quantity == 3);
  assert(trades[1].price == 100);
  assert(trades[1].quantity == 4);
  assert(trades[2].price == 101);
  assert(trades[2].quantity == 3);
  assert(book.order_count() == 1); // Remaining 2 @ 101
  assert(book.contains(3));
}

void test_market_order_on_empty_book_rejected() {
  OrderBook book;
  bool rejected = false;
  try {
    book.add_limit_order(
        Order{1, Side::Buy, OrderType::Market, 0, 10, 0, TimeInForce::GTC});
  } catch (const std::invalid_argument &e) {
    rejected = true;
  }
  assert(rejected);
  assert(book.order_count() == 0);
}

void test_market_sell_order_rejected_on_empty_bids() {
  OrderBook book;
  (void)book.add_limit_order(
      Order{1, Side::Sell, OrderType::Limit, 100, 5, 0, TimeInForce::GTC});

  // Market sell should be rejected — no bids.
  bool rejected = false;
  try {
    book.add_limit_order(
        Order{2, Side::Sell, OrderType::Market, 0, 10, 0, TimeInForce::GTC});
  } catch (const std::invalid_argument &e) {
    rejected = true;
  }
  assert(rejected);
}

void test_market_buy_only_rejected_when_asks_empty() {
  OrderBook book;
  (void)book.add_limit_order(
      Order{1, Side::Buy, OrderType::Limit, 100, 5, 0, TimeInForce::GTC});

  // Market buy on empty asks — must reject.
  bool rejected = false;
  try {
    book.add_limit_order(
        Order{2, Side::Buy, OrderType::Market, 0, 10, 0, TimeInForce::GTC});
  } catch (const std::invalid_argument &e) {
    rejected = true;
  }
  assert(rejected);
}

// --- IOC tests ---

void test_ioc_partial_fill_discards_remainder() {
  OrderBook book;
  (void)book.add_limit_order(
      Order{1, Side::Sell, OrderType::Limit, 99, 3, 0, TimeInForce::GTC});

  auto trades = book.add_limit_order(
      Order{2, Side::Buy, OrderType::Limit, 100, 10, 0, TimeInForce::IOC});

  // Fills 3, discards remaining 7. Does NOT post.
  assert(trades.size() == 1);
  assert(trades[0].quantity == 3);
  assert(book.order_count() == 0);
  assert(!book.contains(2));
}

void test_ioc_no_fill_no_post() {
  OrderBook book;
  (void)book.add_limit_order(
      Order{1, Side::Sell, OrderType::Limit, 105, 5, 0, TimeInForce::GTC});

  auto trades = book.add_limit_order(
      Order{2, Side::Buy, OrderType::Limit, 100, 10, 0, TimeInForce::IOC});

  // Price too low — no fill, no post.
  assert(trades.empty());
  assert(book.order_count() == 1);
  assert(!book.contains(2));
}

void test_ioc_full_fill_is_ok() {
  OrderBook book;
  (void)book.add_limit_order(
      Order{1, Side::Sell, OrderType::Limit, 99, 5, 0, TimeInForce::GTC});

  auto trades = book.add_limit_order(
      Order{2, Side::Buy, OrderType::Limit, 99, 3, 0, TimeInForce::IOC});

  assert(trades.size() == 1);
  assert(trades[0].quantity == 3);
  assert(book.order_count() == 1); // Maker still has 2
  assert(!book.contains(2));
}

void test_market_ioc_partial_fill_discards_remainder() {
  OrderBook book;
  (void)book.add_limit_order(
      Order{1, Side::Sell, OrderType::Limit, 100, 3, 0, TimeInForce::GTC});

  auto trades = book.add_limit_order(
      Order{2, Side::Buy, OrderType::Market, 0, 10, 0, TimeInForce::IOC});

  assert(trades.size() == 1);
  assert(trades[0].quantity == 3);
  assert(book.order_count() == 0);
  assert(!book.contains(2));
}

// --- FOK tests ---

void test_fok_full_fill_executes() {
  OrderBook book;
  (void)book.add_limit_order(
      Order{1, Side::Sell, OrderType::Limit, 99, 5, 0, TimeInForce::GTC});

  auto trades = book.add_limit_order(
      Order{2, Side::Buy, OrderType::Limit, 100, 5, 0, TimeInForce::FOK});

  assert(trades.size() == 1);
  assert(trades[0].quantity == 5);
  assert(book.order_count() == 0);
  assert(!book.contains(2));
}

void test_fok_insufficient_qty_cancels() {
  OrderBook book;
  (void)book.add_limit_order(
      Order{1, Side::Sell, OrderType::Limit, 99, 5, 0, TimeInForce::GTC});

  auto trades = book.add_limit_order(
      Order{2, Side::Buy, OrderType::Limit, 100, 10, 0, TimeInForce::FOK});

  assert(trades.empty());
  assert(book.order_count() == 1); // Maker still intact
  assert(!book.contains(2));
}

void test_fok_multi_level_executes() {
  OrderBook book;
  (void)book.add_limit_order(
      Order{1, Side::Sell, OrderType::Limit, 99, 3, 0, TimeInForce::GTC});
  (void)book.add_limit_order(
      Order{2, Side::Sell, OrderType::Limit, 100, 4, 0, TimeInForce::GTC});

  auto trades = book.add_limit_order(
      Order{3, Side::Buy, OrderType::Limit, 100, 7, 0, TimeInForce::FOK});

  assert(trades.size() == 2);
  assert(trades[0].quantity == 3);
  assert(trades[1].quantity == 4);
  assert(book.order_count() == 0);
  assert(!book.contains(3));
}

void test_fok_multi_level_insufficient_cancels() {
  OrderBook book;
  (void)book.add_limit_order(
      Order{1, Side::Sell, OrderType::Limit, 99, 3, 0, TimeInForce::GTC});
  (void)book.add_limit_order(
      Order{2, Side::Sell, OrderType::Limit, 100, 4, 0, TimeInForce::GTC});

  auto trades = book.add_limit_order(
      Order{3, Side::Buy, OrderType::Limit, 100, 8, 0, TimeInForce::FOK});

  assert(trades.empty());
  assert(book.order_count() == 2); // Both makers intact
  assert(!book.contains(3));
}

void test_fok_beyond_limit_price_cancels() {
  OrderBook book;
  (void)book.add_limit_order(
      Order{1, Side::Sell, OrderType::Limit, 105, 10, 0, TimeInForce::GTC});

  // Limit buy @ 100 won't reach the 105 ask — total available at/below 100 is 0.
  auto trades = book.add_limit_order(
      Order{2, Side::Buy, OrderType::Limit, 100, 10, 0, TimeInForce::FOK});

  assert(trades.empty());
  assert(book.order_count() == 1);
  assert(!book.contains(2));
}

void test_market_fok_full_fill_executes() {
  OrderBook book;
  (void)book.add_limit_order(
      Order{1, Side::Sell, OrderType::Limit, 99, 3, 0, TimeInForce::GTC});
  (void)book.add_limit_order(
      Order{2, Side::Sell, OrderType::Limit, 100, 4, 0, TimeInForce::GTC});

  auto trades = book.add_limit_order(
      Order{3, Side::Buy, OrderType::Market, 0, 7, 0, TimeInForce::FOK});

  assert(trades.size() == 2);
  assert(trades[0].quantity == 3);
  assert(trades[1].quantity == 4);
  assert(book.order_count() == 0);
}

void test_market_fok_insufficient_cancels() {
  OrderBook book;
  (void)book.add_limit_order(
      Order{1, Side::Sell, OrderType::Limit, 99, 3, 0, TimeInForce::GTC});

  auto trades = book.add_limit_order(
      Order{2, Side::Buy, OrderType::Market, 0, 10, 0, TimeInForce::FOK});

  assert(trades.empty());
  assert(book.order_count() == 1);
  assert(!book.contains(2));
}

void test_market_fok_on_empty_book_rejected() {
  OrderBook book;
  bool rejected = false;
  try {
    book.add_limit_order(
        Order{1, Side::Buy, OrderType::Market, 0, 10, 0, TimeInForce::FOK});
  } catch (const std::invalid_argument &e) {
    rejected = true;
  }
  assert(rejected);
}

void test_limit_buy_defaults() {
  // Verify that default order type (Limit) and TIF (GTC) work correctly.
  Order order;
  order.id = 1;
  order.side = Side::Buy;
  order.order_type = OrderType::Limit;
  order.price = 100;
  order.quantity = 10;
  OrderBook book;
  auto trades = book.add_limit_order(order);

  assert(trades.empty());
  assert(book.order_count() == 1);
  assert(book.best_bid().value() == 100);
}

int main() {
  // Existing tests
  test_posts_non_crossing_orders();
  test_crossing_order_trades_at_resting_price();
  test_partial_fill_posts_remainder();
  test_fifo_priority_at_same_price();
  test_cancel_order();
  test_modify_order_quantity();

  // Market order tests
  test_market_order_executes_at_best_price();
  test_market_order_sweeps_multiple_levels();
  test_market_order_on_empty_book_rejected();
  test_market_sell_order_rejected_on_empty_bids();
  test_market_buy_only_rejected_when_asks_empty();

  // IOC tests
  test_ioc_partial_fill_discards_remainder();
  test_ioc_no_fill_no_post();
  test_ioc_full_fill_is_ok();
  test_market_ioc_partial_fill_discards_remainder();

  // FOK tests
  test_fok_full_fill_executes();
  test_fok_insufficient_qty_cancels();
  test_fok_multi_level_executes();
  test_fok_multi_level_insufficient_cancels();
  test_fok_beyond_limit_price_cancels();
  test_market_fok_full_fill_executes();
  test_market_fok_insufficient_cancels();
  test_market_fok_on_empty_book_rejected();

  // Backward compatibility
  test_limit_buy_defaults();

  std::cout << "All Raptor Engine tests passed.\n";
  return 0;
}

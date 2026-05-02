#include "raptor/order_book.hpp"

#include <chrono>
#include <iostream>

using std::cout;
using std::size_t;
using std::chrono::duration_cast;
using std::chrono::high_resolution_clock;
using std::chrono::milliseconds;

using namespace raptor;

int main() {
  constexpr size_t add_count = 1'000'000;
  constexpr size_t cancel_count = add_count / 2;
  constexpr size_t cross_count = 100'000;

  OrderBook book;
  book.reserve(add_count);

  const auto add_start = high_resolution_clock::now();
  for (size_t i = 1; i <= add_count; ++i) {
    const auto price = static_cast<Price>(10'000 - static_cast<int>(i % 100));
    (void)book.add_limit_order(
        Order{static_cast<OrderId>(i), Side::Buy, price, 1, 0});
  }
  const auto add_end = high_resolution_clock::now();

  const auto cancel_start = high_resolution_clock::now();
  for (size_t i = 1; i <= cancel_count; ++i) {
    (void)book.cancel_order(static_cast<OrderId>(i));
  }
  const auto cancel_end = high_resolution_clock::now();

  const auto cross_start = high_resolution_clock::now();
  size_t trades_seen = 0;
  for (size_t i = 0; i < cross_count; ++i) {
    auto trades = book.add_limit_order(
        Order{static_cast<OrderId>(add_count + i + 1), Side::Sell, 1, 1, 0});
    trades_seen += trades.size();
  }
  const auto cross_end = high_resolution_clock::now();

  const auto add_ms = duration_cast<milliseconds>(add_end - add_start).count();
  const auto cancel_ms =
      duration_cast<milliseconds>(cancel_end - cancel_start).count();
  const auto cross_ms =
      duration_cast<milliseconds>(cross_end - cross_start).count();

  cout << "Raptor Engine benchmark\n";
  cout << "Adds:    " << add_count << " orders in " << add_ms << " ms\n";
  cout << "Cancels: " << cancel_count << " orders in " << cancel_ms << " ms\n";
  cout << "Crosses: " << cross_count << " aggressive orders in " << cross_ms
       << " ms\n";
  cout << "Trades:  " << trades_seen << "\n";
  cout << "Active resting orders: " << book.order_count() << "\n";

  return 0;
}

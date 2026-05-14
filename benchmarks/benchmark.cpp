#include "raptor/order_book.hpp"

#include <chrono>
#include <iostream>

using namespace raptor;

int main() {
  constexpr std::size_t add_count = 1'000'000;
  constexpr std::size_t cancel_count = add_count / 2;
  constexpr std::size_t cross_count = 100'000;

  OrderBook book;
  book.reserve(add_count);

  const auto add_start = std::chrono::high_resolution_clock::now();
  for (std::size_t i = 1; i <= add_count; ++i) {
    const auto price = static_cast<Price>(10'000 - static_cast<int>(i % 100));
    (void)book.add_limit_order(
        Order{static_cast<OrderId>(i), Side::Buy, OrderType::Limit, price, 1, 0, TimeInForce::GTC});
  }
  const auto add_end = std::chrono::high_resolution_clock::now();

  const auto cancel_start = std::chrono::high_resolution_clock::now();
  for (std::size_t i = 1; i <= cancel_count; ++i) {
    (void)book.cancel_order(static_cast<OrderId>(i));
  }
  const auto cancel_end = std::chrono::high_resolution_clock::now();

  const auto cross_start = std::chrono::high_resolution_clock::now();
  std::size_t trades_seen = 0;
  for (std::size_t i = 0; i < cross_count; ++i) {
    auto trades = book.add_limit_order(
        Order{static_cast<OrderId>(add_count + i + 1), Side::Sell, OrderType::Limit, 1, 1, 0, TimeInForce::GTC});
    trades_seen += trades.size();
  }
  const auto cross_end = std::chrono::high_resolution_clock::now();

  const auto add_ms =
      std::chrono::duration_cast<std::chrono::milliseconds>(add_end - add_start)
          .count();
  const auto cancel_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                             cancel_end - cancel_start)
                             .count();
  const auto cross_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                            cross_end - cross_start)
                            .count();

  std::cout << "Raptor Engine benchmark\n";
  std::cout << "Adds:    " << add_count << " orders in " << add_ms << " ms\n";
  std::cout << "Cancels: " << cancel_count << " orders in " << cancel_ms
            << " ms\n";
  std::cout << "Crosses: " << cross_count << " aggressive orders in "
            << cross_ms << " ms\n";
  std::cout << "Trades:  " << trades_seen << "\n";
  std::cout << "Active resting orders: " << book.order_count() << "\n";

  return 0;
}

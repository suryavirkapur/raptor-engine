#include "raptor/csv_replay.hpp"
#include "raptor/order_book.hpp"

#include <fstream>
#include <iostream>

int main(int argc, char **argv) {
  using namespace raptor;

  OrderBook book;

  if (argc > 1) {
    std::ifstream input(argv[1]);
    if (!input) {
      std::cerr << "failed to open file: " << argv[1] << '\n';
      return 1;
    }
    replay_csv(input, book, std::cout);
    std::cout << book.snapshot() << '\n';
    return 0;
  }

  std::cout << "Raptor Engine demo\n\n";

  auto print_trades = [](const std::vector<Trade> &trades) {
    for (const auto &trade : trades) {
      std::cout << "TRADE taker=" << trade.taker_order_id
                << " maker=" << trade.maker_order_id
                << " qty=" << trade.quantity << " price=" << trade.price
                << '\n';
    }
  };

  // --- Limit orders (backward compatible) ---
  std::cout << "=== Limit orders ===\n";
  print_trades(book.add_limit_order(
      Order{1, Side::Buy, OrderType::Limit, 100, 10, 0, TimeInForce::GTC}));
  print_trades(book.add_limit_order(
      Order{2, Side::Buy, OrderType::Limit, 101, 5, 0, TimeInForce::GTC}));
  print_trades(book.add_limit_order(
      Order{3, Side::Sell, OrderType::Limit, 103, 7, 0, TimeInForce::GTC}));
  print_trades(book.add_limit_order(
      Order{4, Side::Sell, OrderType::Limit, 101, 8, 0, TimeInForce::GTC}));

  std::cout << '\n' << book.snapshot() << '\n';

  // --- IOC (immediate-or-cancel) ---
  std::cout << "=== IOC: buy 3 @ 103 (partial fill, remainder cancelled) ===\n";
  print_trades(book.add_limit_order(
      Order{5, Side::Buy, OrderType::Limit, 103, 3, 0, TimeInForce::IOC}));
  std::cout << "Order 5 posted? " << (book.contains(5) ? "yes" : "no") << "\n\n";

  // --- FOK (fill-or-kill) success ---
  std::cout << "=== FOK: buy 5 @ 103 (fills completely) ===\n";
  print_trades(book.add_limit_order(
      Order{6, Side::Buy, OrderType::Limit, 103, 5, 0, TimeInForce::FOK}));
  std::cout << "Order 6 posted? " << (book.contains(6) ? "yes" : "no") << "\n\n";

  // --- FOK failure (not enough qty at limit) ---
  std::cout << "=== FOK: buy 50 @ 103 (not enough qty, cancelled) ===\n";
  auto fok_fail = book.add_limit_order(
      Order{7, Side::Buy, OrderType::Limit, 103, 50, 0, TimeInForce::FOK});
  std::cout << "Trades: " << fok_fail.size() << '\n';
  std::cout << "Order 7 posted? " << (book.contains(7) ? "yes" : "no") << "\n\n";

  // --- Market order ---
  std::cout << "=== Market buy 6 ===\n";
  print_trades(book.add_limit_order(
      Order{8, Side::Buy, OrderType::Market, 0, 6, 0, TimeInForce::GTC}));

  std::cout << '\n' << book.snapshot() << '\n';

  // --- Market FOK ---
  std::cout << "=== Market FOK buy 3 (fills, 2 resting asks left) ===\n";
  print_trades(book.add_limit_order(
      Order{9, Side::Buy, OrderType::Market, 0, 3, 0, TimeInForce::FOK}));
  std::cout << "Order 9 posted? " << (book.contains(9) ? "yes" : "no") << "\n\n";

  std::cout << book.snapshot() << '\n';

  return 0;
}

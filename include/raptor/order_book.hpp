#pragma once

#include "raptor/order.hpp"
#include "raptor/trade.hpp"

#include <functional>
#include <list>
#include <map>
#include <optional>
#include <sstream>
#include <unordered_map>
#include <vector>

namespace raptor {

class OrderBook {
public:
  OrderBook() = default;

  // Useful for benchmarks where the approximate number of active orders is
  // known.
  void reserve(std::size_t n);

  // Adds a limit order. If it crosses the book, it executes immediately against
  // resting liquidity. Any remaining quantity is posted to the book.
  [[nodiscard]] std::vector<Trade> add_limit_order(Order order);

  // Cancels an active resting order in O(1) average time via order id lookup.
  [[nodiscard]] bool cancel_order(OrderId order_id);

  // Modifies resting quantity only. Price modification is intentionally modeled
  // as cancel + add.
  [[nodiscard]] bool modify_order(OrderId order_id, Quantity new_quantity);

  [[nodiscard]] std::optional<Price> best_bid() const;
  [[nodiscard]] std::optional<Price> best_ask() const;
  [[nodiscard]] std::size_t order_count() const;
  [[nodiscard]] bool contains(OrderId order_id) const;
  [[nodiscard]] std::string snapshot(std::size_t depth = 5) const;

  // Resets bids, asks, index, and sequence.
  void clear();

private:
  using OrderList = std::list<Order>;
  using BidBook = std::map<Price, OrderList, std::greater<Price>>;
  using AskBook = std::map<Price, OrderList, std::less<Price>>;

  struct OrderLocation {
    Side side{};
    Price price{};
    OrderList::iterator iterator{};
  };

  BidBook bids_;
  AskBook asks_;
  std::unordered_map<OrderId, OrderLocation> order_index_;
  Timestamp sequence_{0};

  [[nodiscard]] std::vector<Trade> match_buy(Order &incoming);
  [[nodiscard]] std::vector<Trade> match_sell(Order &incoming);
  void post_order(Order order);
};

} // namespace raptor

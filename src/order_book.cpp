#include "raptor/order_book.hpp"

#include <algorithm>
#include <iomanip>
#include <stdexcept>

namespace raptor {

void OrderBook::reserve(std::size_t n) {
    order_index_.reserve(n);
}

std::vector<Trade> OrderBook::add_limit_order(Order order) {
    if (order.id == 0) {
        throw std::invalid_argument("order id must be non-zero");
    }
    if (order.quantity <= 0) {
        throw std::invalid_argument("order quantity must be positive");
    }
    if (order.price <= 0) {
        throw std::invalid_argument("order price must be positive");
    }
    if (order_index_.find(order.id) != order_index_.end()) {
        throw std::invalid_argument("duplicate order id: " + std::to_string(order.id));
    }

    if (order.timestamp == 0) {
        order.timestamp = ++sequence_;
    }

    auto trades = order.side == Side::Buy ? match_buy(order) : match_sell(order);

    if (order.quantity > 0) {
        post_order(order);
    }

    return trades;
}

bool OrderBook::cancel_order(OrderId order_id) {
    const auto location_it = order_index_.find(order_id);
    if (location_it == order_index_.end()) {
        return false;
    }

    const auto location = location_it->second;
    if (location.side == Side::Buy) {
        auto level_it = bids_.find(location.price);
        if (level_it == bids_.end()) {
            return false;
        }
        level_it->second.erase(location.iterator);
        if (level_it->second.empty()) {
            bids_.erase(level_it);
        }
    } else {
        auto level_it = asks_.find(location.price);
        if (level_it == asks_.end()) {
            return false;
        }
        level_it->second.erase(location.iterator);
        if (level_it->second.empty()) {
            asks_.erase(level_it);
        }
    }

    order_index_.erase(location_it);
    return true;
}

bool OrderBook::modify_order(OrderId order_id, Quantity new_quantity) {
    if (new_quantity <= 0) {
        return cancel_order(order_id);
    }

    const auto location_it = order_index_.find(order_id);
    if (location_it == order_index_.end()) {
        return false;
    }

    location_it->second.iterator->quantity = new_quantity;
    return true;
}

std::optional<Price> OrderBook::best_bid() const {
    if (bids_.empty()) {
        return std::nullopt;
    }
    return bids_.begin()->first;
}

std::optional<Price> OrderBook::best_ask() const {
    if (asks_.empty()) {
        return std::nullopt;
    }
    return asks_.begin()->first;
}

std::size_t OrderBook::order_count() const {
    return order_index_.size();
}

bool OrderBook::contains(OrderId order_id) const {
    return order_index_.find(order_id) != order_index_.end();
}

std::string OrderBook::snapshot(std::size_t depth) const {
    std::ostringstream out;
    out << "--- Raptor Engine Order Book ---\n";
    out << "ASKS\n";
    out << "Price\tQuantity\tOrders\n";

    std::size_t shown = 0;
    for (const auto& [price, orders] : asks_) {
        if (shown++ >= depth) {
            break;
        }
        Quantity total = 0;
        for (const auto& order : orders) {
            total += order.quantity;
        }
        out << price << '\t' << total << '\t' << orders.size() << '\n';
    }

    out << "\nBIDS\n";
    out << "Price\tQuantity\tOrders\n";
    shown = 0;
    for (const auto& [price, orders] : bids_) {
        if (shown++ >= depth) {
            break;
        }
        Quantity total = 0;
        for (const auto& order : orders) {
            total += order.quantity;
        }
        out << price << '\t' << total << '\t' << orders.size() << '\n';
    }

    return out.str();
}

std::vector<Trade> OrderBook::match_buy(Order& incoming) {
    std::vector<Trade> trades;

    while (incoming.quantity > 0 && !asks_.empty()) {
        auto best_ask_it = asks_.begin();
        const Price ask_price = best_ask_it->first;
        if (ask_price > incoming.price) {
            break;
        }

        auto& ask_queue = best_ask_it->second;
        auto& maker = ask_queue.front();
        const Quantity traded_quantity = std::min(incoming.quantity, maker.quantity);

        trades.push_back(Trade{
            incoming.id,
            maker.id,
            ask_price,
            traded_quantity
        });

        incoming.quantity -= traded_quantity;
        maker.quantity -= traded_quantity;

        if (maker.quantity == 0) {
            order_index_.erase(maker.id);
            ask_queue.pop_front();
        }

        if (ask_queue.empty()) {
            asks_.erase(best_ask_it);
        }
    }

    return trades;
}

std::vector<Trade> OrderBook::match_sell(Order& incoming) {
    std::vector<Trade> trades;

    while (incoming.quantity > 0 && !bids_.empty()) {
        auto best_bid_it = bids_.begin();
        const Price bid_price = best_bid_it->first;
        if (bid_price < incoming.price) {
            break;
        }

        auto& bid_queue = best_bid_it->second;
        auto& maker = bid_queue.front();
        const Quantity traded_quantity = std::min(incoming.quantity, maker.quantity);

        trades.push_back(Trade{
            incoming.id,
            maker.id,
            bid_price,
            traded_quantity
        });

        incoming.quantity -= traded_quantity;
        maker.quantity -= traded_quantity;

        if (maker.quantity == 0) {
            order_index_.erase(maker.id);
            bid_queue.pop_front();
        }

        if (bid_queue.empty()) {
            bids_.erase(best_bid_it);
        }
    }

    return trades;
}

void OrderBook::post_order(Order order) {
    if (order.side == Side::Buy) {
        auto& level = bids_[order.price];
        level.push_back(order);
        auto iterator = std::prev(level.end());
        order_index_[order.id] = OrderLocation{order.side, order.price, iterator};
    } else {
        auto& level = asks_[order.price];
        level.push_back(order);
        auto iterator = std::prev(level.end());
        order_index_[order.id] = OrderLocation{order.side, order.price, iterator};
    }
}

} // namespace raptor

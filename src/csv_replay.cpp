#include "raptor/csv_replay.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace raptor {
namespace {

std::string trim(std::string value) {
    auto not_space = [](unsigned char c) { return !std::isspace(c); };
    value.erase(value.begin(), std::find_if(value.begin(), value.end(), not_space));
    value.erase(std::find_if(value.rbegin(), value.rend(), not_space).base(), value.end());
    return value;
}

std::vector<std::string> split_csv_line(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string part;
    while (std::getline(ss, part, ',')) {
        parts.push_back(trim(part));
    }
    return parts;
}

} // namespace

void replay_csv(std::istream& input, OrderBook& book, std::ostream& output) {
    std::string line;
    std::size_t line_number = 0;

    while (std::getline(input, line)) {
        ++line_number;
        line = trim(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }

        auto parts = split_csv_line(line);
        const auto& command = parts.at(0);

        try {
            if (command == "ADD") {
                if (parts.size() != 5) {
                    throw std::invalid_argument("ADD expects 5 fields");
                }
                Order order{
                    static_cast<OrderId>(std::stoull(parts[1])),
                    parse_side(parts[2]),
                    static_cast<Price>(std::stoll(parts[3])),
                    static_cast<Quantity>(std::stoll(parts[4])),
                    0
                };

                auto trades = book.add_limit_order(order);
                output << "ADD " << order.id << ' ' << order.side << ' ' << order.quantity << " @ " << order.price << '\n';
                for (const auto& trade : trades) {
                    output << "TRADE taker=" << trade.taker_order_id
                           << " maker=" << trade.maker_order_id
                           << " qty=" << trade.quantity
                           << " price=" << trade.price << '\n';
                }
            } else if (command == "CANCEL") {
                if (parts.size() != 2) {
                    throw std::invalid_argument("CANCEL expects 2 fields");
                }
                const auto id = static_cast<OrderId>(std::stoull(parts[1]));
                output << "CANCEL " << id << ' ' << (book.cancel_order(id) ? "OK" : "MISS") << '\n';
            } else if (command == "MODIFY") {
                if (parts.size() != 3) {
                    throw std::invalid_argument("MODIFY expects 3 fields");
                }
                const auto id = static_cast<OrderId>(std::stoull(parts[1]));
                const auto quantity = static_cast<Quantity>(std::stoll(parts[2]));
                output << "MODIFY " << id << ' ' << quantity << ' '
                       << (book.modify_order(id, quantity) ? "OK" : "MISS") << '\n';
            } else if (command == "SNAPSHOT") {
                output << book.snapshot();
            } else {
                throw std::invalid_argument("unknown command: " + command);
            }
        } catch (const std::exception& ex) {
            output << "ERROR line=" << line_number << " message=\"" << ex.what() << "\"\n";
        }
    }
}

} // namespace raptor

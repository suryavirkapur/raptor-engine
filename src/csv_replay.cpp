#include "raptor/csv_replay.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace raptor {

using std::exception;
using std::find_if;
using std::getline;
using std::invalid_argument;
using std::isspace;
using std::istream;
using std::ostream;
using std::size_t;
using std::stoll;
using std::stoull;
using std::string;
using std::stringstream;
using std::vector;

namespace {

string trim(string value) {
  const auto not_space = [](unsigned char c) { return !isspace(c); };
  value.erase(value.begin(), find_if(value.begin(), value.end(), not_space));
  value.erase(find_if(value.rbegin(), value.rend(), not_space).base(),
              value.end());
  return value;
}

vector<string> split_csv_line(const string &line) {
  vector<string> parts;
  stringstream ss(line);
  string part;
  while (getline(ss, part, ',')) {
    parts.push_back(trim(part));
  }
  return parts;
}

} // namespace

void replay_csv(istream &input, OrderBook &book, ostream &output) {
  string line;
  size_t line_number = 0;

  while (getline(input, line)) {
    ++line_number;
    line = trim(line);
    if (line.empty() || line[0] == '#') {
      continue;
    }

    auto parts = split_csv_line(line);
    const auto &command = parts.at(0);

    try {
      if (command == "ADD") {
        if (parts.size() != 5) {
          throw invalid_argument("ADD expects 5 fields");
        }
        Order order{static_cast<OrderId>(stoull(parts[1])),
                    parse_side(parts[2]), static_cast<Price>(stoll(parts[3])),
                    static_cast<Quantity>(stoll(parts[4])), 0};

        auto trades = book.add_limit_order(order);
        output << "ADD " << order.id << ' ' << order.side << ' '
               << order.quantity << " @ " << order.price << '\n';
        for (const auto &trade : trades) {
          output << "TRADE taker=" << trade.taker_order_id
                 << " maker=" << trade.maker_order_id
                 << " qty=" << trade.quantity << " price=" << trade.price
                 << '\n';
        }
      } else if (command == "CANCEL") {
        if (parts.size() != 2) {
          throw invalid_argument("CANCEL expects 2 fields");
        }
        const auto id = static_cast<OrderId>(stoull(parts[1]));
        output << "CANCEL " << id << ' '
               << (book.cancel_order(id) ? "OK" : "MISS") << '\n';
      } else if (command == "MODIFY") {
        if (parts.size() != 3) {
          throw invalid_argument("MODIFY expects 3 fields");
        }
        const auto id = static_cast<OrderId>(stoull(parts[1]));
        const auto quantity = static_cast<Quantity>(stoll(parts[2]));
        output << "MODIFY " << id << ' ' << quantity << ' '
               << (book.modify_order(id, quantity) ? "OK" : "MISS") << '\n';
      } else if (command == "SNAPSHOT") {
        output << book.snapshot();
      } else {
        throw invalid_argument("unknown command: " + command);
      }
    } catch (const exception &ex) {
      output << "ERROR line=" << line_number << " message=\"" << ex.what()
             << "\"\n";
    }
  }
}

} // namespace raptor

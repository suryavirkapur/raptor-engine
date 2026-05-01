#include "raptor/csv_replay.hpp"
#include "raptor/order_book.hpp"

#include <fstream>
#include <iostream>

int main(int argc, char** argv) {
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

    auto print_trades = [](const std::vector<Trade>& trades) {
        for (const auto& trade : trades) {
            std::cout << "TRADE taker=" << trade.taker_order_id
                      << " maker=" << trade.maker_order_id
                      << " qty=" << trade.quantity
                      << " price=" << trade.price << '\n';
        }
    };

    print_trades(book.add_limit_order(Order{1, Side::Buy, 100, 10, 0}));
    print_trades(book.add_limit_order(Order{2, Side::Buy, 101, 5, 0}));
    print_trades(book.add_limit_order(Order{3, Side::Sell, 103, 7, 0}));
    print_trades(book.add_limit_order(Order{4, Side::Sell, 101, 8, 0}));

    std::cout << '\n' << book.snapshot() << '\n';
    return 0;
}

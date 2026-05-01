# Raptor Engine

A C++17 limit order book and matching engine implementing price-time priority, O(1) average order cancellation via indexed iterators, CSV event replay, tests, and throughput benchmarking.

## Why this exists

Raptor Engine is a compact systems project for learning and demonstrating market microstructure, C++ data structures, and low-latency backend design.

It supports:

- Limit order insertion
- Matching against resting liquidity
- Cancel by order id
- Modify resting quantity
- Best bid / best ask lookup
- FIFO priority at each price level
- CSV replay
- Synthetic benchmark

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

## Run demo

```bash
./build/raptor
```

## Replay CSV events

```bash
./build/raptor examples/orders.csv
```

CSV format:

```csv
ADD,1,BUY,100,10
ADD,2,SELL,99,5
CANCEL,1
MODIFY,2,3
SNAPSHOT
```

## Run tests

```bash
ctest --test-dir build --output-on-failure
```

Or directly:

```bash
./build/raptor_tests
```

## Run benchmark

```bash
./build/raptor_bench
```

The benchmark generates synthetic order flow and reports insert, cancel, and aggressive-crossing throughput. Do not quote benchmark numbers until you run them on your own machine.

## Core data structure

```cpp
std::map<Price, std::list<Order>, std::greater<Price>> bids;
std::map<Price, std::list<Order>, std::less<Price>> asks;
std::unordered_map<OrderId, OrderLocation> orderIndex;
```

The book uses sorted price levels and FIFO queues at each price. The order index stores list iterators so cancellation does not require scanning the book.

## Example

```text
ADD 1 BUY 10 @ 100
ADD 2 SELL 5 @ 99
TRADE taker=2 maker=1 qty=5 price=100
```

The trade price is the resting maker price.

## Resume bullet

Built Raptor Engine, a C++17 limit order book and matching engine with price-time priority, O(1) average cancellation through indexed iterators, CSV market-event replay, unit tests, and synthetic throughput benchmarking.

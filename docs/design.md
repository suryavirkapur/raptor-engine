# Raptor Engine Design Notes

Raptor Engine is a single-threaded C++17 limit order book and matching engine.

## Matching rule

The engine uses price-time priority:

1. Better price wins.
2. At the same price level, older resting orders fill first.

A buy order crosses when `buy.price >= best_ask`.
A sell order crosses when `sell.price <= best_bid`.

Trades execute at the resting maker order price.

## Data structures

Bids:

```cpp
std::map<Price, std::list<Order>, std::greater<Price>>
```

Asks:

```cpp
std::map<Price, std::list<Order>, std::less<Price>>
```

Order lookup:

```cpp
std::unordered_map<OrderId, OrderLocation>
```

Each price level has a FIFO `std::list<Order>`. The unordered map stores an iterator to the resting order, allowing average O(1) cancellation by order id.

## Complexity

| Operation | Complexity |
|---|---:|
| Best bid/ask lookup | O(1) |
| Add resting order | O(log P) |
| Cancel by id | O(1) average + O(log P) if price level becomes empty |
| Modify quantity | O(1) average |
| Match | O(number of filled resting orders) |

`P` is the number of active price levels.

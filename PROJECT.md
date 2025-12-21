# Order Matching Engine - Project Specification

## Project Overview

Build a high-performance order matching engine similar to those used in stock exchanges. This system will match buy and sell orders based on price-time priority, maintain an order book, and process orders with low latency.

**Target Completion Time**: 2-3 weeks  
**Language**: C++17 or later  
**Difficulty**: Intermediate to Advanced

---

## Business Context

### What is an Order Matching Engine?

An order matching engine is the core component of any financial exchange (stock, crypto, commodities). It:
- Receives buy and sell orders from traders
- Maintains an order book (list of all active orders)
- Matches compatible orders based on price and time
- Executes trades when matches occur
- Ensures fairness through price-time priority

### Real-World Examples
- NASDAQ OMX matching engine
- CME Globex (futures/options)
- Binance matching engine (crypto)
- NYSE Arca

### Why This Project Matters
- **Performance Critical**: Top exchanges process millions of orders/second
- **Fairness**: Must guarantee first-come-first-served at same price
- **Reliability**: Financial systems require 99.999% uptime
- **Industry Relevant**: Core skill for fintech/HFT companies

---

## Core Concepts

### Order Types

**Limit Order**
- Buy/sell at specific price or better
- Remains in order book until filled or cancelled
- Example: "Buy 100 shares at $50.00"

**Market Order**
- Buy/sell immediately at best available price
- Always executes (if liquidity exists)
- Example: "Buy 100 shares at market price"

### Order Book Structure

```
BID SIDE (Buy Orders)          ASK SIDE (Sell Orders)
Price   | Quantity             Price   | Quantity
--------|----------            --------|----------
$49.90  | 500                  $50.10  | 300
$49.85  | 1000                 $50.15  | 800
$49.80  | 200                  $50.20  | 1500

Best Bid: $49.90               Best Ask: $50.10
Spread: $0.20
```

### Matching Rules

**Price-Time Priority**
1. **Price Priority**: Best price executes first
   - Highest bid matches first
   - Lowest ask matches first
2. **Time Priority**: At same price, earliest order executes first

**Matching Logic**
- Buy order matches with lowest ask price ≤ buy price
- Sell order matches with highest bid price ≥ sell price
- Partial fills allowed (order can match against multiple counterparties)

---

## Technical Requirements

### Phase 1: Core Data Structures (Week 1)

#### 1.1 Order Structure
```cpp
struct Order {
    uint64_t order_id;        // Unique identifier
    OrderSide side;           // BUY or SELL
    OrderType type;           // LIMIT or MARKET
    uint64_t price;           // Price in cents (fixed-point)
    uint32_t quantity;        // Number of shares/units
    uint32_t filled_quantity; // Amount already executed
    uint64_t timestamp;       // Nanosecond precision
    string symbol;            // Stock/asset symbol
};
```

**IMPORTANT: Fixed-Point Price Representation**

We use **uint64_t for prices stored in cents** instead of double to avoid floating-point precision issues:

**Why Fixed-Point?**
- ✅ Perfect precision (no rounding errors like 0.1 + 0.2 = 0.30000000000004)
- ✅ Exact equality comparisons (critical for order matching)
- ✅ Faster arithmetic (integer operations)
- ✅ Industry standard (NASDAQ, CME, all major exchanges use this)

**How It Works:**
```cpp
// User enters: $50.10
// Stored internally: 5010 (cents)
// Display back: $50.10

// Conversion helpers:
uint64_t priceInCents = toCents(50.10);     // 5010
double displayPrice = toDisplayPrice(5010);  // 50.10
```

**Examples:**
- $50.10 → 5010 cents
- $49.85 → 4985 cents
- $100.00 → 10000 cents

**Note:** For cryptocurrencies or other assets with different decimal places, adjust the multiplier accordingly (e.g., 8 decimals for Bitcoin satoshis).

#### 1.2 Order Book Implementation
- **Bid Side**: Max heap or red-black tree (sorted by price DESC, then time ASC)
- **Ask Side**: Min heap or red-black tree (sorted by price ASC, then time ASC)
- **Order Map**: Hash map for O(1) order lookup by ID

**Key Operations**:
- `addOrder(Order)` - O(log n)
- `cancelOrder(order_id)` - O(log n)
- `modifyOrder(order_id, new_quantity)` - O(log n)
- `getBestBid()` - O(1)
- `getBestAsk()` - O(1)
- `getSpread()` - O(1)

#### 1.3 Trade Structure
```cpp
struct Trade {
    uint64_t trade_id;
    uint64_t buy_order_id;
    uint64_t sell_order_id;
    double price;
    uint32_t quantity;
    uint64_t timestamp;
    string symbol;
};
```

### Phase 2: Matching Logic (Week 1-2)

#### 2.1 Core Matching Algorithm

**Limit Order Processing**:
```
1. Receive incoming limit order
2. Check opposite side of book
3. While (opposite side has compatible price AND order not filled):
   a. Take best price level
   b. Match against orders at that level (FIFO)
   c. Generate trade
   d. Update order quantities
   e. Remove fully filled orders
4. If order still has remaining quantity:
   a. Add to order book at specified price level
```

**Market Order Processing**:
```
1. Receive incoming market order
2. Match against best available prices until filled
3. If insufficient liquidity, reject or partially fill
```

#### 2.2 Edge Cases to Handle
- Empty order book (market order with no counterparty)
- Partial fills (order larger than available liquidity at best price)
- Self-trade prevention (optional: same trader on both sides)
- Minimum quantity requirements
- Order quantity = 0 after fills

### Phase 3: Performance Optimization (Week 2)

#### 3.1 Memory Management
- **Object Pools**: Pre-allocate orders/trades to avoid allocation overhead
- **Memory Layout**: Cache-friendly data structures
- **Lock-Free Structures**: Consider for single-symbol matching

#### 3.2 Latency Optimization
- Minimize allocations in hot path
- Use inline functions for critical operations
- Profile with `perf`, `valgrind`, or `gprof`
- Target: < 1 microsecond per match operation

#### 3.3 Data Structure Choices

| Structure | Pros | Cons | Best For |
|-----------|------|------|----------|
| std::multimap | Easy to use, STL | Not cache-friendly | Prototyping |
| std::priority_queue | Fast top access | No modification/removal | Market orders only |
| Custom Red-Black Tree | Balanced, predictable | Complex implementation | Production |
| Skip List | Probabilistic balance | Less common | Alternative |
| Price-Level Buckets | Ultra-fast for limited prices | Memory overhead | Penny-tick stocks |

**Recommendation**: Start with `std::map<double, std::deque<Order>>` for simplicity, optimize later.

### Phase 4: Features & Interface (Week 2-3)

#### 4.1 Command Interface

**Input Commands**:
```
BUY <order_id> <symbol> <quantity> <price>
SELL <order_id> <symbol> <quantity> <price>
MARKET_BUY <order_id> <symbol> <quantity>
MARKET_SELL <order_id> <symbol> <quantity>
CANCEL <order_id>
MODIFY <order_id> <new_quantity>
```

**Output Events**:
```
ORDER_ADDED <order_id> <side> <price> <quantity>
ORDER_CANCELLED <order_id>
TRADE <trade_id> <buy_order> <sell_order> <price> <quantity>
ORDER_FILLED <order_id>
ORDER_PARTIAL_FILL <order_id> <remaining_quantity>
```

#### 4.2 Market Data
- **Level 1**: Best bid/ask, last trade price
- **Level 2**: Full order book depth (top 10 levels)
- **Trade Feed**: Stream of all executed trades

#### 4.3 Statistics & Monitoring
- Orders processed per second
- Average matching latency
- Total volume traded
- Current spread
- Order book depth
- Fill rate

### Phase 5: Testing & Validation (Week 3)

#### 5.1 Unit Tests
- Order book operations (add/cancel/modify)
- Matching logic correctness
- Price-time priority enforcement
- Partial fill handling
- Edge cases (empty book, large orders)

#### 5.2 Integration Tests
- Multiple order scenarios
- Market conditions (volatile prices)
- Stress testing (rapid order flow)

#### 5.3 Performance Benchmarks
- Throughput: Orders processed per second
- Latency: Time from order receipt to match
- Memory usage under load
- Comparison with baseline (std::map vs custom structures)

#### 5.4 Test Scenarios

**Basic Matching**:
```
1. Add BUY 100 @ $50
2. Add SELL 100 @ $50
3. Expect: Trade at $50 for 100
```

**Price-Time Priority**:
```
1. Add BUY #1 100 @ $50 (time: T1)
2. Add BUY #2 100 @ $50 (time: T2)
3. Add SELL 150 @ $50
4. Expect: Trade #1 fills completely, #2 fills 50
```

**Partial Fills**:
```
1. Add BUY 500 @ $50
2. Add SELL 200 @ $50
3. Add SELL 200 @ $50
4. Expect: 2 trades, 100 remains in order book
```

---

## Implementation Roadmap

### Week 1: Foundation
**Days 1-2**: Data structures
- Implement Order, Trade structs
- Create OrderBook class skeleton
- Basic add/remove operations

**Days 3-4**: Core matching
- Implement limit order matching
- Price-time priority logic
- Generate trades

**Days 5-7**: Testing & refinement
- Unit tests for matching logic
- Fix bugs, edge cases
- Basic CLI interface

### Week 2: Enhancement
**Days 8-10**: Advanced features
- Market orders
- Order cancellation/modification
- Multiple symbol support

**Days 11-12**: Optimization
- Profile performance bottlenecks
- Optimize data structures
- Memory pool implementation

**Days 13-14**: Market data
- Order book visualization
- Trade feed
- Statistics tracking

### Week 3: Polish
**Days 15-17**: Testing & validation
- Comprehensive test suite
- Performance benchmarks
- Stress testing

**Days 18-19**: Documentation
- Code documentation
- README with usage examples
- Architecture diagrams

**Days 20-21**: Portfolio preparation
- Demo scenarios
- Performance metrics
- GitHub polish (CI/CD optional)

---

## File Structure

```
order-matching-engine/
├── CMakeLists.txt
├── README.md
├── docs/
│   ├── architecture.md
│   ├── performance.md
│   └── api.md
├── include/
│   ├── order.hpp
│   ├── order_book.hpp
│   ├── matching_engine.hpp
│   ├── trade.hpp
│   └── types.hpp
├── src/
│   ├── order.cpp
│   ├── order_book.cpp
│   ├── matching_engine.cpp
│   ├── trade.cpp
│   └── main.cpp
├── tests/
│   ├── test_order_book.cpp
│   ├── test_matching.cpp
│   └── test_performance.cpp
├── benchmarks/
│   ├── latency_benchmark.cpp
│   └── throughput_benchmark.cpp
└── data/
    ├── sample_orders.txt
    └── test_scenarios.txt
```

---

## Technical Stack

### Required
- **Compiler**: GCC 9+ or Clang 10+ (C++17 support)
- **Build System**: CMake 3.15+
- **Standard Library**: STL containers (map, queue, unordered_map)

### Optional
- **Testing**: Google Test or Catch2
- **Benchmarking**: Google Benchmark
- **Profiling**: perf, valgrind, gprof
- **Visualization**: Python with matplotlib (order book charts)
- **Logging**: spdlog (fast logging library)

### Libraries to Avoid (Keep It Low-Level)
- Don't use existing order book libraries
- Don't use full-featured database (in-memory only)
- Avoid GUI frameworks (CLI is sufficient)

---

## Success Criteria

### Minimum Viable Product (MVP)
✅ Process limit orders (buy/sell)  
✅ Match orders with price-time priority  
✅ Generate trade confirmations  
✅ Cancel orders  
✅ Display order book state  
✅ Basic CLI interface  

### Extended Features
✅ Market orders  
✅ Order modification  
✅ Multiple symbols  
✅ Performance benchmarks (>100k orders/sec)  
✅ Comprehensive test suite (>90% coverage)  
✅ Sub-microsecond matching latency  

### Portfolio-Ready
✅ Clean, documented code  
✅ Professional README with examples  
✅ Performance comparison charts  
✅ Architecture documentation  
✅ Live demo capability  
✅ GitHub with proper commit history  

---

## Key Challenges & Solutions

### Challenge 1: Price-Time Priority
**Problem**: Maintaining FIFO at same price level while allowing fast access by price  
**Solution**: Use `std::map<double, std::deque<Order>>` - map sorts by price, deque maintains time order

### Challenge 2: Order Lookup
**Problem**: Need O(1) access for cancellation but orders are in price-sorted structure  
**Solution**: Maintain separate `std::unordered_map<order_id, iterator>` pointing to order location

### Challenge 3: Partial Fills
**Problem**: Order might match against multiple counterparties at different prices  
**Solution**: Loop through price levels, updating order quantities, generating multiple trades

### Challenge 4: Performance
**Problem**: STL containers have allocation overhead  
**Solution**: Pre-allocate object pools, use reserve() on containers, profile hot paths

---

## Interview Talking Points

### Design Decisions
- Why price-time priority over pro-rata?
- Trade-offs between different data structures
- Memory vs. speed optimization choices
- Handling of edge cases (empty book, etc.)

### Technical Depth
- Time complexity of operations
- Memory layout and cache efficiency
- Concurrency considerations (future extension)
- Scalability to multiple symbols

### Business Understanding
- How exchanges make money (fees)
- Market microstructure concepts
- Regulatory requirements (fairness, audit trail)
- Real-world matching engine architectures

---

## Extensions & Future Work

### Advanced Features
1. **Order Types**
   - Stop orders (trigger at price)
   - Iceberg orders (hidden quantity)
   - Fill-or-Kill, Immediate-or-Cancel
   - Good-Till-Date (time validity)

2. **Risk Management**
   - Position limits
   - Price collars (circuit breakers)
   - Self-trade prevention
   - Credit checks

3. **Multi-Threading**
   - Separate thread per symbol
   - Lock-free queues for order submission
   - Parallel matching for different symbols

4. **Persistence**
   - Write-ahead log (WAL) for crash recovery
   - Order book snapshots
   - Trade history database

5. **Network Layer**
   - FIX protocol support
   - WebSocket API for market data
   - REST API for order management

6. **Market Data**
   - OHLCV (candlestick) generation
   - VWAP (volume-weighted average price)
   - Market depth charts
   - Time & sales

---

## Resources

### Learning Materials
- **Books**:
  - "Trading and Exchanges" by Larry Harris
  - "Flash Boys" by Michael Lewis (context)
  - "Inside the Black Box" by Rishi Narang

- **Papers**:
  - "The Cost of Latency" (Laughlin et al.)
  - NASDAQ Market Model documentation
  - CME Matching Algorithm documentation

### Technical References
- **Data Structures**: "Introduction to Algorithms" (CLRS)
- **Performance**: "Optimizing Software in C++" by Agner Fog
- **System Design**: "Designing Data-Intensive Applications"

### Online Resources
- QuantStart (algorithmic trading tutorials)
- HFT architecture blogs
- GitHub: existing open-source matching engines (study after building yours)

---

## Evaluation Rubric

### Code Quality (30%)
- Clean, readable code with consistent style
- Proper error handling
- No memory leaks (valgrind clean)
- Appropriate use of C++ features

### Correctness (25%)
- All test cases pass
- Proper price-time priority
- Correct trade generation
- Edge cases handled

### Performance (20%)
- Sub-microsecond matching latency
- >100k orders/second throughput
- Memory efficient
- Profiled and optimized

### Documentation (15%)
- Clear README with examples
- Code comments where needed
- Architecture documentation
- API documentation

### Portfolio Presentation (10%)
- Professional GitHub repository
- Demo video or live demo capability
- Performance charts
- Clean commit history

---

## Getting Started

### Day 1 Checklist
1. ✅ Create project directory structure
2. ✅ Set up CMakeLists.txt
3. ✅ Define Order and Trade structs
4. ✅ Create OrderBook class skeleton
5. ✅ Write first test (add single order)
6. ✅ Implement basic add order functionality
7. ✅ Commit to GitHub

### First Working Version (Days 1-7)
- Can add buy and sell limit orders
- Can match simple order pairs
- Can display order book state
- Can cancel orders
- Basic CLI to interact

### Remember
- **Start simple, iterate**: Don't try to build everything at once
- **Test continuously**: Write tests as you build features
- **Profile before optimizing**: Measure, don't guess
- **Commit frequently**: Show your development process
- **Document as you go**: Don't leave it for the end

---

## Final Notes

This project demonstrates:
- ✅ Low-level C++ skills (data structures, memory management)
- ✅ Algorithm knowledge (sorting, searching, matching)
- ✅ Performance optimization (profiling, benchmarking)
- ✅ System design (architecture, trade-offs)
- ✅ Domain knowledge (financial systems)
- ✅ Software engineering (testing, documentation)

**Expected Outcome**: A working, well-documented order matching engine that you can demo, explain in interviews, and use as a foundation for more advanced trading system projects.

Good luck! 🚀

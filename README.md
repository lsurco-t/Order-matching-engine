# Order Matching Engine - Full Stack

An order matching engine with price-time priority algorithm, built in C++ with a React/Next.js frontend.

## Architecture

- **Backend**: C++ matching engine with REST API (port 8080)
  - Uses `cpp-httplib` for HTTP server
  - Uses `nlohmann/json` for JSON serialization
  - Multi-threaded request handling
- **Frontend**: Next.js React application (port 3000)
  - TypeScript for type safety
  - Tailwind CSS for styling
  - Proxies API requests to avoid CORS

## Prerequisites

- C++ compiler with C++20 support (g++)
- Make
- Node.js and npm

## Quick Start

### 1. Build the C++ Backend

```bash
make
```

This builds two executables:
- `orderEngine` - Test program with CLI
- `api_server` - REST API server

### 2. Install Frontend Dependencies

```bash
cd frontend
npm install
cd ..
```

### 3. Start the Servers

**Terminal 1 - Start API Server:**
```bash
./api_server
```

**Terminal 2 - Start Frontend:**
```bash
cd frontend
npm run dev
```

**Terminal 3 - (Optional) Test with CLI:**
```bash
./orderEngine
```

### 4. Access the Application

Open your browser: **http://localhost:3000**

---

## API Endpoints

### Health Check
```bash
curl http://localhost:8080/api/health
```

### Submit Order
```bash
curl -X POST http://localhost:8080/api/orders \
  -H "Content-Type: application/json" \
  -d '{
    "symbol": "AAPL",
    "side": "BUY",
    "type": "LIMIT",
    "timeInForce": "GTC",
    "price": 150.50,
    "quantity": 100
  }'
```
- `orderId` is optional: leave it out and the engine assigns the next free ID. An ID that is already resting is refused with `409`.
- `timeInForce` is `GTC` (default: an unfilled rest stays in the book), `IOC` (fill what you can now, cancel the rest) or `FOK` (fill everything now or nothing). MARKET orders never rest.
- The response includes `status` (`FILLED`, `PARTIALLY_FILLED`, `RESTING`, `CANCELLED` or `KILLED`), `filledQuantity`, `restingQuantity`, `cancelledQuantity` and the `trades` the order produced.

### Get Trades
```bash
curl "http://localhost:8080/api/trades?symbol=AAPL&limit=50"
```
Newest first. Each trade has an `aggressor` (the side of the incoming order). `total` and `notional` cover every trade for the symbol.

### Get Order Book
```bash
curl http://localhost:8080/api/orderbook/AAPL
```
Each level has `price`, `quantity` and `orders` (resting orders at that price).

### Reset Order Book
```bash
curl -X DELETE http://localhost:8080/api/orderbook/AAPL
```
Removes every resting order for the symbol; trade history is kept.

### Cancel Order
```bash
curl -X DELETE "http://localhost:8080/api/orders/1001?symbol=AAPL"
```
Returns `404` if no order with that ID is resting for the symbol.

### Run a Benchmark
```bash
curl -X POST http://localhost:8080/api/benchmark -d '{"operations": 10000}'
```
Runs a synthetic flow (60% limit, 30% market, 10% cancel) through a separate engine instance and returns measured throughput, mean/p50/p99/p99.9/max latency, fill ratio and a latency histogram. Live books are not touched. `operations` goes up to 200,000.

---

## Project Structure

```
.
├── include/              # C++ headers
│   ├── httplib.h        # HTTP server library (header-only)
│   ├── json.hpp         # JSON library (header-only)
│   ├── Benchmark.hpp     # Measured load test
│   ├── MatchingEngine.hpp
│   ├── OrderBook.hpp
│   ├── order.hpp
│   ├── trade.hpp
│   └── utils.hpp
├── src/                 # C++ source files
│   ├── main.cpp         # Test program with CLI
│   ├── api_server.cpp   # REST API server
│   ├── Benchmark.cpp
│   ├── MatchingEngine.cpp
│   └── OrderBook.cpp
├── frontend/            # Next.js React app
│   ├── app/            # Pages
│   ├── components/     # Header, OrderTicket, OrderBook, ExecutionTape, EngineVisualizer, BenchmarkPanel
│   ├── lib/            # API client and formatting
│   ├── types/          # TypeScript types
│   ├── tailwind.config.js  # OrderFlow design tokens
│   ├── next.config.js  # API proxy configuration
│   └── package.json
├── Makefile
└── README.md
```

---

## How It Works

### Connection Flow

```
┌─────────────────────────────────────────────────────────┐
│ Browser (localhost:3000)                                │
│   ↓                                                      │
│ React Component makes fetch('/api/orders')              │
│   ↓                                                      │
│ Next.js Proxy (next.config.js rewrites)                 │
│   ↓                                                      │
│ Forwards to http://localhost:8080/api/orders            │
│   ↓                                                      │
│ C++ API Server receives request                         │
│   ↓                                                      │
│ Matching Engine processes order                         │
│   ↓                                                      │
│ Returns JSON response                                   │
└─────────────────────────────────────────────────────────┘
```

### Frontend → Backend Connection

1. **Frontend** ([frontend/app/page.tsx](frontend/app/page.tsx)):
   ```tsx
   const API_BASE_URL = '/api'
   fetch(`${API_BASE_URL}/orders`, {...})
   ```

2. **Next.js Proxy** ([frontend/next.config.js](frontend/next.config.js)):
   ```js
   async rewrites() {
     return [{
       source: '/api/:path*',
       destination: 'http://localhost:8080/api/:path*'
     }]
   }
   ```

3. **C++ API** ([src/api_server.cpp](src/api_server.cpp)):
   ```cpp
   svr.Post("/api/orders", [](const Request& req, Response& res) {
       // Handle order submission
   });
   ```

---

## Development

### Build Commands

```bash
# Build everything
make

# Build only API server
make api_server

# Build only test program
make orderEngine

# Clean build
make clean
make

# Rebuild everything
make re
```

### Stop Servers

- **Foreground processes**: Press `Ctrl+C` in the terminal
- **Background processes**: 
  ```bash
  pkill -f api_server
  pkill -f "next dev"
  ```

### Check Running Servers

```bash
ps aux | grep -E "(api_server|next dev)" | grep -v grep
```

---

## Features

### Core Matching Engine
✅ Price-time priority algorithm  
✅ LIMIT and MARKET order support  
✅ Time in force: GTC, IOC and FOK  
✅ Partial order fills  
✅ Multiple trading symbols  
✅ Order cancellation  
✅ Trade history  
✅ Order book snapshots with order counts per level  
✅ Aggressor side recorded on every trade  

### REST API
✅ Submit orders (POST /api/orders)  
✅ Get trades (GET /api/trades)  
✅ Get order book (GET /api/orderbook/:symbol)  
✅ Cancel orders (DELETE /api/orders/:id)  
✅ Reset a book (DELETE /api/orderbook/:symbol)  
✅ Benchmark (POST /api/benchmark)  
✅ Health check (GET /api/health)  
✅ Multi-threaded request handling (engine access is serialised with a mutex)  

### Frontend (OrderFlow)
✅ **Trade**: order ticket (side, LIMIT/MARKET, time in force, quantity presets), L2 order book with order counts (click a level to use its price), execution tape with aggressor, and Seed Flow / Reset for the book  
✅ **Matching Engine**: step-through example of price-time (FIFO) matching  
✅ **Benchmark**: runs the C++ benchmark and charts the measured latency distribution  
✅ Best bid/ask, spread, trade count and volume per symbol  
✅ Polls the engine every 1.5 seconds and shows when it is offline  

---

## Testing

### Test with CLI Program
```bash
./orderEngine
```
Runs 6 comprehensive test scenarios including basic matching, partial fills, price-time priority, market orders, cancellations, and multiple symbols.

### Test with curl
```bash
# Submit a BUY order
curl -X POST http://localhost:8080/api/orders \
  -H "Content-Type: application/json" \
  -d '{"orderId":1001,"symbol":"AAPL","side":"BUY","type":"LIMIT","price":150.50,"quantity":100}'

# Submit a matching SELL order
curl -X POST http://localhost:8080/api/orders \
  -H "Content-Type: application/json" \
  -d '{"orderId":1002,"symbol":"AAPL","side":"SELL","type":"LIMIT","price":150.50,"quantity":100}'

# Check trades
curl http://localhost:8080/api/trades?symbol=AAPL

# Check order book
curl http://localhost:8080/api/orderbook/AAPL
```

---

## Technical Details

### Fixed-Point Arithmetic
Prices are stored as **integers in cents** to avoid floating-point precision errors:
```cpp
$150.50 → 15050 cents (uint64_t)
```

### Order Matching Algorithm
1. BUY orders match against asks (lowest price first)
2. SELL orders match against bids (highest price first)
3. Within same price level: FIFO (first-in, first-out)
4. Partial fills supported - orders can match multiple times

### Data Structures
- **OrderBook**: `std::map` with custom comparators for price-time priority
- **Order Storage**: `std::list` for FIFO within price levels (iterators stay valid, so cancels are safe)
- **Order Lookup**: `std::unordered_map` for O(1) cancellation
- **Trade History**: `std::vector` for chronological storage

---

## Future Enhancements

- [ ] WebSocket support for real-time updates
- [ ] Database persistence (SQLite)
- [ ] Order modification endpoint
- [ ] Stop-loss and stop-limit orders
- [ ] Authentication/authorization
- [ ] Rate limiting
- [ ] Logging system
- [x] Performance metrics (`POST /api/benchmark`)

---

## License

This project is for educational purposes.

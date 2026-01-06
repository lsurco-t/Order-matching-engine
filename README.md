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
    "orderId": 1001,
    "symbol": "AAPL",
    "side": "BUY",
    "type": "LIMIT",
    "price": 150.50,
    "quantity": 100
  }'
```

### Get Trades
```bash
curl http://localhost:8080/api/trades?symbol=AAPL&limit=50
```

### Get Order Book
```bash
curl http://localhost:8080/api/orderbook/AAPL
```

### Cancel Order
```bash
curl -X DELETE "http://localhost:8080/api/orders/1001?symbol=AAPL"
```

---

## Project Structure

```
.
├── include/              # C++ headers
│   ├── httplib.h        # HTTP server library (header-only)
│   ├── json.hpp         # JSON library (header-only)
│   ├── MatchingEngine.hpp
│   ├── OrderBook.hpp
│   ├── order.hpp
│   ├── trade.hpp
│   └── utils.hpp
├── src/                 # C++ source files
│   ├── main.cpp         # Test program with CLI
│   ├── api_server.cpp   # REST API server
│   ├── MatchingEngine.cpp
│   └── OrderBook.cpp
├── frontend/            # Next.js React app
│   ├── app/            # Pages
│   ├── components/     # React components
│   ├── types/          # TypeScript types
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
✅ Partial order fills  
✅ Multiple trading symbols  
✅ Order cancellation  
✅ Trade history  
✅ Order book snapshots  

### REST API
✅ Submit orders (POST /api/orders)  
✅ Get trades (GET /api/trades)  
✅ Get order book (GET /api/orderbook/:symbol)  
✅ Cancel orders (DELETE /api/orders/:id)  
✅ Health check (GET /api/health)  
✅ Multi-threaded request handling  

### Frontend
✅ Real-time order placement  
✅ Live order book display  
✅ Trade history table  
✅ Statistics dashboard  
✅ Multiple symbol support  
✅ Auto-refresh every 2 seconds  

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
- **Order Storage**: `std::deque` for FIFO within price levels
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
- [ ] Performance metrics

---

## License

This project is for educational purposes.

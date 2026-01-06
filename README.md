# Order Matching Engine - Full Stack Setup

## Architecture

- **Backend**: C++ matching engine with REST API (port 8080)
- **Frontend**: Next.js React application (port 3000)

## Quick Start

### 1. Build the C++ backend
```bash
make
```

### 2. Start both servers
```bash
./start_servers.sh
```

This will start:
- API Server: http://localhost:8080
- Frontend: http://localhost:3000

Open http://localhost:3000 in your browser to use the trading interface.

---

## Manual Setup (Alternative)

### Start API Server
```bash
./api_server
```

### Start Frontend (in another terminal)
```bash
cd frontend
npm run dev
```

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
curl -X DELETE http://localhost:8080/api/orders/1001?symbol=AAPL
```

---

## Testing

### Test API with script
```bash
chmod +x test_api.sh
./test_api.sh
```

### Run C++ tests
```bash
./orderEngine
```

---

## Project Structure

```
.
├── include/              # C++ headers
│   ├── httplib.h        # HTTP server library
│   ├── json.hpp         # JSON library
│   ├── MatchingEngine.hpp
│   ├── OrderBook.hpp
│   ├── order.hpp
│   ├── trade.hpp
│   └── utils.hpp
├── src/                 # C++ source files
│   ├── main.cpp         # Test program
│   ├── api_server.cpp   # REST API server
│   ├── MatchingEngine.cpp
│   └── OrderBook.cpp
├── frontend/            # Next.js React app
│   ├── app/
│   ├── components/
│   ├── types/
│   └── package.json
├── Makefile
├── start_servers.sh     # Start both servers
└── test_api.sh         # API testing script
```

---

## How It Works

1. **Frontend** sends order requests to the C++ API
2. **API Server** processes orders through the matching engine
3. **Matching Engine** matches buy/sell orders based on price-time priority
4. **Trades** are executed and stored
5. **Frontend** polls for updates (trades, order book) every 2 seconds

---

## Development

### Build only the API server
```bash
make api_server
```

### Clean build
```bash
make clean
make
```

### Rebuild everything
```bash
make re
```

---

## Features

✅ Real-time order matching (LIMIT and MARKET orders)  
✅ Price-time priority algorithm  
✅ Multiple trading symbols support  
✅ Partial order fills  
✅ Order cancellation  
✅ Trade history  
✅ Live order book display  
✅ Statistics dashboard  
✅ CORS enabled for local development  

---

## Next Steps

- [ ] Add WebSocket support for real-time updates
- [ ] Implement order book snapshot API
- [ ] Add database persistence (SQLite)
- [ ] Add authentication/authorization
- [ ] Deploy to production
- [ ] Add order modification endpoint
- [ ] Implement stop-loss orders

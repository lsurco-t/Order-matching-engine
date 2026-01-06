# Order Matching Engine - Frontend

Modern React/Next.js frontend for the Order Matching Engine.

## Features

- 📊 Real-time order book display
- 📝 Order placement form (BUY/SELL, LIMIT/MARKET)
- 📈 Trade history with detailed information
- 📉 Trading statistics dashboard
- 🎨 Dark theme with Tailwind CSS
- ⚡ Fast and responsive UI

## Getting Started

### Prerequisites

- Node.js 18+ and npm

### Installation

```bash
# Navigate to frontend directory
cd frontend

# Install dependencies
npm install
```

### Development

```bash
# Start development server
npm run dev
```

Open [http://localhost:3000](http://localhost:3000) in your browser.

### Build for Production

```bash
npm run build
npm start
```

## Project Structure

```
frontend/
├── app/
│   ├── layout.tsx       # Root layout
│   ├── page.tsx         # Main page
│   └── globals.css      # Global styles
├── components/
│   ├── OrderForm.tsx    # Order placement form
│   ├── OrderBook.tsx    # Order book display
│   ├── TradeHistory.tsx # Trade history table
│   └── Statistics.tsx   # Statistics cards
├── types/
│   └── index.ts         # TypeScript type definitions
└── package.json
```

## Components

### OrderForm
- Place BUY/SELL orders
- Support for LIMIT and MARKET orders
- Form validation

### OrderBook
- Display bids and asks
- Show price levels with quantities
- Real-time spread calculation

### TradeHistory
- List of executed trades
- Sortable table
- Detailed trade information

### Statistics
- Total trades executed
- Total trading volume
- Average trade size

## Connecting to Backend

Currently uses mock data. To connect to your C++ backend:

1. Create the REST API server (see backend instructions)
2. Update API calls in `app/page.tsx`:

```typescript
const fetchOrderBook = async () => {
  const response = await fetch(`http://localhost:8080/api/orderbook/${selectedSymbol}`)
  const data = await response.json()
  setOrderBook(data)
}

const handleOrderSubmit = async (order: Order) => {
  await fetch('http://localhost:8080/api/orders', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(order)
  })
}
```

## Technologies

- **Next.js 14** - React framework
- **TypeScript** - Type safety
- **Tailwind CSS** - Styling
- **Recharts** - Charts (future)

## Future Enhancements

- [ ] WebSocket for real-time updates
- [ ] Price charts
- [ ] Order cancellation UI
- [ ] Portfolio management
- [ ] Advanced order types
- [ ] Performance metrics visualization

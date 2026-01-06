'use client'

import { useState, useEffect } from 'react'
import OrderForm from '@/components/OrderForm'
import OrderBook from '@/components/OrderBook'
import TradeHistory from '@/components/TradeHistory'
import Statistics from '@/components/Statistics'
import { Order, Trade, OrderBookData } from '@/types'

export default function Home() {
  const [selectedSymbol, setSelectedSymbol] = useState('AAPL')
  const [trades, setTrades] = useState<Trade[]>([])
  const [orderBook, setOrderBook] = useState<OrderBookData | null>(null)
  const [refreshTrigger, setRefreshTrigger] = useState(0)

  const symbols = ['AAPL', 'TSLA', 'GOOGL', 'MSFT', 'AMZN', 'META', 'NVDA']

  // Fetch order book
  useEffect(() => {
    fetchOrderBook()
  }, [selectedSymbol, refreshTrigger])

  // Fetch trades
  useEffect(() => {
    fetchTrades()
    const interval = setInterval(fetchTrades, 2000)
    return () => clearInterval(interval)
  }, [])

  const fetchOrderBook = async () => {
    try {
      // Mock data for now - replace with actual API call
      const mockOrderBook: OrderBookData = {
        symbol: selectedSymbol,
        bids: [
          { price: 149.90, quantity: 500, orders: 2 },
          { price: 149.85, quantity: 1000, orders: 3 },
          { price: 149.80, quantity: 200, orders: 1 },
        ],
        asks: [
          { price: 150.10, quantity: 300, orders: 1 },
          { price: 150.15, quantity: 800, orders: 2 },
          { price: 150.20, quantity: 1500, orders: 4 },
        ],
        spread: 0.20
      }
      setOrderBook(mockOrderBook)
    } catch (error) {
      console.error('Error fetching order book:', error)
    }
  }

  const fetchTrades = async () => {
    try {
      // Mock data for now - replace with actual API call
      const mockTrades: Trade[] = [
        {
          tradeId: 1,
          buyOrderId: 1001,
          sellOrderId: 2001,
          price: 150.00,
          quantity: 100,
          symbol: 'AAPL',
          timestamp: Date.now()
        },
      ]
      setTrades(mockTrades)
    } catch (error) {
      console.error('Error fetching trades:', error)
    }
  }

  const handleOrderSubmit = async (order: Order) => {
    try {
      // Mock submission - replace with actual API call
      console.log('Submitting order:', order)
      
      // Simulate API delay
      await new Promise(resolve => setTimeout(resolve, 500))
      
      // Trigger refresh
      setRefreshTrigger(prev => prev + 1)
      
      alert('Order submitted successfully!')
    } catch (error) {
      console.error('Error submitting order:', error)
      alert('Error submitting order')
    }
  }

  return (
    <main className="min-h-screen bg-gray-900 text-white p-4">
      <div className="max-w-7xl mx-auto">
        {/* Header */}
        <header className="mb-8">
          <h1 className="text-4xl font-bold mb-2">Order Matching Engine</h1>
          <p className="text-gray-400">High-performance trading system</p>
        </header>

        {/* Symbol Selector */}
        <div className="mb-6">
          <div className="flex gap-2 overflow-x-auto pb-2">
            {symbols.map(symbol => (
              <button
                key={symbol}
                onClick={() => setSelectedSymbol(symbol)}
                className={`px-4 py-2 rounded-lg font-semibold transition-colors ${
                  selectedSymbol === symbol
                    ? 'bg-blue-600 text-white'
                    : 'bg-gray-800 text-gray-400 hover:bg-gray-700'
                }`}
              >
                {symbol}
              </button>
            ))}
          </div>
        </div>

        {/* Statistics */}
        <Statistics trades={trades} />

        {/* Main Content Grid */}
        <div className="grid grid-cols-1 lg:grid-cols-3 gap-6 mb-6">
          {/* Order Form */}
          <div className="lg:col-span-1">
            <OrderForm 
              symbol={selectedSymbol} 
              onSubmit={handleOrderSubmit}
            />
          </div>

          {/* Order Book */}
          <div className="lg:col-span-2">
            <OrderBook orderBook={orderBook} />
          </div>
        </div>

        {/* Trade History */}
        <TradeHistory trades={trades} />
      </div>
    </main>
  )
}

'use client'

import { useState, useEffect } from 'react'
import OrderForm from '@/components/OrderForm'
import OrderBook from '@/components/OrderBook'
import TradeHistory from '@/components/TradeHistory'
import Statistics from '@/components/Statistics'
import { Order, Trade, OrderBookData } from '@/types'

// API Configuration - using Next.js proxy to avoid CORS issues
const API_BASE_URL = '/api'

export default function Home() {
  const [selectedSymbol, setSelectedSymbol] = useState('AAPL')
  const [trades, setTrades] = useState<Trade[]>([])
  const [orderBook, setOrderBook] = useState<OrderBookData | null>(null)
  const [refreshTrigger, setRefreshTrigger] = useState(0)
  const [nextOrderId, setNextOrderId] = useState(1000)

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
      const response = await fetch(`${API_BASE_URL}/orderbook/${selectedSymbol}`)
      const data = await response.json()
      
      // Transform API response to match our OrderBookData type
      const transformedOrderBook: OrderBookData = {
        symbol: data.symbol,
        bids: data.bids.map((level: any) => ({
          price: level.price,
          quantity: level.quantity,
          orders: 1 // API doesn't return order count yet
        })),
        asks: data.asks.map((level: any) => ({
          price: level.price,
          quantity: level.quantity,
          orders: 1
        })),
        spread: data.bids.length && data.asks.length 
          ? data.asks[0].price - data.bids[0].price 
          : 0
      }
      
      setOrderBook(transformedOrderBook)
    } catch (error) {
      console.error('Error fetching order book:', error)
      // Set empty order book on error
      setOrderBook({
        symbol: selectedSymbol,
        bids: [],
        asks: [],
        spread: 0
      })
    }
  }

  const fetchTrades = async () => {
    try {
      const response = await fetch(`${API_BASE_URL}/trades?limit=50`)
      const data = await response.json()
      
      // Transform API response to match our Trade type
      const transformedTrades: Trade[] = data.trades.map((trade: any) => ({
        tradeId: trade.tradeId,
        buyOrderId: trade.buyOrderId,
        sellOrderId: trade.sellOrderId,
        price: trade.price,
        quantity: trade.quantity,
        symbol: trade.symbol,
        timestamp: trade.timestamp / 1000000 // Convert nanoseconds to milliseconds
      }))
      
      setTrades(transformedTrades)
    } catch (error) {
      console.error('Error fetching trades:', error)
      setTrades([])
    }
  }

  const handleOrderSubmit = async (order: Order) => {
    try {
      // Generate unique order ID
      const orderId = nextOrderId
      setNextOrderId(prev => prev + 1)
      
      // Submit order to API
      const response = await fetch(`${API_BASE_URL}/orders`, {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json',
        },
        body: JSON.stringify({
          orderId: orderId,
          symbol: order.symbol,
          side: order.side,
          type: order.type,
          price: order.price,
          quantity: order.quantity
        })
      })
      
      if (!response.ok) {
        const errorText = await response.text()
        console.error('API Error:', errorText)
        throw new Error(`Failed to submit order: ${response.status} - ${errorText}`)
      }
      
      const result = await response.json()
      
      // Trigger refresh to update order book and trades
      setRefreshTrigger(prev => prev + 1)
      fetchTrades()
      
      alert(`Order ${orderId} submitted successfully! ${result.tradesExecuted || 0} trade(s) executed.`)
    } catch (error) {
      console.error('Error submitting order:', error)
      alert('Error submitting order: ' + (error as Error).message)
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

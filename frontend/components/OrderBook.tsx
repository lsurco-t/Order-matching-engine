'use client'

import { OrderBookData } from '@/types'

interface OrderBookProps {
  orderBook: OrderBookData | null
}

export default function OrderBook({ orderBook }: OrderBookProps) {
  if (!orderBook) {
    return (
      <div className="bg-gray-800 rounded-lg p-6">
        <h2 className="text-2xl font-bold mb-4">Order Book</h2>
        <p className="text-gray-400">Loading...</p>
      </div>
    )
  }

  return (
    <div className="bg-gray-800 rounded-lg p-6">
      <div className="flex justify-between items-center mb-4">
        <h2 className="text-2xl font-bold">Order Book - {orderBook.symbol}</h2>
        <div className="text-sm">
          <span className="text-gray-400">Spread: </span>
          <span className="text-yellow-400 font-semibold">
            ${orderBook.spread.toFixed(2)}
          </span>
        </div>
      </div>

      <div className="grid grid-cols-2 gap-4">
        {/* Asks (Sell Orders) */}
        <div>
          <h3 className="text-lg font-semibold text-sell-red mb-3">ASKS (Sell)</h3>
          <div className="space-y-1">
            <div className="grid grid-cols-3 gap-2 text-xs text-gray-400 pb-2 border-b border-gray-700">
              <div>Price</div>
              <div className="text-right">Quantity</div>
              <div className="text-right">Orders</div>
            </div>
            {orderBook.asks.length === 0 ? (
              <div className="text-gray-500 text-sm py-4">No asks</div>
            ) : (
              orderBook.asks.map((ask, idx) => (
                <div
                  key={idx}
                  className="grid grid-cols-3 gap-2 py-1 hover:bg-gray-700 rounded px-2 transition-colors"
                >
                  <div className="text-sell-red font-mono">
                    ${ask.price.toFixed(2)}
                  </div>
                  <div className="text-right text-gray-300">
                    {ask.quantity}
                  </div>
                  <div className="text-right text-gray-500 text-sm">
                    {ask.orders}
                  </div>
                </div>
              ))
            )}
          </div>
        </div>

        {/* Bids (Buy Orders) */}
        <div>
          <h3 className="text-lg font-semibold text-buy-green mb-3">BIDS (Buy)</h3>
          <div className="space-y-1">
            <div className="grid grid-cols-3 gap-2 text-xs text-gray-400 pb-2 border-b border-gray-700">
              <div>Price</div>
              <div className="text-right">Quantity</div>
              <div className="text-right">Orders</div>
            </div>
            {orderBook.bids.length === 0 ? (
              <div className="text-gray-500 text-sm py-4">No bids</div>
            ) : (
              orderBook.bids.map((bid, idx) => (
                <div
                  key={idx}
                  className="grid grid-cols-3 gap-2 py-1 hover:bg-gray-700 rounded px-2 transition-colors"
                >
                  <div className="text-buy-green font-mono">
                    ${bid.price.toFixed(2)}
                  </div>
                  <div className="text-right text-gray-300">
                    {bid.quantity}
                  </div>
                  <div className="text-right text-gray-500 text-sm">
                    {bid.orders}
                  </div>
                </div>
              ))
            )}
          </div>
        </div>
      </div>
    </div>
  )
}

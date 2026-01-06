'use client'

import { useState } from 'react'
import { Order } from '@/types'

interface OrderFormProps {
  symbol: string
  onSubmit: (order: Order) => void
}

export default function OrderForm({ symbol, onSubmit }: OrderFormProps) {
  const [side, setSide] = useState<'BUY' | 'SELL'>('BUY')
  const [type, setType] = useState<'LIMIT' | 'MARKET'>('LIMIT')
  const [price, setPrice] = useState('')
  const [quantity, setQuantity] = useState('')

  const handleSubmit = (e: React.FormEvent) => {
    e.preventDefault()
    
    const order: Order = {
      orderId: Date.now(), // Generate temporary ID
      symbol,
      side,
      type,
      price: type === 'LIMIT' ? parseFloat(price) : undefined,
      quantity: parseInt(quantity)
    }
    
    onSubmit(order)
    
    // Reset form
    setPrice('')
    setQuantity('')
  }

  return (
    <div className="bg-gray-800 rounded-lg p-6">
      <h2 className="text-2xl font-bold mb-4">Place Order</h2>
      
      <form onSubmit={handleSubmit} className="space-y-4">
        {/* Symbol Display */}
        <div>
          <label className="block text-sm font-medium text-gray-400 mb-1">
            Symbol
          </label>
          <div className="text-2xl font-bold text-blue-400">{symbol}</div>
        </div>

        {/* Side Selection */}
        <div>
          <label className="block text-sm font-medium text-gray-400 mb-2">
            Side
          </label>
          <div className="grid grid-cols-2 gap-2">
            <button
              type="button"
              onClick={() => setSide('BUY')}
              className={`py-3 rounded-lg font-semibold transition-colors ${
                side === 'BUY'
                  ? 'bg-buy-green text-white'
                  : 'bg-gray-700 text-gray-400 hover:bg-gray-600'
              }`}
            >
              BUY
            </button>
            <button
              type="button"
              onClick={() => setSide('SELL')}
              className={`py-3 rounded-lg font-semibold transition-colors ${
                side === 'SELL'
                  ? 'bg-sell-red text-white'
                  : 'bg-gray-700 text-gray-400 hover:bg-gray-600'
              }`}
            >
              SELL
            </button>
          </div>
        </div>

        {/* Order Type */}
        <div>
          <label className="block text-sm font-medium text-gray-400 mb-2">
            Order Type
          </label>
          <div className="grid grid-cols-2 gap-2">
            <button
              type="button"
              onClick={() => setType('LIMIT')}
              className={`py-2 rounded-lg font-medium transition-colors ${
                type === 'LIMIT'
                  ? 'bg-blue-600 text-white'
                  : 'bg-gray-700 text-gray-400 hover:bg-gray-600'
              }`}
            >
              LIMIT
            </button>
            <button
              type="button"
              onClick={() => setType('MARKET')}
              className={`py-2 rounded-lg font-medium transition-colors ${
                type === 'MARKET'
                  ? 'bg-blue-600 text-white'
                  : 'bg-gray-700 text-gray-400 hover:bg-gray-600'
              }`}
            >
              MARKET
            </button>
          </div>
        </div>

        {/* Price Input (only for LIMIT orders) */}
        {type === 'LIMIT' && (
          <div>
            <label className="block text-sm font-medium text-gray-400 mb-1">
              Price ($)
            </label>
            <input
              type="number"
              step="0.01"
              value={price}
              onChange={(e) => setPrice(e.target.value)}
              required
              className="w-full px-4 py-2 bg-gray-700 rounded-lg focus:outline-none focus:ring-2 focus:ring-blue-500"
              placeholder="0.00"
            />
          </div>
        )}

        {/* Quantity Input */}
        <div>
          <label className="block text-sm font-medium text-gray-400 mb-1">
            Quantity
          </label>
          <input
            type="number"
            value={quantity}
            onChange={(e) => setQuantity(e.target.value)}
            required
            className="w-full px-4 py-2 bg-gray-700 rounded-lg focus:outline-none focus:ring-2 focus:ring-blue-500"
            placeholder="0"
            min="1"
          />
        </div>

        {/* Submit Button */}
        <button
          type="submit"
          className={`w-full py-3 rounded-lg font-bold text-white transition-colors ${
            side === 'BUY'
              ? 'bg-buy-green hover:bg-green-600'
              : 'bg-sell-red hover:bg-red-600'
          }`}
        >
          {side === 'BUY' ? 'Place Buy Order' : 'Place Sell Order'}
        </button>
      </form>
    </div>
  )
}

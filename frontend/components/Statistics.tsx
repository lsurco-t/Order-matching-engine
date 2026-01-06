'use client'

import { Trade } from '@/types'

interface StatisticsProps {
  trades: Trade[]
}

export default function Statistics({ trades }: StatisticsProps) {
  const totalVolume = trades.reduce((sum, trade) => sum + (trade.price * trade.quantity), 0)
  const totalOrders = trades.length

  return (
    <div className="grid grid-cols-1 md:grid-cols-3 gap-4 mb-6">
      <div className="bg-gray-800 rounded-lg p-6">
        <div className="text-gray-400 text-sm mb-1">Total Trades</div>
        <div className="text-3xl font-bold text-white">{totalOrders}</div>
      </div>
      
      <div className="bg-gray-800 rounded-lg p-6">
        <div className="text-gray-400 text-sm mb-1">Total Volume</div>
        <div className="text-3xl font-bold text-green-400">
          ${totalVolume.toFixed(2)}
        </div>
      </div>
      
      <div className="bg-gray-800 rounded-lg p-6">
        <div className="text-gray-400 text-sm mb-1">Avg Trade Size</div>
        <div className="text-3xl font-bold text-blue-400">
          {totalOrders > 0 
            ? (trades.reduce((sum, t) => sum + t.quantity, 0) / totalOrders).toFixed(0)
            : '0'
          }
        </div>
      </div>
    </div>
  )
}

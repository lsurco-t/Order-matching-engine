'use client'

import { Trade } from '@/types'

interface TradeHistoryProps {
  trades: Trade[]
}

export default function TradeHistory({ trades }: TradeHistoryProps) {
  return (
    <div className="bg-gray-800 rounded-lg p-6">
      <h2 className="text-2xl font-bold mb-4">Trade History</h2>
      
      {trades.length === 0 ? (
        <p className="text-gray-400">No trades executed yet</p>
      ) : (
        <div className="overflow-x-auto">
          <table className="w-full">
            <thead>
              <tr className="text-left text-gray-400 border-b border-gray-700">
                <th className="pb-3">Trade ID</th>
                <th className="pb-3">Symbol</th>
                <th className="pb-3">Price</th>
                <th className="pb-3">Quantity</th>
                <th className="pb-3">Buy Order</th>
                <th className="pb-3">Sell Order</th>
                <th className="pb-3">Time</th>
              </tr>
            </thead>
            <tbody>
              {trades.map((trade) => (
                <tr
                  key={trade.tradeId}
                  className="border-b border-gray-700 hover:bg-gray-700 transition-colors"
                >
                  <td className="py-3 font-mono text-sm">#{trade.tradeId}</td>
                  <td className="py-3 font-semibold text-blue-400">
                    {trade.symbol}
                  </td>
                  <td className="py-3 font-mono">
                    ${trade.price.toFixed(2)}
                  </td>
                  <td className="py-3">{trade.quantity}</td>
                  <td className="py-3 text-buy-green font-mono text-sm">
                    #{trade.buyOrderId}
                  </td>
                  <td className="py-3 text-sell-red font-mono text-sm">
                    #{trade.sellOrderId}
                  </td>
                  <td className="py-3 text-gray-400 text-sm">
                    {new Date(trade.timestamp).toLocaleTimeString()}
                  </td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      )}
    </div>
  )
}

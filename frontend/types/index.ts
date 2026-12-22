export type Side = 'BUY' | 'SELL'
export type OrderType = 'LIMIT' | 'MARKET'
export type TimeInForce = 'GTC' | 'IOC' | 'FOK'

export interface OrderRequest {
  symbol: string
  side: Side
  type: OrderType
  timeInForce: TimeInForce
  price?: number
  quantity: number
}

export interface Trade {
  tradeId: number
  buyOrderId: number
  sellOrderId: number
  aggressor: Side
  price: number
  quantity: number
  symbol: string
  /** nanoseconds since epoch */
  timestamp: number
}

export type OrderStatus = 'FILLED' | 'PARTIALLY_FILLED' | 'RESTING' | 'CANCELLED' | 'KILLED'

export interface OrderResult {
  success: boolean
  status: OrderStatus
  order: {
    orderId: number
    symbol: string
    side: Side
    type: OrderType
    timeInForce: TimeInForce
    price: number
    quantity: number
  }
  trades: Trade[]
  tradesExecuted: number
  filledQuantity: number
  restingQuantity: number
  cancelledQuantity: number
}

export interface PriceLevel {
  price: number
  quantity: number
  orders: number
}

export interface OrderBookData {
  symbol: string
  bids: PriceLevel[]
  asks: PriceLevel[]
}

export interface TradesData {
  symbol: string
  trades: Trade[]
  total: number
  notional: number
}

export interface BenchmarkResult {
  operations: number
  limitOrders: number
  marketOrders: number
  cancels: number
  trades: number
  submittedQuantity: number
  filledQuantity: number
  fillRatio: number
  elapsedMs: number
  throughputPerSec: number
  meanNs: number
  p50Ns: number
  p99Ns: number
  p999Ns: number
  maxNs: number
  histogram: { label: string; upperNs: number; count: number }[]
}

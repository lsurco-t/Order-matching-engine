export interface Order {
  orderId: number
  symbol: string
  side: 'BUY' | 'SELL'
  type: 'LIMIT' | 'MARKET'
  price?: number
  quantity: number
}

export interface Trade {
  tradeId: number
  buyOrderId: number
  sellOrderId: number
  price: number
  quantity: number
  symbol: string
  timestamp: number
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
  spread: number
}

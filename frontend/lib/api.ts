import type { BenchmarkResult, OrderBookData, OrderRequest, OrderResult, TradesData } from '@/types'

// Requests go through the Next.js rewrite in next.config.js to the C++ server on :8080.
const BASE = '/api'

async function call<T>(path: string, init?: RequestInit): Promise<T> {
  const res = await fetch(`${BASE}${path}`, {
    ...init,
    headers: { 'Content-Type': 'application/json', ...(init?.headers ?? {}) },
    cache: 'no-store',
  })
  const text = await res.text()
  let body: unknown = null
  try {
    body = text ? JSON.parse(text) : null
  } catch {
    // The Next.js proxy answers with HTML or plain text when the engine is down.
  }
  if (!res.ok) {
    const message = (body as { error?: string } | null)?.error
    throw new Error(message ?? `The engine answered ${res.status}. Is ./api_server running on port 8080?`)
  }
  return body as T
}

export const api = {
  orderBook: (symbol: string) => call<OrderBookData>(`/orderbook/${symbol}`),
  trades: (symbol: string, limit = 8) => call<TradesData>(`/trades?symbol=${symbol}&limit=${limit}`),
  submitOrder: (order: OrderRequest) => call<OrderResult>('/orders', { method: 'POST', body: JSON.stringify(order) }),
  resetBook: (symbol: string) => call<{ success: boolean }>(`/orderbook/${symbol}`, { method: 'DELETE' }),
  benchmark: (operations: number) =>
    call<BenchmarkResult>('/benchmark', { method: 'POST', body: JSON.stringify({ operations }) }),
}

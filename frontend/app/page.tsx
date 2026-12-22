'use client'

import { useCallback, useEffect, useRef, useState } from 'react'
import Header, { type Mode } from '@/components/Header'
import OrderTicket, { type Feedback } from '@/components/OrderTicket'
import OrderBook from '@/components/OrderBook'
import ExecutionTape from '@/components/ExecutionTape'
import EngineVisualizer from '@/components/EngineVisualizer'
import BenchmarkPanel from '@/components/BenchmarkPanel'
import { api } from '@/lib/api'
import { int, toTick, usd } from '@/lib/format'
import type { OrderBookData, OrderRequest, OrderResult, OrderType, Side, TradesData } from '@/types'

const SYMBOLS = ['AAPL', 'TSLA', 'GOOGL', 'MSFT', 'AMZN', 'META', 'NVDA']

// Where Seed Flow centres its liquidity when a book is empty.
const REFERENCE_PRICE: Record<string, number> = {
  AAPL: 184.2, TSLA: 248.4, GOOGL: 176.8, MSFT: 428.1, AMZN: 192.3, META: 512.5, NVDA: 138.6,
}

const POLL_MS = 1500
const READY: Feedback = { tone: 'neutral', text: 'Ready for price-time execution.' }

function describe(result: OrderResult): Feedback {
  const { order, status, filledQuantity, restingQuantity, cancelledQuantity, trades } = result
  const id = `Order #${order.orderId}`
  const avg = filledQuantity ? trades.reduce((sum, t) => sum + t.price * t.quantity, 0) / filledQuantity : 0
  const fills = `${int(filledQuantity)} sh in ${trades.length} trade${trades.length === 1 ? '' : 's'}, avg ${usd(avg)}`
  switch (status) {
    case 'FILLED':
      return { tone: 'success', text: `${id} filled: ${fills}.` }
    case 'PARTIALLY_FILLED':
      return {
        tone: 'success',
        text: restingQuantity
          ? `${id} partly filled: ${fills}; ${int(restingQuantity)} sh resting at ${usd(order.price)}.`
          : `${id} partly filled: ${fills}; ${int(cancelledQuantity)} sh cancelled (${order.type === 'MARKET' ? 'market' : order.timeInForce}).`,
      }
    case 'RESTING':
      return { tone: 'success', text: `${id} resting: ${int(restingQuantity)} sh at ${usd(order.price)}.` }
    case 'KILLED':
      return { tone: 'neutral', text: `${id} killed (FOK): the book couldn't fill all ${int(order.quantity)} sh at once.` }
    default:
      return { tone: 'neutral', text: `${id} cancelled: nothing in the book to match (${order.type === 'MARKET' ? 'market' : order.timeInForce}).` }
  }
}

export default function Home() {
  const [mode, setMode] = useState<Mode>('trade')
  const [symbol, setSymbol] = useState('AAPL')
  const [book, setBook] = useState<OrderBookData | null>(null)
  const [trades, setTrades] = useState<TradesData | null>(null)
  const [online, setOnline] = useState<boolean | null>(null)
  const [side, setSide] = useState<Side>('BUY')
  const [type, setType] = useState<OrderType>('LIMIT')
  const [price, setPrice] = useState('')
  const [feedback, setFeedback] = useState<Feedback>(READY)
  const [liquidityBusy, setLiquidityBusy] = useState(false)
  const [measuredMeanNs, setMeasuredMeanNs] = useState<number | null>(null)

  const symbolRef = useRef(symbol)
  symbolRef.current = symbol
  const priceTouched = useRef(false)

  const refresh = useCallback(async () => {
    const current = symbolRef.current
    try {
      const [b, t] = await Promise.all([api.orderBook(current), api.trades(current, 8)])
      if (symbolRef.current !== current) return // the user switched symbols meanwhile
      setBook(b)
      setTrades(t)
      setOnline(true)
      return b
    } catch {
      setOnline(false)
    }
  }, [])

  // Poll the selected symbol; refetch right away when it changes.
  useEffect(() => {
    setBook(null)
    setTrades(null)
    priceTouched.current = false
    refresh()
    const timer = setInterval(() => {
      if (!document.hidden) refresh()
    }, POLL_MS)
    return () => clearInterval(timer)
  }, [symbol, refresh])

  const bestBid = book?.bids[0]?.price ?? null
  const bestAsk = book?.asks[0]?.price ?? null

  // Until the user types a price, follow the touch: best ask for a buy, best bid for a sell.
  useEffect(() => {
    if (priceTouched.current) return
    const touch = side === 'BUY' ? bestAsk ?? bestBid : bestBid ?? bestAsk
    setPrice((touch ?? REFERENCE_PRICE[symbol]).toFixed(2))
  }, [side, bestBid, bestAsk, symbol])

  const changeSymbol = (next: string) => {
    if (next === symbol) return
    setSymbol(next)
    setFeedback(READY)
  }

  const pickPrice = (value: number) => {
    priceTouched.current = true
    setType('LIMIT')
    setPrice(value.toFixed(2))
  }

  const submitOrder = async (order: OrderRequest) => {
    if (!Number.isInteger(order.quantity) || order.quantity <= 0) {
      setFeedback({ tone: 'error', text: 'Enter a whole number of shares above 0.' })
      return
    }
    if (order.type === 'LIMIT' && !(order.price && order.price > 0)) {
      setFeedback({ tone: 'error', text: 'A limit order needs a price above $0.' })
      return
    }
    try {
      const result = await api.submitOrder(order)
      setFeedback(describe(result))
      await refresh()
    } catch (e) {
      setFeedback({ tone: 'error', text: (e as Error).message })
    }
  }

  // Seed Flow sends real limit orders to the engine: five levels a side, one to three orders per level.
  const seedFlow = async () => {
    setLiquidityBusy(true)
    try {
      const latest = (await refresh()) ?? book
      const bid = latest?.bids[0]?.price
      const ask = latest?.asks[0]?.price
      let centre = bid !== undefined && ask !== undefined ? (bid + ask) / 2 : bid ?? (ask !== undefined ? ask - 0.05 : REFERENCE_PRICE[symbol])
      centre = Math.floor(toTick(centre) * 100 + 1e-6) / 100
      if (ask !== undefined && centre >= ask) centre = toTick(ask - 0.05)
      let sent = 0
      for (let level = 0; level < 5; level++) {
        const bidPrice = +(centre - 0.05 * level).toFixed(2)
        const askPrice = +(centre + 0.05 * (level + 1)).toFixed(2)
        for (const [s, p] of [['BUY', bidPrice], ['SELL', askPrice]] as const) {
          const count = 1 + Math.floor(Math.random() * 3)
          for (let i = 0; i < count; i++) {
            await api.submitOrder({ symbol, side: s, type: 'LIMIT', timeInForce: 'GTC', price: p, quantity: 10 * (3 + Math.floor(Math.random() * 22)) })
            sent++
          }
        }
      }
      setFeedback({ tone: 'neutral', text: `Seeded ${sent} resting orders around ${usd(centre)}.` })
      await refresh()
    } catch (e) {
      setFeedback({ tone: 'error', text: (e as Error).message })
    } finally {
      setLiquidityBusy(false)
    }
  }

  const resetBook = async () => {
    setLiquidityBusy(true)
    try {
      await api.resetBook(symbol)
      setFeedback({ tone: 'neutral', text: `${symbol} order book cleared. Trades are kept.` })
      await refresh()
    } catch (e) {
      setFeedback({ tone: 'error', text: (e as Error).message })
    } finally {
      setLiquidityBusy(false)
    }
  }

  return (
    <div className="min-h-screen flex flex-col">
      <Header
        mode={mode}
        onModeChange={setMode}
        symbols={SYMBOLS}
        symbol={symbol}
        onSymbolChange={changeSymbol}
        bestBid={bestBid}
        bestAsk={bestAsk}
        tradeCount={trades?.total ?? 0}
        notional={trades?.notional ?? 0}
        online={online}
        measuredMeanNs={measuredMeanNs}
      />

      <main className="flex-1 max-w-[1360px] w-full mx-auto px-page-margin py-gutter-xl">
        {online === false && (
          <p role="alert" className="mb-gutter-lg p-gutter-md rounded border border-dark-error-container bg-dark-surface-container-lowest font-body text-body-md text-dark-on-surface">
            Can&apos;t reach the matching engine. Start it with <code className="font-mono text-mono-md text-dark-primary">make &amp;&amp; ./api_server</code>{' '}
            in the project root; this page reconnects by itself.
          </p>
        )}

        <section
          id="mode-panel-trade"
          role="tabpanel"
          aria-labelledby="mode-tab-trade"
          hidden={mode !== 'trade'}
          className="animate-mode-switch grid grid-cols-1 lg:grid-cols-12 gap-gutter-lg items-start"
        >
          <div className="lg:col-span-4 flex flex-col gap-gutter-lg">
            <OrderTicket
              symbol={symbol}
              side={side}
              onSideChange={(s) => {
                setSide(s)
                priceTouched.current = false
              }}
              type={type}
              onTypeChange={setType}
              price={price}
              onPriceChange={(p) => {
                priceTouched.current = true
                setPrice(p)
              }}
              bestBid={bestBid}
              bestAsk={bestAsk}
              feedback={feedback}
              onSubmit={submitOrder}
            />

            <div className="rounded-md bg-dark-surface-container-lowest border border-dark-outline-variant p-gutter-lg flex items-center justify-between gap-gutter-sm">
              <div>
                <p className="font-label text-label-md text-dark-on-surface">Book liquidity</p>
                <p className="font-body text-body-sm text-dark-on-surface-variant">Seed levels or clear book</p>
              </div>
              <div className="flex items-center gap-gutter-xs">
                <button
                  type="button"
                  onClick={seedFlow}
                  disabled={liquidityBusy}
                  className="px-gutter-md py-gutter-xs rounded border border-dark-outline-variant bg-dark-surface-container-low hover:bg-dark-surface-container-high disabled:opacity-60 font-label text-label-md text-dark-on-surface transition-colors duration-state-change ease-state-change"
                >
                  Seed Flow
                </button>
                <button
                  type="button"
                  onClick={resetBook}
                  disabled={liquidityBusy}
                  className="px-gutter-md py-gutter-xs rounded border border-dark-outline-variant bg-dark-surface-container-low hover:bg-dark-surface-container-high disabled:opacity-60 font-label text-label-md text-dark-on-surface-variant transition-colors duration-state-change ease-state-change"
                >
                  Reset Book
                </button>
              </div>
            </div>
          </div>

          <div className="lg:col-span-8 flex flex-col gap-gutter-lg">
            <OrderBook symbol={symbol} book={book} onPickPrice={pickPrice} />
            <ExecutionTape trades={trades?.trades ?? []} total={trades?.total ?? 0} />
          </div>
        </section>

        <section
          id="mode-panel-engine"
          role="tabpanel"
          aria-labelledby="mode-tab-engine"
          hidden={mode !== 'engine'}
          className="animate-mode-switch"
        >
          <EngineVisualizer />
        </section>

        <section
          id="mode-panel-benchmark"
          role="tabpanel"
          aria-labelledby="mode-tab-benchmark"
          hidden={mode !== 'benchmark'}
          className="animate-mode-switch"
        >
          <BenchmarkPanel onResult={(r) => setMeasuredMeanNs(r.meanNs)} />
        </section>
      </main>
    </div>
  )
}

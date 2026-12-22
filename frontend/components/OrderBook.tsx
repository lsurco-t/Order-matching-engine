'use client'

import type { OrderBookData, PriceLevel } from '@/types'
import { int, usd } from '@/lib/format'

interface OrderBookProps {
  symbol: string
  book: OrderBookData | null
  depth?: number
  /** Clicking a level copies its price into the order ticket */
  onPickPrice: (price: number) => void
}

export default function OrderBook({ symbol, book, depth = 8, onPickPrice }: OrderBookProps) {
  const bids = book?.bids.slice(0, depth) ?? []
  const asks = book?.asks.slice(0, depth) ?? []
  const maxQty = Math.max(1, ...bids.map((l) => l.quantity), ...asks.map((l) => l.quantity))
  const bestBid = bids[0]?.price
  const bestAsk = asks[0]?.price
  const spread = bestBid !== undefined && bestAsk !== undefined ? Math.max(0, bestAsk - bestBid) : null
  const spreadPct = spread !== null && bestAsk ? ((spread / bestAsk) * 100).toFixed(2) : null

  return (
    <article className="rounded-md bg-dark-surface-container-lowest border border-dark-outline-variant p-gutter-xl flex flex-col gap-gutter-lg">
      <header className="flex flex-wrap items-center justify-between gap-gutter-sm pb-gutter-md border-b border-dark-outline-variant">
        <div className="flex items-baseline gap-gutter-md">
          <h2 className="font-title text-title-lg text-dark-on-surface">Order book — {symbol}</h2>
          <span className="font-body text-body-sm text-dark-on-surface-variant">L2 price-level depth</span>
        </div>
        <div className="flex items-center gap-gutter-sm px-gutter-md py-gutter-xs rounded-sm bg-dark-surface-container-low border border-dark-outline-variant">
          <span className="font-label text-label-sm text-dark-on-surface-variant">Spread</span>
          <span className="font-mono text-mono-sm text-dark-on-surface tabular-nums">
            {spread !== null ? `${usd(spread)} (${spreadPct}%)` : '—'}
          </span>
        </div>
      </header>

      <div className="grid grid-cols-1 md:grid-cols-2 gap-gutter-xl">
        <BookSide title="Bid price" side="bid" levels={bids} maxQty={maxQty} onPickPrice={onPickPrice} />
        <BookSide title="Ask price" side="ask" levels={asks} maxQty={maxQty} onPickPrice={onPickPrice} />
      </div>
    </article>
  )
}

function BookSide({
  title,
  side,
  levels,
  maxQty,
  onPickPrice,
}: {
  title: string
  side: 'bid' | 'ask'
  levels: PriceLevel[]
  maxQty: number
  onPickPrice: (price: number) => void
}) {
  const isBid = side === 'bid'
  return (
    <div className="flex flex-col gap-gutter-xs">
      <div className="grid grid-cols-3 px-gutter-sm pb-gutter-xs border-b border-dark-outline-variant">
        <span className={`font-label text-label-sm ${isBid ? 'text-dark-bid' : 'text-dark-ask'}`}>{title}</span>
        <span className="font-label text-label-sm text-dark-on-surface-variant text-right">Size</span>
        <span className="font-label text-label-sm text-dark-on-surface-variant text-right">Orders</span>
      </div>
      {levels.length === 0 ? (
        <p className="py-gutter-lg text-center font-body text-body-sm text-dark-on-surface-variant">
          No resting {isBid ? 'bids' : 'asks'}. Place an order or use Seed Flow.
        </p>
      ) : (
        <ul className="flex flex-col gap-gutter-xs">
          {levels.map((level) => {
            const pct = Math.round((level.quantity / maxQty) * 100)
            return (
              <li key={level.price}>
                <button
                  type="button"
                  onClick={() => onPickPrice(level.price)}
                  aria-label={`${isBid ? 'Bid' : 'Ask'} ${usd(level.price)}, ${int(level.quantity)} shares in ${level.orders} orders. Use this price.`}
                  className="relative w-full overflow-hidden rounded px-gutter-sm py-gutter-xs grid grid-cols-3 items-center text-left hover:bg-dark-surface-container-low transition-colors duration-state-change ease-state-change"
                >
                  <span
                    aria-hidden="true"
                    className={`absolute inset-y-0 opacity-35 transition-all duration-depth-update ease-depth-update ${
                      isBid ? 'right-0 bg-dark-bid-container' : 'left-0 bg-dark-ask-container'
                    }`}
                    style={{ width: `${pct}%` }}
                  />
                  <span className={`relative font-mono text-mono-md tabular-nums ${isBid ? 'text-dark-bid' : 'text-dark-ask'}`}>
                    {usd(level.price)}
                  </span>
                  <span className="relative font-mono text-mono-md text-dark-on-surface text-right tabular-nums">{int(level.quantity)}</span>
                  <span className="relative font-mono text-mono-sm text-dark-on-surface-variant text-right tabular-nums">{level.orders}</span>
                </button>
              </li>
            )
          })}
        </ul>
      )}
    </div>
  )
}

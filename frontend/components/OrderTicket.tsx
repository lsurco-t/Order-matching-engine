'use client'

import { useState } from 'react'
import type { OrderRequest, OrderType, Side, TimeInForce } from '@/types'
import { usd } from '@/lib/format'

export interface Feedback {
  tone: 'neutral' | 'success' | 'error'
  text: string
}

interface OrderTicketProps {
  symbol: string
  side: Side
  onSideChange: (side: Side) => void
  type: OrderType
  onTypeChange: (type: OrderType) => void
  price: string
  onPriceChange: (price: string) => void
  bestBid: number | null
  bestAsk: number | null
  feedback: Feedback
  onSubmit: (order: OrderRequest) => Promise<void>
}

const QTY_PRESETS = [25, 100, 250, 500]

export default function OrderTicket(props: OrderTicketProps) {
  const { symbol, side, onSideChange, type, onTypeChange, price, onPriceChange, bestBid, bestAsk, feedback, onSubmit } = props
  const [quantity, setQuantity] = useState('100')
  const [tif, setTif] = useState<TimeInForce>('GTC')
  const [busy, setBusy] = useState(false)

  const isBuy = side === 'BUY'
  const isMarket = type === 'MARKET'
  // A market order never rests, so good-till-cancelled doesn't apply to it.
  const effectiveTif: TimeInForce = isMarket && tif === 'GTC' ? 'IOC' : tif

  const qty = Number(quantity)
  const limitPrice = Number(price)
  const marketRef = isBuy ? bestAsk : bestBid
  const notional = isMarket
    ? marketRef !== null && qty > 0
      ? `≈ ${usd(qty * marketRef)}`
      : 'Market best'
    : qty > 0 && limitPrice > 0
      ? usd(qty * limitPrice)
      : '—'

  const submit = async (event: React.FormEvent) => {
    event.preventDefault()
    if (busy) return
    setBusy(true)
    try {
      await onSubmit({
        symbol,
        side,
        type,
        timeInForce: effectiveTif,
        price: isMarket ? undefined : limitPrice,
        quantity: qty,
      })
    } finally {
      setBusy(false)
    }
  }

  const sideButton = (value: Side, label: string) => {
    const active = side === value
    const activeTone = value === 'BUY' ? 'bg-dark-bid text-dark-on-bid' : 'bg-dark-ask text-dark-on-ask'
    return (
      <button
        type="button"
        aria-pressed={active}
        onClick={() => onSideChange(value)}
        className={`py-gutter-sm rounded font-label text-label-lg transition-colors duration-state-change ease-state-change ${
          active ? activeTone : 'text-dark-on-surface-variant hover:text-dark-on-surface'
        }`}
      >
        {label}
      </button>
    )
  }

  const typeButton = (value: OrderType) => {
    const active = type === value
    return (
      <button
        type="button"
        aria-pressed={active}
        onClick={() => onTypeChange(value)}
        className={`py-gutter-xs rounded font-mono text-mono-sm border transition-colors duration-state-change ease-state-change ${
          active
            ? 'bg-dark-surface-container-high border-dark-outline-variant text-dark-on-surface'
            : 'border-transparent text-dark-on-surface-variant hover:text-dark-on-surface'
        }`}
      >
        {value}
      </button>
    )
  }

  const feedbackTone =
    feedback.tone === 'error' ? 'text-dark-error' : feedback.tone === 'success' ? 'text-dark-on-surface' : 'text-dark-on-surface-variant'

  return (
    <article className="rounded-md bg-dark-surface-container-lowest border border-dark-outline-variant p-gutter-xl flex flex-col gap-gutter-lg">
      <header className="flex items-center justify-between gap-gutter-sm pb-gutter-md border-b border-dark-outline-variant">
        <div>
          <h2 className="font-title text-title-lg text-dark-on-surface">Order ticket</h2>
          <p className="font-body text-body-sm text-dark-on-surface-variant">Direct engine submission</p>
        </div>
        <span className="px-gutter-sm py-gutter-xs rounded-sm bg-dark-surface-container-low border border-dark-outline-variant font-mono text-mono-md text-dark-primary">
          {symbol}
        </span>
      </header>

      <form onSubmit={submit} className="flex flex-col gap-gutter-lg" noValidate>
        <div role="group" aria-label="Side" className="grid grid-cols-2 gap-gutter-xs p-gutter-xs rounded bg-dark-surface-container-low border border-dark-outline-variant">
          {sideButton('BUY', 'Buy')}
          {sideButton('SELL', 'Sell')}
        </div>

        <div className="grid grid-cols-2 gap-gutter-md">
          <div className="flex flex-col gap-gutter-xs">
            <span id="type-label" className="font-label text-label-md text-dark-on-surface-variant">Type</span>
            <div role="group" aria-labelledby="type-label" className="grid grid-cols-2 gap-gutter-xs p-gutter-xs rounded bg-dark-surface-container-low border border-dark-outline-variant">
              {typeButton('LIMIT')}
              {typeButton('MARKET')}
            </div>
          </div>
          <div className="flex flex-col gap-gutter-xs">
            <label htmlFor="tif-select" className="font-label text-label-md text-dark-on-surface-variant">Time in force</label>
            <select
              id="tif-select"
              value={effectiveTif}
              onChange={(e) => setTif(e.target.value as TimeInForce)}
              title="GTC rests in the book · IOC fills what it can now · FOK fills all at once or nothing"
              className="w-full rounded border border-dark-outline-variant bg-dark-surface-container-low px-gutter-md py-gutter-sm font-mono text-mono-md text-dark-on-surface focus:border-dark-primary focus:ring-1 focus:ring-dark-primary"
            >
              <option value="GTC" disabled={isMarket}>GTC</option>
              <option value="IOC">IOC</option>
              <option value="FOK">FOK</option>
            </select>
          </div>
        </div>

        <div className="flex flex-col gap-gutter-xs">
          <div className="flex items-center justify-between">
            <label htmlFor="order-price" className="font-label text-label-md text-dark-on-surface-variant">Limit price (USD)</label>
            <span className="font-body text-body-sm text-dark-on-surface-variant">{isMarket ? 'Best available' : 'Click book row'}</span>
          </div>
          <input
            id="order-price"
            type="number"
            step="0.01"
            min="0.01"
            inputMode="decimal"
            value={isMarket ? '' : price}
            placeholder={isMarket ? 'Market' : '0.00'}
            disabled={isMarket}
            onChange={(e) => onPriceChange(e.target.value)}
            className="w-full rounded border border-dark-outline-variant bg-dark-surface-container-low px-gutter-md py-gutter-sm font-mono text-mono-md text-dark-on-surface tabular-nums placeholder:text-dark-on-surface-variant disabled:opacity-60 focus:border-dark-primary focus:ring-1 focus:ring-dark-primary transition-colors duration-state-change ease-state-change"
          />
        </div>

        <div className="flex flex-col gap-gutter-xs">
          <label htmlFor="order-qty" className="font-label text-label-md text-dark-on-surface-variant">Quantity (shares)</label>
          <input
            id="order-qty"
            type="number"
            min="1"
            step="1"
            inputMode="numeric"
            value={quantity}
            onChange={(e) => setQuantity(e.target.value)}
            className="w-full rounded border border-dark-outline-variant bg-dark-surface-container-low px-gutter-md py-gutter-sm font-mono text-mono-md text-dark-on-surface tabular-nums focus:border-dark-primary focus:ring-1 focus:ring-dark-primary transition-colors duration-state-change ease-state-change"
          />
          <div className="grid grid-cols-4 gap-gutter-xs pt-gutter-xs">
            {QTY_PRESETS.map((q) => (
              <button
                key={q}
                type="button"
                aria-pressed={quantity === String(q)}
                onClick={() => setQuantity(String(q))}
                className={`py-gutter-xs rounded border font-mono text-mono-sm transition-colors duration-state-change ease-state-change ${
                  quantity === String(q)
                    ? 'border-dark-outline bg-dark-surface-container-high text-dark-on-surface'
                    : 'border-dark-outline-variant bg-dark-surface-container-low hover:bg-dark-surface-container-high text-dark-on-surface-variant'
                }`}
              >
                {q}
              </button>
            ))}
          </div>
        </div>

        <div className="p-gutter-md rounded bg-dark-surface-container-low border border-dark-outline-variant flex items-center justify-between">
          <span className="font-label text-label-md text-dark-on-surface-variant">Estimated notional</span>
          <span className="font-mono text-mono-md text-dark-on-surface tabular-nums">{notional}</span>
        </div>

        <footer className="pt-gutter-sm border-t border-dark-outline-variant flex flex-col gap-gutter-sm">
          <button
            type="submit"
            disabled={busy}
            className={`w-full inline-flex items-center justify-center px-gutter-lg py-gutter-md rounded font-label text-label-lg hover:opacity-95 disabled:opacity-60 focus-visible:outline focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-dark-primary transition-colors duration-state-change ease-state-change ${
              isBuy ? 'bg-dark-bid text-dark-on-bid' : 'bg-dark-ask text-dark-on-ask'
            }`}
          >
            {busy ? 'Sending…' : isBuy ? 'Place Buy Order' : 'Place Sell Order'}
          </button>
          <p role="status" aria-live="polite" className={`font-body text-body-sm text-center ${feedbackTone}`}>
            {feedback.text}
          </p>
        </footer>
      </form>
    </article>
  )
}

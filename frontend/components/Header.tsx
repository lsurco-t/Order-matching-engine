'use client'

import { useRef } from 'react'
import { duration, int, usd } from '@/lib/format'

export type Mode = 'trade' | 'engine' | 'benchmark'

const MODES: { id: Mode; label: string; icon: string }[] = [
  { id: 'trade', label: 'Trade', icon: 'candlestick_chart' },
  { id: 'engine', label: 'Matching Engine', icon: 'account_tree' },
  { id: 'benchmark', label: 'Benchmark', icon: 'speed' },
]

interface HeaderProps {
  mode: Mode
  onModeChange: (mode: Mode) => void
  symbols: string[]
  symbol: string
  onSymbolChange: (symbol: string) => void
  bestBid: number | null
  bestAsk: number | null
  tradeCount: number
  notional: number
  online: boolean | null
  /** mean latency from the last benchmark run, in ns */
  measuredMeanNs: number | null
}

export default function Header(props: HeaderProps) {
  const { mode, onModeChange, symbols, symbol, onSymbolChange, bestBid, bestAsk, tradeCount, notional, online, measuredMeanNs } = props
  const tabRefs = useRef<(HTMLButtonElement | null)[]>([])
  const spread = bestBid !== null && bestAsk !== null ? Math.max(0, bestAsk - bestBid) : null

  // Arrow keys move between tabs, as in the WAI-ARIA tabs pattern.
  const onTabKey = (event: React.KeyboardEvent, index: number) => {
    const step = event.key === 'ArrowRight' ? 1 : event.key === 'ArrowLeft' ? -1 : 0
    if (!step) return
    event.preventDefault()
    const next = (index + step + MODES.length) % MODES.length
    onModeChange(MODES[next].id)
    tabRefs.current[next]?.focus()
  }

  return (
    <header className="sticky top-0 z-30 bg-dark-surface-container-lowest border-b border-dark-outline-variant">
      <div className="max-w-[1360px] mx-auto px-page-margin py-gutter-md flex flex-wrap items-center justify-between gap-gutter-lg">
        <div className="flex items-center gap-gutter-md">
          <div className="w-8 h-8 rounded bg-dark-primary-container text-dark-on-primary-container border border-dark-primary flex items-center justify-center shrink-0">
            <span className="material-symbols-outlined !text-title-lg" aria-hidden="true">query_stats</span>
          </div>
          <div className="flex flex-wrap items-baseline gap-gutter-md">
            <h1 className="font-display text-headline-lg text-dark-on-surface leading-none">OrderFlow</h1>
            <span className="hidden sm:inline-flex items-center gap-gutter-xs px-gutter-sm py-gutter-xs rounded-sm bg-dark-surface-container-low border border-dark-outline-variant font-mono text-mono-sm text-dark-primary">
              C++20 · Price-Time FIFO
              {measuredMeanNs !== null && <span title="Mean latency per operation from the last benchmark run">· {duration(measuredMeanNs)}</span>}
            </span>
            <span className="inline-flex items-center gap-gutter-xs font-label text-label-sm text-dark-on-surface-variant" role="status">
              <span
                className={`w-2 h-2 rounded-full ${online === null ? 'bg-dark-outline' : online ? 'bg-dark-primary' : 'bg-dark-error'}`}
                aria-hidden="true"
              />
              {online === null ? 'Connecting…' : online ? 'Engine online' : 'Engine offline'}
            </span>
          </div>
        </div>

        <div role="tablist" aria-label="Workspace modes" className="inline-flex items-center p-gutter-xs rounded bg-dark-surface-container-low border border-dark-outline-variant gap-gutter-xs">
          {MODES.map((m, i) => {
            const active = m.id === mode
            return (
              <button
                key={m.id}
                ref={(el) => {
                  tabRefs.current[i] = el
                }}
                role="tab"
                id={`mode-tab-${m.id}`}
                aria-selected={active}
                aria-controls={`mode-panel-${m.id}`}
                tabIndex={active ? 0 : -1}
                onClick={() => onModeChange(m.id)}
                onKeyDown={(e) => onTabKey(e, i)}
                className={`inline-flex items-center gap-gutter-xs px-gutter-md py-gutter-xs rounded font-label text-label-lg transition-colors duration-state-change ease-state-change ${
                  active
                    ? 'bg-dark-surface-container-high text-dark-on-surface border border-dark-outline-variant'
                    : 'text-dark-on-surface-variant hover:text-dark-on-surface border border-transparent'
                }`}
              >
                <span className={`material-symbols-outlined !text-title-md ${active ? 'text-dark-primary' : ''}`} aria-hidden="true">
                  {m.icon}
                </span>
                {m.label}
              </button>
            )
          })}
        </div>
      </div>

      <div className="bg-dark-surface border-t border-dark-outline-variant">
        <div className="max-w-[1360px] mx-auto px-page-margin py-gutter-sm flex flex-wrap items-center justify-between gap-gutter-md">
          <nav aria-label="Ticker symbols" className="flex flex-wrap items-center gap-gutter-xs">
            {symbols.map((s) => {
              const active = s === symbol
              return (
                <button
                  key={s}
                  type="button"
                  aria-pressed={active}
                  onClick={() => onSymbolChange(s)}
                  className={`px-gutter-md py-gutter-xs rounded-full font-mono text-mono-sm border transition-colors duration-state-change ease-state-change ${
                    active
                      ? 'bg-dark-surface-container-high text-dark-primary border-dark-primary'
                      : 'bg-dark-surface-container-lowest text-dark-on-surface-variant border-dark-outline-variant hover:text-dark-on-surface'
                  }`}
                >
                  {s}
                </button>
              )
            })}
          </nav>

          <dl className="flex flex-wrap items-center gap-gutter-xl">
            <Kpi label="Best bid" value={bestBid !== null ? usd(bestBid) : '—'} tone="text-dark-bid" />
            <Kpi label="Best ask" value={bestAsk !== null ? usd(bestAsk) : '—'} tone="text-dark-ask" />
            <Kpi label="Spread" value={spread !== null ? usd(spread) : '—'} />
            <Kpi label="Trades" value={int(tradeCount)} />
            <Kpi label="Volume" value={usd(notional)} tone="text-dark-primary" />
          </dl>
        </div>
      </div>
    </header>
  )
}

function Kpi({ label, value, tone = 'text-dark-on-surface' }: { label: string; value: string; tone?: string }) {
  return (
    <div className="flex items-baseline gap-gutter-sm">
      <dt className="font-label text-label-sm text-dark-on-surface-variant">{label}</dt>
      <dd className={`font-mono text-mono-md tabular-nums ${tone}`}>{value}</dd>
    </div>
  )
}

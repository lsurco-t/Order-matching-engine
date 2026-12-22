'use client'

import type { Trade } from '@/types'
import { clock, int, usd } from '@/lib/format'

export default function ExecutionTape({ trades, total }: { trades: Trade[]; total: number }) {
  return (
    <article className="rounded-md bg-dark-surface-container-lowest border border-dark-outline-variant p-gutter-xl flex flex-col gap-gutter-md">
      <header className="flex items-center justify-between gap-gutter-sm">
        <div>
          <h2 className="font-title text-title-lg text-dark-on-surface">Execution tape</h2>
          <p className="font-body text-body-sm text-dark-on-surface-variant">Matched fills ordered newest first</p>
        </div>
        <span className="font-mono text-mono-sm text-dark-on-surface-variant tabular-nums whitespace-nowrap">
          {trades.length < total ? `${trades.length} of ${int(total)} fills` : `${trades.length} recent fills`}
        </span>
      </header>

      <div className="w-full overflow-x-auto rounded border border-dark-outline-variant">
        <table className="w-full text-left border-collapse">
          <thead className="bg-dark-surface-container-low border-b border-dark-outline-variant">
            <tr>
              <th scope="col" className="px-gutter-lg py-gutter-sm font-label text-label-md text-dark-on-surface-variant">Time</th>
              <th scope="col" className="px-gutter-lg py-gutter-sm font-label text-label-md text-dark-on-surface-variant">Aggressor</th>
              <th scope="col" className="px-gutter-lg py-gutter-sm font-label text-label-md text-dark-on-surface-variant text-right">Price</th>
              <th scope="col" className="px-gutter-lg py-gutter-sm font-label text-label-md text-dark-on-surface-variant text-right">Quantity</th>
              <th scope="col" className="px-gutter-lg py-gutter-sm font-label text-label-md text-dark-on-surface-variant text-right">Match ID</th>
            </tr>
          </thead>
          <tbody className="divide-y divide-dark-outline-variant">
            {trades.length === 0 ? (
              <tr>
                <td colSpan={5} className="px-gutter-lg py-gutter-xl text-center font-body text-body-sm text-dark-on-surface-variant">
                  No fills yet. Trades appear here when an incoming order crosses the book.
                </td>
              </tr>
            ) : (
              trades.map((t) => (
                <tr key={t.tradeId} className="hover:bg-dark-surface-container-low transition-colors duration-state-change ease-state-change">
                  <td className="px-gutter-lg py-gutter-sm font-mono text-mono-md text-dark-on-surface-variant tabular-nums whitespace-nowrap">{clock(t.timestamp)}</td>
                  <td className={`px-gutter-lg py-gutter-sm font-label text-label-md ${t.aggressor === 'BUY' ? 'text-dark-bid' : 'text-dark-ask'}`}>{t.aggressor === 'BUY' ? 'Buy' : 'Sell'}</td>
                  <td className="px-gutter-lg py-gutter-sm font-mono text-mono-md text-dark-on-surface text-right tabular-nums">{usd(t.price)}</td>
                  <td className="px-gutter-lg py-gutter-sm font-mono text-mono-md text-dark-on-surface text-right tabular-nums">{int(t.quantity)}</td>
                  <td
                    className="px-gutter-lg py-gutter-sm font-mono text-mono-sm text-dark-on-surface-variant text-right tabular-nums"
                    title={`Buy order #${t.buyOrderId} · sell order #${t.sellOrderId}`}
                  >
                    M-{t.tradeId}
                  </td>
                </tr>
              ))
            )}
          </tbody>
        </table>
      </div>
    </article>
  )
}

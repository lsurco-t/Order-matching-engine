'use client'

import { useState } from 'react'
import type { BenchmarkResult } from '@/types'
import { api } from '@/lib/api'
import { duration, int } from '@/lib/format'

const PRESETS = [
  { operations: 1000, title: '1,000-operation burst', detail: '60% limit · 30% market · 10% cancel' },
  { operations: 10000, title: '10,000-operation stress test', detail: 'Same mix, 10× the flow' },
  { operations: 50000, title: '50,000-operation throughput', detail: 'Same mix, deeper book over the run' },
]

interface BenchmarkPanelProps {
  onResult: (result: BenchmarkResult) => void
}

export default function BenchmarkPanel({ onResult }: BenchmarkPanelProps) {
  const [selected, setSelected] = useState(PRESETS[0].operations)
  const [running, setRunning] = useState(false)
  const [result, setResult] = useState<BenchmarkResult | null>(null)
  const [error, setError] = useState('')
  const [lastRun, setLastRun] = useState<Record<number, number>>({})

  const run = async () => {
    setRunning(true)
    setError('')
    try {
      const r = await api.benchmark(selected)
      setResult(r)
      setLastRun((prev) => ({ ...prev, [selected]: r.elapsedMs }))
      onResult(r)
    } catch (e) {
      setError((e as Error).message)
    } finally {
      setRunning(false)
    }
  }

  // Log scale: the fast buckets hold thousands of operations, the tail only dozens.
  const maxLog = Math.log10(1 + Math.max(1, ...(result?.histogram.map((b) => b.count) ?? [1])))
  const barTone = (i: number) =>
    i <= 1 ? 'bg-dark-primary' : i === 2 ? 'bg-dark-primary-container' : i === 3 ? 'bg-dark-secondary-container' : 'bg-dark-secondary'

  return (
    <div className="grid grid-cols-1 lg:grid-cols-12 gap-gutter-lg items-start">
      <article className="lg:col-span-4 rounded-md bg-dark-surface-container-lowest border border-dark-outline-variant p-gutter-xl flex flex-col gap-gutter-lg">
        <header>
          <h2 className="font-title text-title-lg text-dark-on-surface">Load simulator</h2>
          <p className="font-body text-body-sm text-dark-on-surface-variant">Benchmark matching throughput &amp; tail latency</p>
        </header>

        <fieldset className="flex flex-col gap-gutter-sm">
          <legend className="font-label text-label-md text-dark-on-surface-variant mb-gutter-sm">Workload preset</legend>
          {PRESETS.map((p) => {
            const active = p.operations === selected
            const ms = lastRun[p.operations]
            return (
              <button
                key={p.operations}
                type="button"
                aria-pressed={active}
                onClick={() => setSelected(p.operations)}
                className={`text-left p-gutter-md rounded border flex items-center justify-between gap-gutter-md transition-colors duration-state-change ease-state-change ${
                  active ? 'border-dark-primary bg-dark-surface-container-high' : 'border-dark-outline-variant bg-dark-surface-container-low hover:bg-dark-surface-container-high'
                }`}
              >
                <div>
                  <p className="font-title text-title-md text-dark-on-surface">{p.title}</p>
                  <p className="font-body text-body-sm text-dark-on-surface-variant">{p.detail}</p>
                </div>
                <span
                  className={`font-mono text-mono-sm tabular-nums whitespace-nowrap ${active ? 'text-dark-primary' : 'text-dark-on-surface-variant'}`}
                  title={ms !== undefined ? 'Wall time of the last run' : undefined}
                >
                  {ms !== undefined ? `${ms.toFixed(1)} ms` : 'not run'}
                </span>
              </button>
            )
          })}
        </fieldset>

        <button
          type="button"
          onClick={run}
          disabled={running}
          className="w-full inline-flex items-center justify-center gap-gutter-sm px-gutter-lg py-gutter-md rounded bg-dark-primary text-dark-on-primary font-label text-label-lg hover:opacity-95 disabled:opacity-60 transition-colors duration-state-change ease-state-change"
        >
          <span className="material-symbols-outlined !text-title-md" aria-hidden="true">bolt</span>
          {running ? 'Running…' : `Run ${int(selected)}-Operation Burst`}
        </button>
        <p className="font-body text-body-sm text-dark-on-surface-variant" role="status" aria-live="polite">
          {error ? (
            <span className="text-dark-error">{error}</span>
          ) : (
            'Runs inside the C++ server on a separate engine instance, so the live books are untouched.'
          )}
        </p>
      </article>

      <div className="lg:col-span-8 flex flex-col gap-gutter-lg">
        <div className="grid grid-cols-2 md:grid-cols-4 gap-gutter-lg">
          <Tile label="Throughput" value={result ? int(result.throughputPerSec) : '—'} unit={result ? 'ops/s' : undefined} tone="text-dark-primary" />
          <Tile label="Mean latency" value={result ? duration(result.meanNs) : '—'} />
          <Tile label="P99 latency" value={result ? duration(result.p99Ns) : '—'} tone="text-dark-secondary" />
          <Tile label="Fill ratio" value={result ? `${(result.fillRatio * 100).toFixed(1)}%` : '—'} />
        </div>

        <article className="rounded-md bg-dark-surface-container-lowest border border-dark-outline-variant p-gutter-xl flex flex-col gap-gutter-lg">
          <header className="flex flex-wrap items-baseline justify-between gap-gutter-sm">
            <div>
              <h3 className="font-title text-title-lg text-dark-on-surface">Order match latency distribution</h3>
              <p className="font-body text-body-sm text-dark-on-surface-variant">Time per operation, measured with std::chrono::steady_clock · log scale</p>
            </div>
            <span className="font-mono text-mono-sm text-dark-on-surface-variant">std::map levels · FIFO list per price</span>
          </header>

          {result ? (
            <>
              <div className="grid grid-cols-6 gap-gutter-md items-end h-40 pt-gutter-lg border-b border-dark-outline-variant pb-gutter-sm" role="img"
                aria-label={`Latency histogram: ${result.histogram.map((b) => `${b.label} ${b.count}`).join(', ')}`}>
                {result.histogram.map((b, i) => (
                  <div key={b.label} className="flex flex-col items-center gap-gutter-xs h-full justify-end" title={`${int(b.count)} operations`}>
                    <span className="font-mono text-mono-sm text-dark-on-surface-variant tabular-nums">{int(b.count)}</span>
                    <div
                      className={`w-full rounded-t-sm transition-all duration-depth-update ease-depth-update ${barTone(i)}`}
                      style={{ height: `${b.count ? Math.max(2, (Math.log10(1 + b.count) / maxLog) * 100) : 0}%` }}
                    />
                    <span className="font-mono text-mono-sm text-dark-on-surface-variant tabular-nums whitespace-nowrap">{b.label}</span>
                  </div>
                ))}
              </div>
              <p className="font-body text-body-sm text-dark-on-surface-variant">
                {int(result.operations)} operations ({int(result.limitOrders)} limit, {int(result.marketOrders)} market, {int(result.cancels)} cancel) in{' '}
                {result.elapsedMs.toFixed(2)} ms · {int(result.trades)} trades · median {duration(result.p50Ns)}, p99.9 {duration(result.p999Ns)}, max{' '}
                {duration(result.maxNs)}. Times include the clock reads around each call.
              </p>
            </>
          ) : (
            <p className="py-gutter-xl text-center font-body text-body-md text-dark-on-surface-variant">
              Pick a preset and run it to measure this machine. Nothing here is estimated.
            </p>
          )}
        </article>
      </div>
    </div>
  )
}

function Tile({ label, value, unit, tone = 'text-dark-on-surface' }: { label: string; value: string; unit?: string; tone?: string }) {
  return (
    <div className="rounded-md bg-dark-surface-container-lowest border border-dark-outline-variant p-gutter-lg flex flex-col gap-gutter-xs">
      <span className="font-label text-label-sm text-dark-on-surface-variant">{label}</span>
      <span className={`font-mono text-mono-lg tabular-nums whitespace-nowrap ${tone}`}>
        {value}
        {unit && <span className="font-mono text-mono-sm text-dark-on-surface-variant"> {unit}</span>}
      </span>
    </div>
  )
}

'use client'

import { useState } from 'react'

type QueueState = 'next' | 'waiting' | 'filled' | 'partial'

interface Step {
  remaining: number
  trace: string[]
  levels: { price: string; status: string; orders: { id: string; qty: number; time: string; state: QueueState }[] }[]
}

// A worked example of the engine's matching loop (MatchingEngine::matchOrder):
// best price level first, then strict arrival order inside each level.
const SCENARIO: Step[] = [
  {
    remaining: 150,
    trace: ['Incoming buy 150 @ $184.30 LIMIT arrives at 14:25:14.002'],
    levels: [
      { price: '$184.20', status: 'Ready', orders: [{ id: '#ORD-401', qty: 60, time: '14:20:01.012', state: 'next' }, { id: '#ORD-402', qty: 40, time: '14:20:04.380', state: 'waiting' }] },
      { price: '$184.25', status: 'Queued', orders: [{ id: '#ORD-408', qty: 80, time: '14:21:12.110', state: 'waiting' }] },
      { price: '$184.30', status: 'Queued', orders: [{ id: '#ORD-415', qty: 100, time: '14:22:05.901', state: 'waiting' }] },
    ],
  },
  {
    remaining: 90,
    trace: ['Incoming buy 150 @ $184.30 LIMIT arrives at 14:25:14.002', 'Matched 60 sh @ $184.20 against #ORD-401 (FIFO #1)'],
    levels: [
      { price: '$184.20', status: 'Matching', orders: [{ id: '#ORD-401', qty: 0, time: '14:20:01.012', state: 'filled' }, { id: '#ORD-402', qty: 40, time: '14:20:04.380', state: 'next' }] },
      { price: '$184.25', status: 'Queued', orders: [{ id: '#ORD-408', qty: 80, time: '14:21:12.110', state: 'waiting' }] },
      { price: '$184.30', status: 'Queued', orders: [{ id: '#ORD-415', qty: 100, time: '14:22:05.901', state: 'waiting' }] },
    ],
  },
  {
    remaining: 50,
    trace: [
      'Incoming buy 150 @ $184.30 LIMIT arrives at 14:25:14.002',
      'Matched 60 sh @ $184.20 against #ORD-401 (FIFO #1)',
      'Matched 40 sh @ $184.20 against #ORD-402 ($184.20 level exhausted)',
    ],
    levels: [
      { price: '$184.20', status: 'Exhausted', orders: [{ id: '#ORD-401', qty: 0, time: '14:20:01.012', state: 'filled' }, { id: '#ORD-402', qty: 0, time: '14:20:04.380', state: 'filled' }] },
      { price: '$184.25', status: 'Matching', orders: [{ id: '#ORD-408', qty: 80, time: '14:21:12.110', state: 'next' }] },
      { price: '$184.30', status: 'Queued', orders: [{ id: '#ORD-415', qty: 100, time: '14:22:05.901', state: 'waiting' }] },
    ],
  },
  {
    remaining: 0,
    trace: [
      'Incoming buy 150 @ $184.30 LIMIT arrives at 14:25:14.002',
      'Matched 60 sh @ $184.20 against #ORD-401 (FIFO #1)',
      'Matched 40 sh @ $184.20 against #ORD-402 ($184.20 level exhausted)',
      'Matched final 50 sh @ $184.25 against #ORD-408 (30 sh left resting)',
    ],
    levels: [
      { price: '$184.20', status: 'Exhausted', orders: [{ id: '#ORD-401', qty: 0, time: '14:20:01.012', state: 'filled' }, { id: '#ORD-402', qty: 0, time: '14:20:04.380', state: 'filled' }] },
      { price: '$184.25', status: 'Partial', orders: [{ id: '#ORD-408', qty: 30, time: '14:21:12.110', state: 'partial' }] },
      { price: '$184.30', status: 'Untouched', orders: [{ id: '#ORD-415', qty: 100, time: '14:22:05.901', state: 'waiting' }] },
    ],
  },
]

const CHIP: Record<QueueState, string> = {
  waiting: 'bg-dark-surface-container border-dark-outline-variant text-dark-on-surface',
  next: 'bg-dark-secondary-container border-dark-secondary text-dark-on-secondary-container',
  filled: 'bg-dark-surface-container border-dark-outline-variant text-dark-on-surface-variant opacity-50 line-through',
  partial: 'bg-dark-ask-container border-dark-ask text-dark-on-ask-container',
}

const STATE_LABEL: Record<QueueState, string> = {
  waiting: 'waiting',
  next: 'next to match',
  filled: 'filled',
  partial: 'partly filled',
}

export default function EngineVisualizer() {
  const [step, setStep] = useState(0)
  const s = SCENARIO[step]

  return (
    <div className="flex flex-col gap-gutter-lg">
      <div className="rounded-md bg-dark-surface-container-lowest border border-dark-outline-variant p-gutter-xl flex flex-wrap items-center justify-between gap-gutter-lg">
        <div>
          <h2 className="font-headline text-headline-md text-dark-on-surface">Price-time priority (FIFO) visualizer</h2>
          <p className="font-body text-body-md text-dark-on-surface-variant max-w-[720px]">
            Step through how an incoming aggressive order sweeps the best price levels and drains resting orders in strict arrival
            order. This is a worked example of the engine&apos;s matching loop, not the live book.
          </p>
        </div>
        <div className="flex items-center gap-gutter-sm">
          <button
            type="button"
            onClick={() => setStep((step + 1) % SCENARIO.length)}
            className="inline-flex items-center gap-gutter-xs px-gutter-lg py-gutter-sm rounded bg-dark-primary text-dark-on-primary font-label text-label-lg hover:opacity-95 transition-colors duration-state-change ease-state-change"
          >
            <span className="material-symbols-outlined !text-title-md" aria-hidden="true">skip_next</span>
            {step === SCENARIO.length - 1 ? 'Start Over' : 'Step Next Match'}
          </button>
          <button
            type="button"
            onClick={() => setStep(0)}
            className="inline-flex items-center gap-gutter-xs px-gutter-lg py-gutter-sm rounded border border-dark-outline-variant bg-dark-surface-container-low hover:bg-dark-surface-container-high font-label text-label-lg text-dark-on-surface transition-colors duration-state-change ease-state-change"
          >
            Reset Scenario
          </button>
        </div>
      </div>

      <div className="grid grid-cols-1 lg:grid-cols-12 gap-gutter-lg items-start">
        <article className="lg:col-span-4 rounded-md bg-dark-surface-container-lowest border border-dark-outline-variant p-gutter-xl flex flex-col gap-gutter-lg">
          <header className="flex items-center justify-between">
            <span className="font-label text-label-md text-dark-on-surface-variant">Incoming order</span>
            <span className="px-gutter-sm py-gutter-xs rounded-sm bg-dark-surface-container-low border border-dark-outline-variant font-mono text-mono-sm text-dark-secondary">
              Step {step + 1} of {SCENARIO.length}
            </span>
          </header>

          <div className="p-gutter-lg rounded bg-dark-surface-container-low border border-dark-outline-variant flex flex-col gap-gutter-sm">
            <div className="flex items-baseline justify-between">
              <span className="font-mono text-mono-md text-dark-bid">Buy LIMIT</span>
              <span className="font-mono text-mono-sm text-dark-on-surface-variant">#ORD-9012</span>
            </div>
            <div className="flex flex-wrap items-baseline justify-between gap-gutter-sm">
              <span className="font-mono text-mono-lg text-dark-on-surface tabular-nums">$184.30</span>
              <span className="font-mono text-mono-lg text-dark-primary tabular-nums">{s.remaining} sh remaining</span>
            </div>
          </div>

          <div className="flex flex-col gap-gutter-xs">
            <span className="font-label text-label-md text-dark-on-surface-variant">Engine trace</span>
            <ol className="flex flex-col gap-gutter-xs font-mono text-mono-sm tabular-nums" aria-live="polite">
              {s.trace.map((line, i) => (
                <li key={line} className="p-gutter-sm rounded bg-dark-surface-container-low border border-dark-outline-variant text-dark-on-surface">
                  <span className="text-dark-primary">{i + 1}.</span> {line}
                </li>
              ))}
            </ol>
          </div>
        </article>

        <article className="lg:col-span-8 rounded-md bg-dark-surface-container-lowest border border-dark-outline-variant p-gutter-xl flex flex-col gap-gutter-lg">
          <header>
            <h3 className="font-title text-title-lg text-dark-on-surface">Resting ask queue (best price first, then arrival time)</h3>
            <p className="font-body text-body-sm text-dark-on-surface-variant">Orders at the same price level are matched strictly left-to-right (FIFO)</p>
          </header>

          <div className="flex flex-col gap-gutter-md">
            {s.levels.map((level) => (
              <div key={level.price} className="p-gutter-md rounded border border-dark-outline-variant bg-dark-surface-container-low flex flex-col gap-gutter-sm">
                <div className="flex items-center justify-between">
                  <span className="font-mono text-mono-md text-dark-ask tabular-nums">{level.price}</span>
                  <span className="font-label text-label-sm text-dark-on-surface-variant">{level.status}</span>
                </div>
                <ul className="flex flex-wrap items-center gap-gutter-sm">
                  {level.orders.map((o) => (
                    <li
                      key={o.id}
                      aria-label={`${o.id}, ${o.qty} shares, ${STATE_LABEL[o.state]}`}
                      className={`px-gutter-md py-gutter-sm rounded border flex flex-col gap-gutter-xs transition-colors duration-depth-update ease-depth-update ${CHIP[o.state]}`}
                    >
                      <div className="flex items-center justify-between gap-gutter-md">
                        <span className="font-mono text-mono-sm">{o.id}</span>
                        <span className="font-mono text-mono-sm tabular-nums">{o.qty} sh</span>
                      </div>
                      <span className="font-mono text-mono-sm tabular-nums opacity-80">{o.time}</span>
                    </li>
                  ))}
                </ul>
              </div>
            ))}
          </div>
        </article>
      </div>
    </div>
  )
}

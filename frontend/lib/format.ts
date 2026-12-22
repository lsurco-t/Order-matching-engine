export const usd = (value: number) =>
  '$' + value.toLocaleString('en-US', { minimumFractionDigits: 2, maximumFractionDigits: 2 })

export const int = (value: number) => Math.round(value).toLocaleString('en-US')

/** Nanosecond epoch timestamp → local HH:MM:SS.mmm */
export function clock(ns: number) {
  const date = new Date(Math.floor(ns / 1e6))
  const pad = (n: number, width = 2) => String(n).padStart(width, '0')
  return `${pad(date.getHours())}:${pad(date.getMinutes())}:${pad(date.getSeconds())}.${pad(date.getMilliseconds(), 3)}`
}

/** Nanoseconds → microseconds: "0.24 µs", "4.2 µs", "1,250 µs" */
export function duration(ns: number) {
  const us = ns / 1000
  if (us < 10) return `${us.toFixed(2)} µs`
  if (us < 1000) return `${us.toFixed(1)} µs`
  return `${Math.round(us).toLocaleString('en-US')} µs`
}

/** Snap a price to the 0.05 tick used by the demo liquidity. */
export const toTick = (price: number) => Math.round(price * 20) / 20

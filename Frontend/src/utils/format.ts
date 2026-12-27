import type { Resolution } from '../types/api'

const dateFormat = new Intl.DateTimeFormat(undefined, { dateStyle: 'medium', timeStyle: 'short' })

export function formatDate(value: string | null): string {
  return value ? dateFormat.format(new Date(value)) : '–'
}

/** The ids are long UUIDs. The first part is enough to tell runs apart. */
export function shortId(id: string): string {
  return id.slice(0, 8)
}

export function formatNumber(value: number, digits = 0): string {
  return value.toLocaleString('en-US', { minimumFractionDigits: digits, maximumFractionDigits: digits })
}

export function formatMs(value: number | null): string {
  return value === null ? '–' : `${formatNumber(value, 2)} ms`
}

export function formatPercent(value: number): string {
  const sign = value > 0 ? '+' : ''
  return `${sign}${formatNumber(value, 1)}%`
}

export function formatMegabytes(bytes: number | null): string {
  return bytes === null ? '–' : `${formatNumber(bytes / 1024 / 1024, 1)} MB`
}

export function formatDuration(milliseconds: number): string {
  if (milliseconds < 1000) {
    return `${formatNumber(milliseconds)} ms`
  }
  const seconds = milliseconds / 1000
  return seconds < 60 ? `${formatNumber(seconds, 1)} s` : `${Math.floor(seconds / 60)} min ${Math.floor(seconds % 60)} s`
}

export function formatResolution({ width, height }: Resolution): string {
  return `${width} × ${height}`
}

/** Turns "PBRScene" into "PBR Scene" and "DirectX11" into "DirectX 11". */
export function formatName(name: string): string {
  return name.replace(/([A-Za-z])(Scene$|\d+$)/, '$1 $2')
}

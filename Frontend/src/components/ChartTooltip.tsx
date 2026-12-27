import { formatMs } from '../utils/format'

interface Entry {
  name?: unknown
  value?: unknown
  color?: string
}

interface Props {
  active?: boolean
  title: string
  entries: readonly Entry[]
}

/** Tooltip for charts that show times in milliseconds. */
export default function ChartTooltip({ active, title, entries }: Props) {
  const values = entries.filter((entry) => typeof entry.value === 'number')
  if (!active || values.length === 0) {
    return null
  }
  return (
    <div className="chart-tooltip">
      <p className="muted">{title}</p>
      {values.map((entry) => (
        <p key={String(entry.name)}>
          <span className="line-key" style={{ background: entry.color }} />
          <strong>{formatMs(entry.value as number)}</strong> <span className="muted">{String(entry.name)}</span>
        </p>
      ))}
    </div>
  )
}

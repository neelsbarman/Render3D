import { Link } from 'react-router-dom'
import Panel from '../../components/Panel'
import type { BenchmarkComparison, BenchmarkSummary } from '../../types/api'
import { formatDate, formatMegabytes, formatMs, formatNumber, formatPercent } from '../../utils/format'
import HistoryChart from './HistoryChart'

interface Row {
  label: string
  getValue: (summary: BenchmarkSummary) => number | null
  format: (value: number) => string
  higherIsBetter?: boolean
}

const rows: Row[] = [
  {
    label: 'Average FPS',
    getValue: (summary) => summary.averageFps,
    format: (value) => formatNumber(value, 1),
    higherIsBetter: true,
  },
  { label: 'Average frame time', getValue: (summary) => summary.averageFrameTimeMs, format: formatMs },
  { label: '95th percentile frame time', getValue: (summary) => summary.p95FrameTimeMs, format: formatMs },
  { label: 'CPU time', getValue: (summary) => summary.cpuFrameTimeMs, format: formatMs },
  { label: 'GPU time', getValue: (summary) => summary.gpuFrameTimeMs, format: formatMs },
  { label: 'Draw calls', getValue: (summary) => summary.drawCalls, format: formatNumber },
  { label: 'GPU resources', getValue: (summary) => summary.memoryBytes, format: formatMegabytes },
]

export default function ComparisonResult({ comparison }: { comparison: BenchmarkComparison }) {
  const { baseline, current } = comparison

  return (
    <>
      <Verdict comparison={comparison} />
      <Panel title={`${baseline.engineVersion} compared with ${current.engineVersion}`}>
        <div className="table-scroll">
          <table>
            <thead>
              <tr>
                <th>Metric</th>
                <th className="number">{baseline.engineVersion}</th>
                <th className="number">{current.engineVersion}</th>
                <th className="number">Change</th>
              </tr>
            </thead>
            <tbody>
              {rows.map((row) => (
                <ComparisonRow key={row.label} row={row} baseline={baseline} current={current} />
              ))}
            </tbody>
          </table>
        </div>
        <p className="muted table-note">
          Runs: <Link to={`/test-runs/${baseline.runId}`}>{formatDate(baseline.completedAt)}</Link> and{' '}
          <Link to={`/test-runs/${current.runId}`}>{formatDate(current.completedAt)}</Link>. Every value is the median of
          all trials.
        </p>
      </Panel>
      <HistoryChart comparison={comparison} />
    </>
  )
}

function Verdict({ comparison }: { comparison: BenchmarkComparison }) {
  const { baseline, current, frameTimeChangePercent: change, allowedRegressionPercent: allowed } = comparison
  const difference = formatNumber(Math.abs(change), 1)

  if (comparison.isRegression) {
    return (
      <p className="verdict verdict-bad" role="status">
        <strong>✕ Performance regression.</strong> Version {current.engineVersion} needs {difference}% more time per frame
        than {baseline.engineVersion}. Allowed are {allowed}%.
      </p>
    )
  }
  return (
    <p className="verdict verdict-good" role="status">
      <strong>✓ No performance regression.</strong> Version {current.engineVersion} needs {difference}%{' '}
      {change > 0 ? 'more' : 'less'} time per frame than {baseline.engineVersion}. Allowed are {allowed}% more.
    </p>
  )
}

interface ComparisonRowProps {
  row: Row
  baseline: BenchmarkSummary
  current: BenchmarkSummary
}

function ComparisonRow({ row, baseline, current }: ComparisonRowProps) {
  const before = row.getValue(baseline)
  const after = row.getValue(current)
  return (
    <tr>
      <td>{row.label}</td>
      <td className="number">{before === null ? '–' : row.format(before)}</td>
      <td className="number">{after === null ? '–' : row.format(after)}</td>
      <td className="number">
        <Change before={before} after={after} higherIsBetter={row.higherIsBetter ?? false} />
      </td>
    </tr>
  )
}

/** Changes below this are normal variation between two measurements. */
const noisePercent = 2

function Change({ before, after, higherIsBetter }: { before: number | null; after: number | null; higherIsBetter: boolean }) {
  if (!before || after === null) {
    return <>–</>
  }
  const change = (100 * (after - before)) / before
  if (Math.abs(change) < noisePercent) {
    return <span className="muted">{formatPercent(change)}</span>
  }
  const isBetter = change > 0 === higherIsBetter
  return (
    <span className={isBetter ? 'change change-better' : 'change change-worse'}>
      {change > 0 ? '▲' : '▼'} {formatPercent(change)} {isBetter ? 'better' : 'worse'}
    </span>
  )
}

import {
  CartesianGrid,
  Legend,
  Line,
  LineChart,
  ReferenceLine,
  ResponsiveContainer,
  Tooltip,
  XAxis,
  YAxis,
} from 'recharts'
import { axisLabelStyle, axisStyle, seriesColors } from '../../components/chartStyle'
import ChartTooltip from '../../components/ChartTooltip'
import Panel from '../../components/Panel'
import type { BenchmarkComparison } from '../../types/api'
import { formatDate, formatMs } from '../../utils/format'

/** Frame times of all runs of both versions, oldest first. */
export default function HistoryChart({ comparison }: { comparison: BenchmarkComparison }) {
  const { baseline, current, history } = comparison
  const limit = baseline.averageFrameTimeMs * (1 + comparison.allowedRegressionPercent / 100)

  const rows = history.map((run, index) => ({
    number: index + 1,
    date: formatDate(run.completedAt),
    baseline: run.engineVersion === baseline.engineVersion ? run.averageFrameTimeMs : null,
    current: run.engineVersion === current.engineVersion ? run.averageFrameTimeMs : null,
  }))

  return (
    <Panel title="Frame time history" description="Average frame time of every run in milliseconds, lower is better">
      <ResponsiveContainer width="100%" height={300}>
        <LineChart data={rows} margin={{ top: 8, right: 24, bottom: 16, left: 0 }}>
          <CartesianGrid stroke="var(--grid)" vertical={false} />
          <XAxis
            {...axisStyle}
            dataKey="number"
            padding={{ left: 24, right: 24 }}
            label={{ value: 'Run, oldest first', position: 'insideBottom', offset: -8, ...axisLabelStyle }}
          />
          <YAxis {...axisStyle} width={48} />
          <Tooltip
            content={({ active, label, payload }) => (
              <ChartTooltip active={active} title={rows[Number(label) - 1]?.date ?? ''} entries={payload} />
            )}
          />
          <Legend verticalAlign="top" align="left" height={32} itemSorter={null} />
          <ReferenceLine
            y={limit}
            ifOverflow="extendDomain"
            stroke="var(--text-muted)"
            strokeWidth={1.5}
            strokeDasharray="6 4"
            label={{ value: `Allowed limit ${formatMs(limit)}`, position: 'insideTopRight', ...axisLabelStyle }}
          />
          <HistoryLine dataKey="baseline" name={baseline.engineVersion} color={seriesColors[0]} />
          <HistoryLine dataKey="current" name={current.engineVersion} color={seriesColors[1]} />
        </LineChart>
      </ResponsiveContainer>

      <details>
        <summary>Show as table</summary>
        <table>
          <thead>
            <tr>
              <th>Run</th>
              <th>Date</th>
              <th>Version</th>
              <th className="number">Frame time</th>
            </tr>
          </thead>
          <tbody>
            {history.map((run, index) => (
              <tr key={run.runId}>
                <td>{index + 1}</td>
                <td>{formatDate(run.completedAt)}</td>
                <td>{run.engineVersion}</td>
                <td className="number">{formatMs(run.averageFrameTimeMs)}</td>
              </tr>
            ))}
          </tbody>
        </table>
      </details>
    </Panel>
  )
}

function HistoryLine({ dataKey, name, color }: { dataKey: string; name: string; color: string }) {
  return (
    <Line
      dataKey={dataKey}
      name={name}
      stroke={color}
      strokeWidth={2}
      connectNulls
      dot={{ r: 4, fill: color, stroke: 'var(--panel)', strokeWidth: 2 }}
      isAnimationActive={false}
    />
  )
}

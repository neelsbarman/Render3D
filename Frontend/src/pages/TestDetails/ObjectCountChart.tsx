import { CartesianGrid, Legend, Line, LineChart, ResponsiveContainer, Tooltip, XAxis, YAxis } from 'recharts'
import { axisLabelStyle, axisStyle, seriesColors } from '../../components/chartStyle'
import ChartTooltip from '../../components/ChartTooltip'
import Panel from '../../components/Panel'
import type { BenchmarkMetric } from '../../types/api'
import { formatNumber } from '../../utils/format'

/** Shows how the frame time grows with the size of the scene. The values are in the metrics table. */
export default function ObjectCountChart({ stages }: { stages: BenchmarkMetric[] }) {
  const rows = [...stages].sort((first, second) => first.objectCount - second.objectCount)
  const counts = rows.map((row) => row.objectCount)

  return (
    <Panel title="Frame time by number of objects" description="Average in milliseconds, lower is better">
      <ResponsiveContainer width="100%" height={260}>
        <LineChart data={rows} margin={{ top: 8, right: 24, bottom: 16, left: 0 }}>
          <CartesianGrid stroke="var(--grid)" vertical={false} />
          <XAxis
            {...axisStyle}
            dataKey="objectCount"
            type="number"
            scale="log"
            domain={['dataMin', 'dataMax']}
            ticks={counts}
            tickFormatter={(count: number) => formatNumber(count)}
            label={{ value: 'Objects (logarithmic)', position: 'insideBottom', offset: -8, ...axisLabelStyle }}
          />
          <YAxis {...axisStyle} width={48} />
          <Tooltip
            content={({ active, label, payload }) => (
              <ChartTooltip active={active} title={`${formatNumber(Number(label))} objects`} entries={payload} />
            )}
          />
          <Legend verticalAlign="top" align="left" height={32} itemSorter={null} />
          <StageLine dataKey="averageFrameTimeMs" name="Frame time" color={seriesColors[0]} />
          <StageLine dataKey="cpuFrameTimeMs" name="CPU time" color={seriesColors[1]} />
          <StageLine dataKey="gpuFrameTimeMs" name="GPU time" color={seriesColors[2]} />
        </LineChart>
      </ResponsiveContainer>
    </Panel>
  )
}

function StageLine({ dataKey, name, color }: { dataKey: string; name: string; color: string }) {
  return (
    <Line
      dataKey={dataKey}
      name={name}
      stroke={color}
      strokeWidth={2}
      dot={{ r: 4, fill: color, stroke: 'var(--panel)', strokeWidth: 2 }}
      isAnimationActive={false}
    />
  )
}

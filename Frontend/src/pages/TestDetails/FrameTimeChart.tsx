import { useState } from 'react'
import { CartesianGrid, Legend, Line, LineChart, ResponsiveContainer, Tooltip, XAxis, YAxis } from 'recharts'
import { axisLabelStyle, axisStyle, seriesColors } from '../../components/chartStyle'
import ChartTooltip from '../../components/ChartTooltip'
import ErrorMessage from '../../components/ErrorMessage'
import Panel from '../../components/Panel'
import { useApi } from '../../hooks/useApi'
import { artifactPath, artifactUrl } from '../../services/api'
import type { Artifact, FrameSamples } from '../../types/api'
import { getFolderName } from './artifactFolder'

/** Shows every measured frame. An average alone would hide stuttering. */
export default function FrameTimeChart({ files }: { files: Artifact[] }) {
  const [fileId, setFileId] = useState(files[0].id)
  const { data, error, isLoading } = useApi<FrameSamples>(artifactPath(fileId))

  const selection = files.length > 1 && (
    <label className="inline-field">
      Measurement
      <select value={fileId} onChange={(event) => setFileId(event.target.value)}>
        {files.map((file) => (
          <option key={file.id} value={file.id}>
            {getFolderName(file)}
          </option>
        ))}
      </select>
    </label>
  )

  return (
    <Panel title="Time of every frame" description="In milliseconds, lower is better" actions={selection}>
      <ErrorMessage message={error} />
      {data && (
        <div className={isLoading ? 'refreshing' : undefined}>
          <SampleChart data={data} />
        </div>
      )}
      <a href={artifactUrl(fileId)} target="_blank" rel="noreferrer">
        Show the values
      </a>
    </Panel>
  )
}

function SampleChart({ data }: { data: FrameSamples }) {
  const { frameTimeMs, cpuTimeMs, gpuTimeMs } = data.samples
  const rows = frameTimeMs.map((frameTime, index) => ({
    frame: index + 1,
    frameTime,
    cpuTime: cpuTimeMs[index],
    gpuTime: gpuTimeMs[index],
  }))

  return (
    <ResponsiveContainer width="100%" height={280}>
      <LineChart data={rows} margin={{ top: 8, right: 16, bottom: 16, left: 0 }}>
        <CartesianGrid stroke="var(--grid)" vertical={false} />
        <XAxis
          {...axisStyle}
          dataKey="frame"
          type="number"
          domain={[0, rows.length]}
          label={{ value: 'Frame', position: 'insideBottom', offset: -8, ...axisLabelStyle }}
        />
        <YAxis {...axisStyle} width={48} />
        <Tooltip
          content={({ active, label, payload }) => (
            <ChartTooltip active={active} title={`Frame ${label}`} entries={payload} />
          )}
        />
        <Legend verticalAlign="top" align="left" height={32} iconType="plainline" itemSorter={null} />
        <SampleLine dataKey="frameTime" name="Frame time" color={seriesColors[0]} />
        <SampleLine dataKey="cpuTime" name="CPU time" color={seriesColors[1]} />
        {gpuTimeMs.length > 0 && <SampleLine dataKey="gpuTime" name="GPU time" color={seriesColors[2]} />}
      </LineChart>
    </ResponsiveContainer>
  )
}

function SampleLine({ dataKey, name, color }: { dataKey: string; name: string; color: string }) {
  return (
    <Line dataKey={dataKey} name={name} stroke={color} strokeWidth={2} dot={false} isAnimationActive={false} />
  )
}

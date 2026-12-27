import Panel from '../../components/Panel'
import type { Artifact, BenchmarkMetric, TestRun } from '../../types/api'
import { formatMegabytes, formatMs, formatNumber, formatPercent } from '../../utils/format'
import FrameTimeChart from './FrameTimeChart'
import ObjectCountChart from './ObjectCountChart'

interface Props {
  run: TestRun
  metrics: BenchmarkMetric[]
  artifacts: Artifact[]
}

export default function PerformanceMetrics({ run, metrics, artifacts }: Props) {
  const stressStages = metrics.filter((metric) => !metric.isTrial)
  const sampleFiles = artifacts.filter((artifact) => artifact.fileName === 'metrics.json')

  return (
    <>
      <Panel title="Performance metrics" description={describeChange(run)}>
        <MetricsTable metrics={metrics} />
      </Panel>
      {stressStages.length > 1 && <ObjectCountChart stages={stressStages} />}
      {sampleFiles.length > 0 && <FrameTimeChart files={sampleFiles} />}
    </>
  )
}

function describeChange(run: TestRun): string | undefined {
  if (run.frameTimeChangePercent === null) {
    return undefined
  }
  const limit = run.configuration.performance?.maxRegressionPercent
  return `Frame time compared with the baseline: ${formatPercent(run.frameTimeChangePercent)} (allowed: +${limit}%).`
}

function MetricsTable({ metrics }: { metrics: BenchmarkMetric[] }) {
  return (
    <div className="table-scroll">
      <table>
        <thead>
          <tr>
            <th>Stage</th>
            <th className="number">FPS</th>
            <th className="number">Frame time</th>
            <th className="number">95th percentile</th>
            <th className="number">CPU time</th>
            <th className="number">GPU time</th>
            <th className="number">Draw calls</th>
            <th className="number">Objects</th>
            <th className="number">GPU resources</th>
          </tr>
        </thead>
        <tbody>
          {metrics.map((metric) => (
            <tr key={metric.stage}>
              <td>{metric.stage}</td>
              <td className="number">{formatNumber(metric.averageFps, 1)}</td>
              <td className="number">{formatMs(metric.averageFrameTimeMs)}</td>
              <td className="number">{formatMs(metric.p95FrameTimeMs)}</td>
              <td className="number">{formatMs(metric.cpuFrameTimeMs)}</td>
              <td className="number">{formatMs(metric.gpuFrameTimeMs)}</td>
              <td className="number">{formatNumber(metric.drawCalls)}</td>
              <td className="number">{formatNumber(metric.objectCount)}</td>
              <td className="number">{formatMegabytes(metric.memoryBytes)}</td>
            </tr>
          ))}
        </tbody>
      </table>
    </div>
  )
}

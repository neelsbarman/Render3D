import { useState } from 'react'
import ErrorMessage from '../../components/ErrorMessage'
import { useApi } from '../../hooks/useApi'
import type { BenchmarkComparison as Comparison, BenchmarkWorkload } from '../../types/api'
import { formatName, formatResolution } from '../../utils/format'
import ComparisonResult from './ComparisonResult'

export default function BenchmarkComparison() {
  const { data: workloads, error, isLoading } = useApi<BenchmarkWorkload[]>('/benchmarks/workloads')
  const comparable = workloads?.filter((workload) => workload.engineVersions.length > 1) ?? []

  return (
    <>
      <header className="page-header">
        <div>
          <h1>Benchmark comparison</h1>
          <p className="muted">Compares the newest results of two engine versions under the same conditions.</p>
        </div>
      </header>
      <ErrorMessage message={error} />
      {isLoading && <p className="muted">Loading…</p>}
      {workloads && comparable.length === 0 && (
        <p className="empty">
          There is nothing to compare yet. Run the Performance Benchmark with two engine versions, using the same scene,
          graphics API and resolution.
        </p>
      )}
      {comparable.length > 0 && <ComparisonView workloads={comparable} />}
    </>
  )
}

function ComparisonView({ workloads }: { workloads: BenchmarkWorkload[] }) {
  const [index, setIndex] = useState(0)
  const [versions, setVersions] = useState(getNewestVersions(workloads[0]))

  const workload = workloads[index]
  const query = new URLSearchParams({
    baselineVersion: versions.baseline,
    currentVersion: versions.current,
    scene: workload.scene,
    graphicsApi: workload.graphicsApi,
    agentId: workload.agentId,
    width: String(workload.width),
    height: String(workload.height),
  })
  const { data, error, isLoading } = useApi<Comparison>(`/benchmarks/compare?${query}`)

  function selectWorkload(newIndex: number) {
    setIndex(newIndex)
    setVersions(getNewestVersions(workloads[newIndex]))
  }

  return (
    <>
      <div className="filters">
        <label>
          Workload
          <select value={index} onChange={(event) => selectWorkload(Number(event.target.value))}>
            {workloads.map((option, optionIndex) => (
              <option key={optionIndex} value={optionIndex}>
                {formatName(option.scene)}, {formatName(option.graphicsApi)}, {formatResolution(option)} (
                {option.agentName})
              </option>
            ))}
          </select>
        </label>
        <VersionSelect
          label="Baseline version"
          value={versions.baseline}
          options={workload.engineVersions}
          onChange={(baseline) => setVersions({ ...versions, baseline })}
        />
        <VersionSelect
          label="Compared version"
          value={versions.current}
          options={workload.engineVersions}
          onChange={(current) => setVersions({ ...versions, current })}
        />
      </div>
      <ErrorMessage message={error} />
      {versions.baseline === versions.current ? (
        <p className="empty">Select two different versions.</p>
      ) : (
        data && (
          <div className={isLoading ? 'refreshing' : undefined}>
            <ComparisonResult comparison={data} />
          </div>
        )
      )}
    </>
  )
}

/** The backend sorts the versions, so the newest ones are at the end. */
function getNewestVersions({ engineVersions }: BenchmarkWorkload) {
  return { baseline: engineVersions.at(-2)!, current: engineVersions.at(-1)! }
}

interface VersionSelectProps {
  label: string
  value: string
  options: string[]
  onChange: (version: string) => void
}

function VersionSelect({ label, value, options, onChange }: VersionSelectProps) {
  return (
    <label>
      {label}
      <select value={value} onChange={(event) => onChange(event.target.value)}>
        {options.map((version) => (
          <option key={version}>{version}</option>
        ))}
      </select>
    </label>
  )
}

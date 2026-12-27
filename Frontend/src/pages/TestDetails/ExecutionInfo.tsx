import type { ReactNode } from 'react'
import Panel from '../../components/Panel'
import type { TestRun } from '../../types/api'
import { formatDate, formatDuration, formatMegabytes, formatName, formatResolution } from '../../utils/format'

export default function ExecutionInfo({ run }: { run: TestRun }) {
  const { environment } = run
  const duration =
    run.startedAt && run.completedAt ? new Date(run.completedAt).getTime() - new Date(run.startedAt).getTime() : null

  return (
    <Panel title="Execution">
      <dl className="info-grid">
        <Info label="Run ID">{run.id}</Info>
        <Info label="Engine version">
          {run.engineVersion}
          {environment && ` (${environment.buildType})`}
        </Info>
        <Info label="Resolution">{formatResolution(run)}</Info>
        <Info label="Test machine">{run.agentName ?? 'Not assigned yet'}</Info>
        <Info label="Created">{formatDate(run.createdAt)}</Info>
        <Info label="Duration">{duration === null ? '–' : formatDuration(duration)}</Info>
        <Info label="Graphics API">{environment?.apiVersion ?? formatName(run.graphicsApi)}</Info>
        {environment && (
          <>
            <Info label="GPU">{environment.gpuName}</Info>
            <Info label="Driver">{environment.driverVersion}</Info>
            <Info label="Operating system">{environment.operatingSystem}</Info>
          </>
        )}
        {run.peakMemoryBytes !== null && <Info label="Peak memory">{formatMegabytes(run.peakMemoryBytes)}</Info>}
        {run.exitCode !== null && <Info label="Exit code">{run.exitCode}</Info>}
        {run.updateBaseline && <Info label="Baseline">Results were requested as the new baseline</Info>}
      </dl>
    </Panel>
  )
}

function Info({ label, children }: { label: string; children: ReactNode }) {
  return (
    <div>
      <dt>{label}</dt>
      <dd>{children}</dd>
    </div>
  )
}

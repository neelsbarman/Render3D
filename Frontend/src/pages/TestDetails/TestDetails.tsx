import { useState } from 'react'
import { Link, useParams } from 'react-router-dom'
import ErrorMessage from '../../components/ErrorMessage'
import Panel from '../../components/Panel'
import StatusBadge from '../../components/StatusBadge'
import { useApi } from '../../hooks/useApi'
import { cancelTestRun } from '../../services/api'
import type { Artifact, BenchmarkMetric, TestResult, TestRun, VisualComparison } from '../../types/api'
import { formatName, shortId } from '../../utils/format'
import ArtifactList from './ArtifactList'
import ExecutionInfo from './ExecutionInfo'
import LogViewer from './LogViewer'
import PerformanceMetrics from './PerformanceMetrics'
import ResultTable from './ResultTable'
import VisualResult from './VisualResult'

const refreshMs = 2000

export default function TestDetails() {
  const { id } = useParams()
  // With the key, React starts from scratch when the user goes from one run to another.
  return <RunDetails key={id} id={id!} />
}

function RunDetails({ id }: { id: string }) {
  const [isFinished, setIsFinished] = useState(false)
  const { data: run, error, isLoading, reload } = useApi<TestRun>(`/test-runs/${id}`, isFinished ? 0 : refreshMs)

  // Stop asking for updates as soon as nothing can change anymore.
  if (run && !isFinished && run.completedAt) {
    setIsFinished(true)
  }

  if (!run) {
    return isLoading ? <p className="muted">Loading…</p> : <ErrorMessage message={error} />
  }

  return (
    <>
      <header className="page-header">
        <div>
          <p className="muted">
            <Link to="/test-runs">Test runs</Link> / {shortId(run.id)}
          </p>
          <h1>
            {formatName(run.scene)}, {formatName(run.graphicsApi)} <StatusBadge status={run.status} />
          </h1>
          <p className="muted">{run.testSuite}</p>
        </div>
        {!run.completedAt && <CancelButton id={run.id} onCancelled={reload} />}
      </header>
      <ErrorMessage message={error} />
      {run.errorMessage && <p className="error-message">{run.errorMessage}</p>}

      <ExecutionInfo run={run} />
      {run.completedAt ? <RunResults run={run} /> : <Progress run={run} />}
    </>
  )
}

function Progress({ run }: { run: TestRun }) {
  return (
    <p className="empty" role="status">
      {run.status === 'Queued'
        ? 'Waiting for a test machine. This page updates by itself.'
        : `The test is running on ${run.agentName}. The results appear here when it is finished.`}
    </p>
  )
}

function RunResults({ run }: { run: TestRun }) {
  const results = useApi<TestResult[]>(`/test-runs/${run.id}/results`)
  const comparisons = useApi<VisualComparison[]>(`/test-runs/${run.id}/comparisons`)
  const metrics = useApi<BenchmarkMetric[]>(`/test-runs/${run.id}/metrics`)
  const artifacts = useApi<Artifact[]>(`/test-runs/${run.id}/artifacts`)

  const logs = artifacts.data?.filter((artifact) => artifact.artifactType === 'Log') ?? []

  return (
    <>
      <ErrorMessage message={results.error ?? comparisons.error ?? metrics.error ?? artifacts.error} />

      {results.data && results.data.length > 0 && (
        <Panel title="Test results">
          <ResultTable results={results.data} />
        </Panel>
      )}
      {comparisons.data?.map((comparison) => (
        <VisualResult key={comparison.actualArtifactId} comparison={comparison} />
      ))}
      {metrics.data && metrics.data.length > 0 && (
        <PerformanceMetrics run={run} metrics={metrics.data} artifacts={artifacts.data ?? []} />
      )}
      {logs.length > 0 && <LogViewer logs={logs} />}
      {artifacts.data && artifacts.data.length > 0 && <ArtifactList artifacts={artifacts.data} />}
    </>
  )
}

function CancelButton({ id, onCancelled }: { id: string; onCancelled: () => void }) {
  const [isCancelling, setIsCancelling] = useState(false)
  const [error, setError] = useState<string | null>(null)

  async function cancel() {
    setIsCancelling(true)
    setError(null)
    try {
      await cancelTestRun(id)
      onCancelled()
    } catch (reason) {
      setError(reason instanceof Error ? reason.message : 'The run could not be cancelled.')
      setIsCancelling(false)
    }
  }

  return (
    <div>
      <button type="button" onClick={cancel} disabled={isCancelling}>
        {isCancelling ? 'Cancelling…' : 'Cancel run'}
      </button>
      <ErrorMessage message={error} />
    </div>
  )
}

import { Link } from 'react-router-dom'
import ErrorMessage from '../../components/ErrorMessage'
import Panel from '../../components/Panel'
import StatTile from '../../components/StatTile'
import TestRunTable from '../../components/TestRunTable'
import { useApi } from '../../hooks/useApi'
import type { Agent, DashboardSummary } from '../../types/api'
import { formatNumber } from '../../utils/format'
import AgentTable from './AgentTable'
import RegressionList from './RegressionList'

const refreshMs = 5000

export default function Dashboard() {
  const summary = useApi<DashboardSummary>('/dashboard/summary', refreshMs)
  const agents = useApi<Agent[]>('/agents', refreshMs)

  return (
    <>
      <header className="page-header">
        <h1>Overview</h1>
        <Link className="button" to="/new-test">
          New test
        </Link>
      </header>
      <ErrorMessage message={summary.error ?? agents.error} />

      {summary.isLoading && <p className="muted">Loading…</p>}
      {summary.data && <SummaryPanels summary={summary.data} />}

      {agents.data && (
        <Panel title="Test machines">
          {agents.data.length > 0 ? (
            <AgentTable agents={agents.data} />
          ) : (
            <p className="empty">No agent has registered yet. Start the QA agent on a machine with a GPU.</p>
          )}
        </Panel>
      )}
    </>
  )
}

function SummaryPanels({ summary }: { summary: DashboardSummary }) {
  return (
    <>
      <div className="stat-row">
        <StatTile label="Test runs" value={formatNumber(summary.totalRuns)} note={`${summary.activeRuns} in progress`} />
        <StatTile label="Passed" value={formatNumber(summary.passedRuns)} />
        <StatTile label="Failed" value={formatNumber(summary.failedRuns)} />
        <StatTile
          label="Average FPS"
          value={summary.averageFps === null ? '–' : formatNumber(summary.averageFps)}
          note="All benchmark trials"
        />
      </div>

      <Panel title="Recent performance regressions">
        {summary.recentRegressions.length > 0 ? (
          <RegressionList runs={summary.recentRegressions} />
        ) : (
          <p className="empty">No performance regressions were found.</p>
        )}
      </Panel>

      <Panel title="Recent test runs" actions={<Link to="/test-runs">All test runs</Link>}>
        {summary.recentRuns.length > 0 ? (
          <TestRunTable runs={summary.recentRuns} />
        ) : (
          <p className="empty">
            There are no test runs yet. <Link to="/new-test">Start the first one.</Link>
          </p>
        )}
      </Panel>
    </>
  )
}

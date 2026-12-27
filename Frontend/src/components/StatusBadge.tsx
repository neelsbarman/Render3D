import type { AgentStatus, TestResultStatus, TestRunStatus } from '../types/api'

type Status = TestRunStatus | TestResultStatus | AgentStatus

// Every status has an icon, so it can be recognized without its color.
const appearance: Record<Status, { icon: string; label: string; tone: string }> = {
  Queued: { icon: '○', label: 'Queued', tone: 'neutral' },
  Running: { icon: '▶', label: 'Running', tone: 'active' },
  Passed: { icon: '✓', label: 'Passed', tone: 'good' },
  Failed: { icon: '✕', label: 'Failed', tone: 'bad' },
  Error: { icon: '!', label: 'Error', tone: 'warning' },
  TimedOut: { icon: '!', label: 'Timed out', tone: 'warning' },
  Cancelled: { icon: '–', label: 'Cancelled', tone: 'neutral' },
  Online: { icon: '✓', label: 'Online', tone: 'good' },
  Busy: { icon: '▶', label: 'Busy', tone: 'active' },
  Offline: { icon: '–', label: 'Offline', tone: 'neutral' },
}

export default function StatusBadge({ status }: { status: Status }) {
  const { icon, label, tone } = appearance[status]
  return (
    <span className={`status status-${tone}`}>
      <span className="status-icon" aria-hidden="true">
        {icon}
      </span>
      {label}
    </span>
  )
}

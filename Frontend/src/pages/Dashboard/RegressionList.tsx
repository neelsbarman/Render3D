import { Link } from 'react-router-dom'
import type { TestRun } from '../../types/api'
import { formatDate, formatName, formatPercent, formatResolution } from '../../utils/format'

export default function RegressionList({ runs }: { runs: TestRun[] }) {
  return (
    <ul className="regression-list">
      {runs.map((run) => (
        <li key={run.id}>
          <span className="change change-worse">▲ {formatPercent(run.frameTimeChangePercent ?? 0)} frame time</span>
          <Link to={`/test-runs/${run.id}`}>
            {formatName(run.scene)}, {formatName(run.graphicsApi)}, engine {run.engineVersion}
          </Link>
          <span className="muted">
            {formatResolution(run)}, {formatDate(run.completedAt)}
          </span>
        </li>
      ))}
    </ul>
  )
}

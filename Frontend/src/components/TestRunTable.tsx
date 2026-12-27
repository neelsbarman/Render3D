import { Link } from 'react-router-dom'
import type { TestRun } from '../types/api'
import { formatDate, formatName, formatResolution, shortId } from '../utils/format'
import StatusBadge from './StatusBadge'

export default function TestRunTable({ runs }: { runs: TestRun[] }) {
  return (
    <div className="table-scroll">
      <table className="run-table">
        <thead>
          <tr>
            <th>Run ID</th>
            <th>Suite</th>
            <th>API</th>
            <th>Scene</th>
            <th>Resolution</th>
            <th>Engine</th>
            <th>Status</th>
            <th>Created</th>
          </tr>
        </thead>
        <tbody>
          {runs.map((run) => (
            <tr key={run.id}>
              <td>
                <Link className="run-id" to={`/test-runs/${run.id}`}>
                  {shortId(run.id)}
                </Link>
              </td>
              <td>{run.testSuite}</td>
              <td>{formatName(run.graphicsApi)}</td>
              <td>{formatName(run.scene)}</td>
              <td>{formatResolution(run)}</td>
              <td>{run.engineVersion}</td>
              <td>
                <StatusBadge status={run.status} />
              </td>
              <td>{formatDate(run.createdAt)}</td>
            </tr>
          ))}
        </tbody>
      </table>
    </div>
  )
}

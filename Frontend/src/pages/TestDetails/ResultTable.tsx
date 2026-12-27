import StatusBadge from '../../components/StatusBadge'
import type { TestResult } from '../../types/api'
import { formatDuration } from '../../utils/format'

export default function ResultTable({ results }: { results: TestResult[] }) {
  return (
    <div className="table-scroll">
      <table>
        <thead>
          <tr>
            <th>Check</th>
            <th>Type</th>
            <th>Status</th>
            <th className="number">Duration</th>
          </tr>
        </thead>
        <tbody>
          {results.map((result) => (
            <tr key={result.testName}>
              <td>
                {result.testName}
                {result.errorMessage && <div className="failure-reason">{result.errorMessage}</div>}
              </td>
              <td>{result.testType}</td>
              <td>
                <StatusBadge status={result.status} />
              </td>
              <td className="number">{formatDuration(result.durationMs)}</td>
            </tr>
          ))}
        </tbody>
      </table>
    </div>
  )
}

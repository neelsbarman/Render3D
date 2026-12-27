import StatusBadge from '../../components/StatusBadge'
import type { Agent } from '../../types/api'
import { formatDate, formatName } from '../../utils/format'

export default function AgentTable({ agents }: { agents: Agent[] }) {
  return (
    <div className="table-scroll">
      <table>
        <thead>
          <tr>
            <th>Name</th>
            <th>Status</th>
            <th>GPU and driver</th>
            <th>CPU</th>
            <th>APIs</th>
            <th>Engine versions</th>
            <th>Last contact</th>
          </tr>
        </thead>
        <tbody>
          {agents.map((agent) => (
            <tr key={agent.id}>
              <td>{agent.name}</td>
              <td>
                <StatusBadge status={agent.status} />
              </td>
              <td>
                {agent.gpuName}
                <div className="muted">{agent.driverVersion}</div>
              </td>
              <td>
                {agent.cpuName}
                <div className="muted">{agent.operatingSystem}</div>
              </td>
              <td>{agent.supportedApis.map(formatName).join(', ')}</td>
              <td>{agent.engineVersions.join(', ')}</td>
              <td>{formatDate(agent.lastHeartbeat)}</td>
            </tr>
          ))}
        </tbody>
      </table>
    </div>
  )
}

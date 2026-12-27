import { useEffect, useState } from 'react'
import Panel from '../../components/Panel'
import { artifactPath, getText } from '../../services/api'
import type { Artifact } from '../../types/api'
import { getFolderName } from './artifactFolder'

export default function LogViewer({ logs }: { logs: Artifact[] }) {
  const [logId, setLogId] = useState(logs[0].id)
  const [text, setText] = useState('Loading…')

  useEffect(() => {
    const controller = new AbortController()
    getText(artifactPath(logId), controller.signal)
      .then((content) => setText(content || 'The log is empty.'))
      .catch((error: Error) => {
        if (!controller.signal.aborted) {
          setText(error.message)
        }
      })
    return () => controller.abort()
  }, [logId])

  const selection = logs.length > 1 && (
    <label className="inline-field">
      File
      <select value={logId} onChange={(event) => setLogId(event.target.value)}>
        {logs.map((log) => (
          <option key={log.id} value={log.id}>
            {getFolderName(log)} / {log.fileName}
          </option>
        ))}
      </select>
    </label>
  )

  return (
    <Panel title="Logs" actions={selection}>
      <pre className="log" tabIndex={0}>
        {text}
      </pre>
    </Panel>
  )
}

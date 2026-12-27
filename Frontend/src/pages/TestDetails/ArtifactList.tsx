import Panel from '../../components/Panel'
import { artifactUrl } from '../../services/api'
import type { Artifact } from '../../types/api'
import { getFolderName } from './artifactFolder'

export default function ArtifactList({ artifacts }: { artifacts: Artifact[] }) {
  return (
    <Panel title="Files">
      <details>
        <summary>{artifacts.length} files of this run</summary>
        <ul className="file-list">
          {artifacts.map((artifact) => (
            <li key={artifact.id}>
              <a href={artifactUrl(artifact.id)} target="_blank" rel="noreferrer">
                {getFolderName(artifact)} / {artifact.fileName}
              </a>
            </li>
          ))}
        </ul>
      </details>
    </Panel>
  )
}

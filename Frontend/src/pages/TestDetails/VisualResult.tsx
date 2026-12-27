import Panel from '../../components/Panel'
import StatusBadge from '../../components/StatusBadge'
import { artifactUrl } from '../../services/api'
import type { VisualComparison } from '../../types/api'
import { formatNumber } from '../../utils/format'

export default function VisualResult({ comparison }: { comparison: VisualComparison }) {
  const { mae, changedPixelPercent, ssim, threshold } = comparison

  return (
    <Panel title="Visual comparison" actions={<StatusBadge status={comparison.passed ? 'Passed' : 'Failed'} />}>
      <div className="image-grid">
        <Image title="Expected" artifactId={comparison.baselineArtifactId} missing="There is no baseline image yet." />
        <Image title="Actual" artifactId={comparison.actualArtifactId} missing="" />
        <Image
          title="Difference heatmap"
          artifactId={comparison.heatmapArtifactId}
          missing="A heatmap needs a baseline image."
        />
      </div>
      {mae !== null && changedPixelPercent !== null && ssim !== null && (
        <dl className="info-grid">
          <div>
            <dt>Changed pixels</dt>
            <dd>
              {formatNumber(changedPixelPercent, 3)}% <span className="muted">(allowed {threshold}%)</span>
            </dd>
          </div>
          <div>
            <dt>Mean absolute error</dt>
            <dd>
              {formatNumber(mae, 3)} <span className="muted">of 255</span>
            </dd>
          </div>
          <div>
            <dt>Structural similarity</dt>
            <dd>
              {formatNumber(ssim, 4)} <span className="muted">(1 = identical)</span>
            </dd>
          </div>
        </dl>
      )}
    </Panel>
  )
}

interface ImageProps {
  title: string
  artifactId: string | null
  /** Shown if there is no image. */
  missing: string
}

function Image({ title, artifactId, missing }: ImageProps) {
  return (
    <figure>
      <figcaption>{title}</figcaption>
      {artifactId ? (
        <a href={artifactUrl(artifactId)} target="_blank" rel="noreferrer">
          <img src={artifactUrl(artifactId)} alt={title} />
        </a>
      ) : (
        <p className="empty">{missing}</p>
      )}
    </figure>
  )
}

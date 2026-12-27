import type { Artifact } from '../../types/api'

/** Turns "run-.../performance/trial-1/metrics.json" into "performance / trial 1". */
export function getFolderName(artifact: Artifact): string {
  return artifact.storagePath.split('/').slice(1, -1).join(' / ').replaceAll('-', ' ')
}

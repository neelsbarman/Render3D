import { useCallback, useEffect, useState } from 'react'
import { getJson } from '../services/api'

interface ApiState<T> {
  path: string | null
  data: T | null
  error: string | null
}

/**
 * Loads JSON from the backend. While another path is loading, the previous data stays available,
 * so tables and charts do not flash.
 *
 * @param path the path below /api, or null to load nothing yet
 * @param refreshMs loads the data again after this time, 0 = only once
 */
export function useApi<T>(path: string | null, refreshMs = 0) {
  const [state, setState] = useState<ApiState<T>>({ path: null, data: null, error: null })
  const [reloadCount, setReloadCount] = useState(0)

  useEffect(() => {
    if (path === null) {
      return
    }
    const controller = new AbortController()
    let timer: number | undefined

    async function load(currentPath: string) {
      try {
        const data = await getJson<T>(currentPath, controller.signal)
        setState({ path: currentPath, data, error: null })
      } catch (error) {
        if (controller.signal.aborted) {
          return
        }
        const message = error instanceof Error ? error.message : 'The data could not be loaded.'
        setState((previous) => ({
          path: currentPath,
          data: previous.path === currentPath ? previous.data : null,
          error: message,
        }))
      }
      // Waiting for the answer first avoids overlapping requests on a slow connection.
      if (refreshMs > 0 && !controller.signal.aborted) {
        timer = window.setTimeout(() => load(currentPath), refreshMs)
      }
    }

    load(path)
    return () => {
      controller.abort()
      window.clearTimeout(timer)
    }
  }, [path, refreshMs, reloadCount])

  const reload = useCallback(() => setReloadCount((count) => count + 1), [])

  return {
    data: state.data,
    error: state.path === path ? state.error : null,
    isLoading: path !== null && state.path !== path,
    reload,
  }
}

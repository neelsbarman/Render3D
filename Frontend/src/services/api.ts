import type { CreateTestRunRequest, CreateTestRunResponse, TestRun } from '../types/api'

export class ApiError extends Error {}

export async function getJson<T>(path: string, signal?: AbortSignal): Promise<T> {
  const response = await send(path, { signal })
  return (await response.json()) as T
}

export async function getText(path: string, signal?: AbortSignal): Promise<string> {
  const response = await send(path, { signal })
  return response.text()
}

export async function createTestRun(request: CreateTestRunRequest): Promise<CreateTestRunResponse> {
  const response = await send('/test-runs', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(request),
  })
  return (await response.json()) as CreateTestRunResponse
}

export async function cancelTestRun(id: string): Promise<TestRun> {
  const response = await send(`/test-runs/${id}/cancel`, { method: 'POST' })
  return (await response.json()) as TestRun
}

/** Path of an artifact, to be used with getJson and getText. */
export function artifactPath(id: string): string {
  return `/artifacts/${id}/content`
}

/** URL of an artifact for images and links. */
export function artifactUrl(id: string): string {
  return `/api${artifactPath(id)}`
}

async function send(path: string, options: RequestInit): Promise<Response> {
  let response: Response
  try {
    response = await fetch(`/api${path}`, options)
  } catch (error) {
    if (options.signal?.aborted) {
      throw error
    }
    throw new ApiError('The server cannot be reached. Check your connection.')
  }

  if (!response.ok) {
    throw new ApiError(await readErrorMessage(response))
  }
  return response
}

/** The backend describes errors as problem details, with one entry per invalid field. */
async function readErrorMessage(response: Response): Promise<string> {
  try {
    const problem = (await response.json()) as { title?: string; errors?: Record<string, string[]> }
    if (problem.errors) {
      return Object.values(problem.errors).flat().join(' ')
    }
    if (problem.title) {
      return problem.title
    }
  } catch {
    // The development server answers without JSON when the backend is not running.
  }
  return response.status >= 500
    ? 'The backend is not available. Make sure that it is running.'
    : `The request failed with status ${response.status}.`
}

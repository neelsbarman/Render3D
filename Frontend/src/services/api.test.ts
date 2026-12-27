import { describe, expect, it, vi } from 'vitest'
import { getJson } from './api'

function answerWith(response: Response) {
  vi.stubGlobal('fetch', vi.fn().mockResolvedValue(response))
}

describe('getJson', () => {
  it('returns the data', async () => {
    answerWith(Response.json({ totalRuns: 3 }))
    await expect(getJson('/dashboard/summary')).resolves.toEqual({ totalRuns: 3 })
  })

  it('reports the message of the backend', async () => {
    answerWith(Response.json({ title: 'The scene does not exist.' }, { status: 400 }))
    await expect(getJson('/test-runs')).rejects.toThrow('The scene does not exist.')
  })

  it('reports invalid fields', async () => {
    const errors = { Trials: ['Trials must be between 1 and 20.'] }
    answerWith(Response.json({ title: 'Validation failed', errors }, { status: 400 }))
    await expect(getJson('/test-runs')).rejects.toThrow('Trials must be between 1 and 20.')
  })

  it('explains that the backend is not running', async () => {
    answerWith(new Response('', { status: 502 }))
    await expect(getJson('/test-runs')).rejects.toThrow('The backend is not available.')
  })
})

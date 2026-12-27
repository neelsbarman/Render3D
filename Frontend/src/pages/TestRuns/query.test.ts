import { describe, expect, it } from 'vitest'
import { buildQuery } from './query'

describe('buildQuery', () => {
  it('passes on the selected filters only', () => {
    const query = buildQuery(new URLSearchParams('status=Failed&graphicsApi=&unknown=1'))
    expect(query).toBe('status=Failed')
  })

  it('includes the whole last day', () => {
    const query = new URLSearchParams(buildQuery(new URLSearchParams('from=2026-03-01&to=2026-03-01')))
    expect(new Date(query.get('from')!)).toEqual(new Date(2026, 2, 1))
    expect(new Date(query.get('to')!)).toEqual(new Date(2026, 2, 2))
  })

  it('ignores invalid dates', () => {
    expect(buildQuery(new URLSearchParams('from=yesterday'))).toBe('')
  })
})

/** Turns the filters in the address of the page into the query of GET /api/test-runs. */
export function buildQuery(filters: URLSearchParams): string {
  const query = new URLSearchParams()
  for (const name of ['graphicsApi', 'status', 'testSuite', 'page']) {
    const value = filters.get(name)
    if (value) {
      query.set(name, value)
    }
  }

  // The user picks local days, the backend expects points in time. "To" includes the whole day.
  const from = parseDay(filters.get('from'))
  if (from) {
    query.set('from', from.toISOString())
  }
  const to = parseDay(filters.get('to'))
  if (to) {
    to.setDate(to.getDate() + 1)
    query.set('to', to.toISOString())
  }
  return query.toString()
}

function parseDay(value: string | null): Date | null {
  const date = new Date(`${value}T00:00:00`)
  return Number.isNaN(date.getTime()) ? null : date
}

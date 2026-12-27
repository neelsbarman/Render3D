import { useSearchParams } from 'react-router-dom'
import ErrorMessage from '../../components/ErrorMessage'
import TestRunTable from '../../components/TestRunTable'
import { useApi } from '../../hooks/useApi'
import type { PagedResponse, TestRun } from '../../types/api'
import RunFilters from './RunFilters'
import { buildQuery } from './query'

const refreshMs = 5000

export default function TestRuns() {
  // The filters are part of the address, so a filtered list can be bookmarked and shared.
  const [searchParams, setSearchParams] = useSearchParams()
  const { data, error, isLoading } = useApi<PagedResponse<TestRun>>(`/test-runs?${buildQuery(searchParams)}`, refreshMs)

  function setParameter(name: string, value: string) {
    const parameters = new URLSearchParams(searchParams)
    if (value) {
      parameters.set(name, value)
    } else {
      parameters.delete(name)
    }
    if (name !== 'page') {
      parameters.delete('page')
    }
    setSearchParams(parameters)
  }

  return (
    <>
      <header className="page-header">
        <h1>Test runs</h1>
      </header>
      <RunFilters values={searchParams} onChange={setParameter} onReset={() => setSearchParams({})} />
      <ErrorMessage message={error} />

      {data && (
        <section className={isLoading ? 'panel refreshing' : 'panel'}>
          {data.items.length > 0 ? (
            <TestRunTable runs={data.items} />
          ) : (
            <p className="empty">No test runs match these filters.</p>
          )}
          <Pagination response={data} onChange={(page) => setParameter('page', String(page))} />
        </section>
      )}
      {!data && isLoading && <p className="muted">Loading…</p>}
    </>
  )
}

interface PaginationProps {
  response: PagedResponse<TestRun>
  onChange: (page: number) => void
}

function Pagination({ response, onChange }: PaginationProps) {
  const { page, pageSize, totalCount } = response
  const pageCount = Math.max(1, Math.ceil(totalCount / pageSize))

  return (
    <div className="pagination">
      <span className="muted">
        {totalCount} {totalCount === 1 ? 'run' : 'runs'}
      </span>
      <button type="button" disabled={page <= 1} onClick={() => onChange(page - 1)}>
        Previous
      </button>
      <span>
        Page {page} of {pageCount}
      </span>
      <button type="button" disabled={page >= pageCount} onClick={() => onChange(page + 1)}>
        Next
      </button>
    </div>
  )
}

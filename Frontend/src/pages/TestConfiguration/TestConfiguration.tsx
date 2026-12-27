import ErrorMessage from '../../components/ErrorMessage'
import { useApi } from '../../hooks/useApi'
import type { TestOptions, TestSuite } from '../../types/api'
import ConfigurationForm from './ConfigurationForm'

export default function TestConfiguration() {
  const suites = useApi<TestSuite[]>('/test-suites')
  const options = useApi<TestOptions>('/test-suites/options')

  function reload() {
    suites.reload()
    options.reload()
  }

  return (
    <>
      <header className="page-header">
        <h1>New test</h1>
      </header>
      <ErrorMessage message={suites.error ?? options.error} />
      {(suites.isLoading || options.isLoading) && <p className="muted">Loading…</p>}

      {suites.data && options.data && <PageContent suites={suites.data} options={options.data} onRetry={reload} />}
    </>
  )
}

interface PageContentProps {
  suites: TestSuite[]
  options: TestOptions
  onRetry: () => void
}

function PageContent({ suites, options, onRetry }: PageContentProps) {
  if (suites.length === 0) {
    return <p className="empty">The backend has no active test suites.</p>
  }
  if (options.engineVersions.length === 0) {
    return (
      <div className="panel">
        <p>No test machine is connected, so there is no engine to test. Start the QA agent and try again.</p>
        <button type="button" onClick={onRetry}>
          Try again
        </button>
      </div>
    )
  }
  return <ConfigurationForm suites={suites} options={options} />
}

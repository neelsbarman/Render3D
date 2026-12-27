import { useApi } from '../../hooks/useApi'
import type { TestOptions, TestSuite } from '../../types/api'
import { formatName } from '../../utils/format'

const statuses = [
  { value: 'Queued', label: 'Queued' },
  { value: 'Running', label: 'Running' },
  { value: 'Passed', label: 'Passed' },
  { value: 'Failed', label: 'Failed' },
  { value: 'Error', label: 'Error' },
  { value: 'TimedOut', label: 'Timed out' },
  { value: 'Cancelled', label: 'Cancelled' },
]

interface Props {
  values: URLSearchParams
  onChange: (name: string, value: string) => void
  onReset: () => void
}

export default function RunFilters({ values, onChange, onReset }: Props) {
  const suites = useApi<TestSuite[]>('/test-suites').data ?? []
  const apis = useApi<TestOptions>('/test-suites/options').data?.graphicsApis ?? []

  return (
    <div className="filters">
      <label>
        From
        <input type="date" value={values.get('from') ?? ''} onChange={(event) => onChange('from', event.target.value)} />
      </label>
      <label>
        To
        <input type="date" value={values.get('to') ?? ''} onChange={(event) => onChange('to', event.target.value)} />
      </label>
      <FilterSelect
        label="API"
        value={values.get('graphicsApi')}
        options={apis.map((api) => ({ value: api, label: formatName(api) }))}
        onChange={(value) => onChange('graphicsApi', value)}
      />
      <FilterSelect
        label="Test suite"
        value={values.get('testSuite')}
        options={suites.map((suite) => ({ value: suite.name, label: suite.name }))}
        onChange={(value) => onChange('testSuite', value)}
      />
      <FilterSelect
        label="Status"
        value={values.get('status')}
        options={statuses}
        onChange={(value) => onChange('status', value)}
      />
      {values.size > 0 && (
        <button type="button" onClick={onReset}>
          Clear filters
        </button>
      )}
    </div>
  )
}

interface FilterSelectProps {
  label: string
  value: string | null
  options: { value: string; label: string }[]
  onChange: (value: string) => void
}

function FilterSelect({ label, value, options, onChange }: FilterSelectProps) {
  return (
    <label>
      {label}
      <select value={value ?? ''} onChange={(event) => onChange(event.target.value)}>
        <option value="">All</option>
        {options.map((option) => (
          <option key={option.value} value={option.value}>
            {option.label}
          </option>
        ))}
      </select>
    </label>
  )
}

import { useState, type FormEvent } from 'react'
import { useNavigate } from 'react-router-dom'
import ErrorMessage from '../../components/ErrorMessage'
import { createTestRun } from '../../services/api'
import type { BenchmarkSettings, TestOptions, TestSuite } from '../../types/api'
import { formatName, formatResolution } from '../../utils/format'
import BenchmarkFields from './BenchmarkFields'

interface Props {
  suites: TestSuite[]
  options: TestOptions
}

export default function ConfigurationForm({ suites, options }: Props) {
  const navigate = useNavigate()
  const [suite, setSuite] = useState(suites[0])
  const [graphicsApi, setGraphicsApi] = useState(options.graphicsApis[0])
  const [selectedScene, setSelectedScene] = useState(options.scenes[0])
  const [resolutionIndex, setResolutionIndex] = useState(0)
  const [engineVersion, setEngineVersion] = useState(options.engineVersions[0])
  const [benchmark, setBenchmark] = useState<BenchmarkSettings | undefined>(suites[0].configuration.performance)
  const [updateBaseline, setUpdateBaseline] = useState(false)
  const [isSubmitting, setIsSubmitting] = useState(false)
  const [error, setError] = useState<string | null>(null)

  const requiredScene = suite.configuration.scene
  const scene = requiredScene ?? selectedScene
  const { checks } = suite.configuration
  const hasBaseline = checks.includes('visual') || checks.includes('performance')

  function selectSuite(name: string) {
    const newSuite = suites.find((candidate) => candidate.name === name)!
    setSuite(newSuite)
    setBenchmark(newSuite.configuration.performance)
    setUpdateBaseline(false)
  }

  async function submit(event: FormEvent) {
    event.preventDefault()
    setIsSubmitting(true)
    setError(null)
    try {
      const run = await createTestRun({
        graphicsApi,
        scene,
        testSuite: suite.name,
        resolution: options.resolutions[resolutionIndex],
        engineVersion,
        benchmark,
        updateBaseline,
      })
      navigate(`/test-runs/${run.runId}`)
    } catch (reason) {
      setError(reason instanceof Error ? reason.message : 'The test could not be started.')
      setIsSubmitting(false)
    }
  }

  return (
    <form className="panel form" onSubmit={submit}>
      <label>
        Test suite
        <select value={suite.name} onChange={(event) => selectSuite(event.target.value)}>
          {suites.map((option) => (
            <option key={option.id}>{option.name}</option>
          ))}
        </select>
        <small>{suite.description}</small>
      </label>

      <div className="form-grid">
        <label>
          Engine version
          <select value={engineVersion} onChange={(event) => setEngineVersion(event.target.value)}>
            {options.engineVersions.map((version) => (
              <option key={version}>{version}</option>
            ))}
          </select>
        </label>
        <label>
          Graphics API
          <select value={graphicsApi} onChange={(event) => setGraphicsApi(event.target.value)}>
            {options.graphicsApis.map((api) => (
              <option key={api} value={api}>
                {formatName(api)}
              </option>
            ))}
          </select>
        </label>
        <label>
          Scene
          <select
            value={scene}
            disabled={requiredScene !== undefined}
            onChange={(event) => setSelectedScene(event.target.value)}
          >
            {options.scenes.map((option) => (
              <option key={option} value={option}>
                {formatName(option)}
              </option>
            ))}
          </select>
          {requiredScene && <small>This suite always uses the {formatName(requiredScene)}.</small>}
        </label>
        <label>
          Resolution
          <select value={resolutionIndex} onChange={(event) => setResolutionIndex(Number(event.target.value))}>
            {options.resolutions.map((resolution, index) => (
              <option key={formatResolution(resolution)} value={index}>
                {formatResolution(resolution)}
              </option>
            ))}
          </select>
        </label>
      </div>

      {benchmark && <BenchmarkFields settings={benchmark} onChange={setBenchmark} />}

      {hasBaseline && (
        <label className="checkbox">
          <input
            type="checkbox"
            checked={updateBaseline}
            onChange={(event) => setUpdateBaseline(event.target.checked)}
          />
          <span>
            Save the results as the new baseline
            <small>Later runs are compared with this one. Only do this if you know that the output is correct.</small>
          </span>
        </label>
      )}

      <ErrorMessage message={error} />
      <button type="submit" className="button" disabled={isSubmitting}>
        {isSubmitting ? 'Starting…' : 'Run test'}
      </button>
    </form>
  )
}

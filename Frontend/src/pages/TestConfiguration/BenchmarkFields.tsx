import type { BenchmarkSettings } from '../../types/api'

interface Props {
  settings: BenchmarkSettings
  onChange: (settings: BenchmarkSettings) => void
}

// The limits are the same as in the backend.
const fields: { key: keyof BenchmarkSettings; label: string; min: number; max: number }[] = [
  { key: 'warmupFrames', label: 'Warm-up frames', min: 0, max: 10000 },
  { key: 'frames', label: 'Measured frames', min: 1, max: 100000 },
  { key: 'trials', label: 'Trials', min: 1, max: 20 },
  { key: 'maxRegressionPercent', label: 'Allowed regression (%)', min: 0, max: 1000 },
]

export default function BenchmarkFields({ settings, onChange }: Props) {
  return (
    <fieldset>
      <legend>Benchmark settings</legend>
      <div className="form-grid">
        {fields.map(({ key, label, min, max }) => (
          <label key={key}>
            {label}
            <input
              type="number"
              required
              min={min}
              max={max}
              // An empty field is NaN. It is shown as empty and the browser asks for a value.
              value={Number.isNaN(settings[key]) ? '' : settings[key]}
              onChange={(event) => onChange({ ...settings, [key]: event.target.valueAsNumber })}
            />
          </label>
        ))}
      </div>
    </fieldset>
  )
}

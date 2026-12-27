import { render, screen } from '@testing-library/react'
import userEvent from '@testing-library/user-event'
import { MemoryRouter, Route, Routes } from 'react-router-dom'
import { describe, expect, it, vi } from 'vitest'
import type { TestOptions, TestSuite } from '../../types/api'
import ConfigurationForm from './ConfigurationForm'

const performance = { warmupFrames: 300, frames: 1000, trials: 3, maxRegressionPercent: 10 }

const suites: TestSuite[] = [
  {
    id: '1',
    name: 'Performance Benchmark',
    description: 'Measures frame times.',
    testType: 'Performance',
    configuration: { checks: ['performance'], timeoutSeconds: 60, performance },
  },
  {
    id: '2',
    name: 'Stress Test',
    description: 'Renders many objects.',
    testType: 'Performance',
    configuration: { checks: ['stress'], timeoutSeconds: 60, scene: 'StressScene' },
  },
]

const options: TestOptions = {
  graphicsApis: ['OpenGL', 'DirectX11'],
  scenes: ['CubeScene', 'PBRScene', 'StressScene'],
  resolutions: [
    { width: 1280, height: 720 },
    { width: 1920, height: 1080 },
  ],
  engineVersions: ['1.1.0', '1.0.0'],
}

function renderForm() {
  render(
    <MemoryRouter>
      <Routes>
        <Route path="/" element={<ConfigurationForm suites={suites} options={options} />} />
        <Route path="/test-runs/:id" element={<p>Details of the run</p>} />
      </Routes>
    </MemoryRouter>,
  )
}

describe('ConfigurationForm', () => {
  it('sends the selected values and opens the new run', async () => {
    const fetchMock = vi.fn().mockResolvedValue(Response.json({ runId: 'abc' }, { status: 202 }))
    vi.stubGlobal('fetch', fetchMock)
    const user = userEvent.setup()
    renderForm()

    await user.selectOptions(screen.getByLabelText('Graphics API'), 'DirectX 11')
    await user.selectOptions(screen.getByLabelText('Scene'), 'PBR Scene')
    await user.selectOptions(screen.getByLabelText('Resolution'), '1920 × 1080')
    await user.clear(screen.getByLabelText('Trials'))
    await user.type(screen.getByLabelText('Trials'), '5')
    await user.click(screen.getByRole('button', { name: 'Run test' }))

    expect(await screen.findByText('Details of the run')).toBeInTheDocument()
    expect(JSON.parse(fetchMock.mock.calls[0][1].body)).toEqual({
      graphicsApi: 'DirectX11',
      scene: 'PBRScene',
      testSuite: 'Performance Benchmark',
      resolution: { width: 1920, height: 1080 },
      engineVersion: '1.1.0',
      benchmark: { ...performance, trials: 5 },
      updateBaseline: false,
    })
  })

  it('uses the scene that a suite requires', async () => {
    renderForm()
    await userEvent.selectOptions(screen.getByLabelText(/Test suite/), 'Stress Test')

    expect(screen.getByLabelText(/Scene/)).toHaveValue('StressScene')
    expect(screen.getByLabelText(/Scene/)).toBeDisabled()
    expect(screen.queryByLabelText('Trials')).not.toBeInTheDocument()
  })

  it('shows why a run was refused', async () => {
    vi.stubGlobal('fetch', vi.fn().mockResolvedValue(Response.json({ title: 'No connected agent.' }, { status: 409 })))
    renderForm()
    await userEvent.click(screen.getByRole('button', { name: 'Run test' }))

    expect(await screen.findByRole('alert')).toHaveTextContent('No connected agent.')
    expect(screen.getByRole('button', { name: 'Run test' })).toBeEnabled()
  })
})

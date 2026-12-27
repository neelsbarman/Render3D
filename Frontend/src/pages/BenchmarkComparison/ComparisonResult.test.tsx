import { render, screen, within } from '@testing-library/react'
import { MemoryRouter } from 'react-router-dom'
import { beforeEach, describe, expect, it, vi } from 'vitest'
import type { BenchmarkComparison, BenchmarkSummary } from '../../types/api'
import ComparisonResult from './ComparisonResult'

function createSummary(engineVersion: string, averageFrameTimeMs: number): BenchmarkSummary {
  return {
    runId: engineVersion,
    engineVersion,
    completedAt: '2026-03-01T10:00:00Z',
    averageFps: 1000 / averageFrameTimeMs,
    averageFrameTimeMs,
    p95FrameTimeMs: averageFrameTimeMs,
    cpuFrameTimeMs: 1,
    gpuFrameTimeMs: null,
    drawCalls: 500,
    objectCount: 499,
    memoryBytes: 1024 * 1024,
  }
}

function renderComparison(baselineMs: number, currentMs: number) {
  const baseline = createSummary('1.0.0', baselineMs)
  const current = createSummary('1.1.0', currentMs)
  const change = (100 * (currentMs - baselineMs)) / baselineMs
  const comparison: BenchmarkComparison = {
    baseline,
    current,
    frameTimeChangePercent: change,
    allowedRegressionPercent: 10,
    isRegression: change > 10,
    history: [baseline, current],
  }
  render(
    <MemoryRouter>
      <ComparisonResult comparison={comparison} />
    </MemoryRouter>,
  )
}

describe('ComparisonResult', () => {
  beforeEach(() => {
    // The chart needs this browser feature, which jsdom does not have.
    vi.stubGlobal('ResizeObserver', class {
      observe() {}
      unobserve() {}
      disconnect() {}
    })
  })

  it('points out a regression', () => {
    renderComparison(8, 10)

    expect(screen.getByRole('status')).toHaveTextContent('Version 1.1.0 needs 25.0% more time per frame than 1.0.0')
    expect(within(getRow('Average FPS')).getByText('▼ -20.0% worse')).toBeInTheDocument()
    expect(within(getRow('Average frame time')).getByText('▲ +25.0% worse')).toBeInTheDocument()
  })

  it('does not judge an unchanged value or a missing one', () => {
    renderComparison(10, 8)

    expect(screen.getByRole('status')).toHaveTextContent('No performance regression')
    expect(within(getRow('Draw calls')).getByText('0.0%')).toBeInTheDocument()
    expect(within(getRow('GPU time')).getAllByText('–')).toHaveLength(3)
  })
})

function getRow(label: string): HTMLElement {
  return screen.getByRole('cell', { name: label }).closest('tr')!
}

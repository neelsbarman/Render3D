import { describe, expect, it } from 'vitest'
import { formatDuration, formatName, formatPercent } from './format'

describe('formatName', () => {
  it.each([
    ['PBRScene', 'PBR Scene'],
    ['CubeScene', 'Cube Scene'],
    ['DirectX11', 'DirectX 11'],
    ['OpenGL', 'OpenGL'],
  ])('turns %s into %s', (name, expected) => {
    expect(formatName(name)).toBe(expected)
  })
})

describe('formatPercent', () => {
  it('always shows the direction of a change', () => {
    expect(formatPercent(14.29)).toBe('+14.3%')
    expect(formatPercent(-3)).toBe('-3.0%')
  })
})

describe('formatDuration', () => {
  it('uses a suitable unit', () => {
    expect(formatDuration(250)).toBe('250 ms')
    expect(formatDuration(2500)).toBe('2.5 s')
    expect(formatDuration(90_000)).toBe('1 min 30 s')
  })
})

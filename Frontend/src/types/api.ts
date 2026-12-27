// These types match the DTOs of the backend (Backend/RenderCore.Api/DTOs).

export type TestType = 'Functional' | 'Visual' | 'Performance' | 'Combined'
export type TestRunStatus = 'Queued' | 'Running' | 'Passed' | 'Failed' | 'Error' | 'TimedOut' | 'Cancelled'
export type TestResultStatus = 'Passed' | 'Failed'
export type AgentStatus = 'Online' | 'Busy' | 'Offline'
export type ArtifactType = 'Screenshot' | 'Baseline' | 'Heatmap' | 'Log' | 'Json'

export interface Resolution {
  width: number
  height: number
}

export interface BenchmarkSettings {
  warmupFrames: number
  frames: number
  trials: number
  maxRegressionPercent: number
}

export interface SuiteConfiguration {
  checks: string[]
  timeoutSeconds: number
  /** Set if the suite only works with one scene. */
  scene?: string
  performance?: BenchmarkSettings
}

export interface TestSuite {
  id: string
  name: string
  description: string
  testType: TestType
  configuration: SuiteConfiguration
}

export interface TestOptions {
  graphicsApis: string[]
  scenes: string[]
  resolutions: Resolution[]
  engineVersions: string[]
}

export interface CreateTestRunRequest {
  graphicsApi: string
  scene: string
  testSuite: string
  resolution: Resolution
  engineVersion: string
  benchmark?: BenchmarkSettings
  updateBaseline: boolean
}

export interface CreateTestRunResponse {
  runId: string
  status: TestRunStatus
  message: string
}

/** Contents of environment.json, written by the engine. */
export interface Environment {
  apiVersion: string
  buildType: string
  driverVersion: string
  gpuName: string
  gpuVendor: string
  operatingSystem: string
}

export interface TestRun {
  id: string
  testSuite: string
  testType: TestType
  agentName: string | null
  graphicsApi: string
  engineVersion: string
  scene: string
  width: number
  height: number
  status: TestRunStatus
  updateBaseline: boolean
  createdAt: string
  startedAt: string | null
  completedAt: string | null
  errorMessage: string | null
  exitCode: number | null
  peakMemoryBytes: number | null
  frameTimeChangePercent: number | null
  environment: Environment | null
  configuration: SuiteConfiguration
}

export interface PagedResponse<T> {
  items: T[]
  totalCount: number
  page: number
  pageSize: number
}

export interface TestResult {
  testName: string
  testType: TestType
  status: TestResultStatus
  durationMs: number
  errorMessage: string | null
}

export interface BenchmarkMetric {
  stage: string
  isTrial: boolean
  averageFps: number
  averageFrameTimeMs: number
  p95FrameTimeMs: number
  cpuFrameTimeMs: number
  gpuFrameTimeMs: number | null
  drawCalls: number
  objectCount: number
  memoryBytes: number
}

export interface Artifact {
  id: string
  artifactType: ArtifactType
  fileName: string
  storagePath: string
  createdAt: string
}

export interface VisualComparison {
  baselineArtifactId: string | null
  actualArtifactId: string
  heatmapArtifactId: string | null
  mae: number | null
  changedPixelPercent: number | null
  ssim: number | null
  threshold: number
  passed: boolean
}

/** The part of metrics.json that the frame time chart needs. */
export interface FrameSamples {
  samples: {
    frameTimeMs: number[]
    cpuTimeMs: number[]
    gpuTimeMs: number[]
  }
}

export interface Agent {
  id: string
  name: string
  operatingSystem: string
  cpuName: string
  gpuName: string
  driverVersion: string
  supportedApis: string[]
  engineVersions: string[]
  status: AgentStatus
  lastHeartbeat: string
}

export interface DashboardSummary {
  totalRuns: number
  passedRuns: number
  failedRuns: number
  activeRuns: number
  averageFps: number | null
  recentRegressions: TestRun[]
  recentRuns: TestRun[]
}

export interface BenchmarkWorkload {
  agentId: string
  agentName: string
  scene: string
  graphicsApi: string
  width: number
  height: number
  engineVersions: string[]
}

export interface BenchmarkSummary {
  runId: string
  engineVersion: string
  completedAt: string
  averageFps: number
  averageFrameTimeMs: number
  p95FrameTimeMs: number
  cpuFrameTimeMs: number
  gpuFrameTimeMs: number | null
  drawCalls: number
  objectCount: number
  memoryBytes: number
}

export interface BenchmarkComparison {
  baseline: BenchmarkSummary
  current: BenchmarkSummary
  frameTimeChangePercent: number
  allowedRegressionPercent: number
  isRegression: boolean
  history: BenchmarkSummary[]
}

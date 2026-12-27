using System.Text.Json;

namespace RenderCore.Agent.Models;

// The JSON messages that are exchanged with the backend. See docs/api-contracts.md.

public enum TestType { Functional, Visual, Performance }

public enum TestResultStatus { Passed, Failed }

public enum ArtifactType { Screenshot, Baseline, Heatmap, Log, Json }

public enum JobFailureStatus { Error, TimedOut }

public record AgentRegistration(
    string OperatingSystem,
    string CpuName,
    string GpuName,
    string DriverVersion,
    List<string> SupportedApis,
    List<string> EngineVersions);

public record HeartbeatRequest(Guid? CurrentRunId);

public record HeartbeatResponse(bool StopCurrentRun);

public record TestJob(
    Guid Id,
    string GraphicsApi,
    string EngineVersion,
    string Scene,
    int Width,
    int Height,
    bool UpdateBaseline,
    SuiteConfiguration Configuration);

public record TestResult(string TestName, TestType TestType, TestResultStatus Status, double DurationMs, string? ErrorMessage);

public record BenchmarkMetric(
    string Stage,
    bool IsTrial,
    double AverageFps,
    double AverageFrameTimeMs,
    double P95FrameTimeMs,
    double CpuFrameTimeMs,
    double? GpuFrameTimeMs,
    int DrawCalls,
    int ObjectCount,
    long MemoryBytes);

public record Artifact(ArtifactType ArtifactType, string StoragePath);

public record VisualComparison(double? Mae, double? ChangedPixelPercent, double? Ssim, double Threshold, bool Passed);

/// <summary>Everything a job produced. Filled in step by step while the checks run.</summary>
public class JobResult
{
    public List<TestResult> Results { get; set; } = [];
    public List<BenchmarkMetric> Metrics { get; set; } = [];
    public List<Artifact> Artifacts { get; set; } = [];
    public VisualComparison? VisualComparison { get; set; }
    public double? FrameTimeChangePercent { get; set; }
    public int? ExitCode { get; set; }
    public long? PeakMemoryBytes { get; set; }
    public JsonElement? Environment { get; set; }
}

public record JobFailure(
    JobFailureStatus Status,
    string ErrorMessage,
    int? ExitCode,
    long? PeakMemoryBytes,
    List<Artifact> Artifacts);

using System.ComponentModel.DataAnnotations;

namespace RenderCore.Api.DTOs;

public record DashboardSummaryResponse(
    int TotalRuns,
    int PassedRuns,
    int FailedRuns,
    int ActiveRuns,
    double? AverageFps,
    IReadOnlyList<TestRunResponse> RecentRegressions,
    IReadOnlyList<TestRunResponse> RecentRuns);

/// <summary>A scene that was benchmarked under the same conditions with the listed versions.</summary>
public record BenchmarkWorkloadResponse(
    Guid AgentId,
    string AgentName,
    string Scene,
    string GraphicsApi,
    int Width,
    int Height,
    IReadOnlyList<string> EngineVersions);

/// <summary>Query parameters of GET /api/benchmarks/compare.</summary>
public class BenchmarkCompareQuery
{
    [Required]
    public string BaselineVersion { get; set; } = "";

    [Required]
    public string CurrentVersion { get; set; } = "";

    [Required]
    public string Scene { get; set; } = "";

    [Required]
    public string GraphicsApi { get; set; } = "";

    [Required]
    public Guid? AgentId { get; set; }

    [Range(1, 8192)]
    public int Width { get; set; }

    [Range(1, 8192)]
    public int Height { get; set; }
}

/// <summary>Median of all trials of one run.</summary>
public record BenchmarkSummary(
    Guid RunId,
    string EngineVersion,
    DateTime CompletedAt,
    double AverageFps,
    double AverageFrameTimeMs,
    double P95FrameTimeMs,
    double CpuFrameTimeMs,
    double? GpuFrameTimeMs,
    int DrawCalls,
    int ObjectCount,
    long MemoryBytes);

/// <param name="Baseline">Newest run of the baseline version.</param>
/// <param name="Current">Newest run of the current version.</param>
/// <param name="History">All runs of both versions, oldest first.</param>
public record BenchmarkComparisonResponse(
    BenchmarkSummary Baseline,
    BenchmarkSummary Current,
    double FrameTimeChangePercent,
    double AllowedRegressionPercent,
    bool IsRegression,
    IReadOnlyList<BenchmarkSummary> History);

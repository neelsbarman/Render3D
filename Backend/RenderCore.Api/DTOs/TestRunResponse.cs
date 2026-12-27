using System.Text.Json;
using RenderCore.Api.Models;

namespace RenderCore.Api.DTOs;

public record CreateTestRunResponse(Guid RunId, TestRunStatus Status, string Message);

public record TestRunResponse(
    Guid Id,
    string TestSuite,
    TestType TestType,
    string? AgentName,
    string GraphicsApi,
    string EngineVersion,
    string Scene,
    int Width,
    int Height,
    TestRunStatus Status,
    bool UpdateBaseline,
    DateTime CreatedAt,
    DateTime? StartedAt,
    DateTime? CompletedAt,
    string? ErrorMessage,
    int? ExitCode,
    long? PeakMemoryBytes,
    double? FrameTimeChangePercent,
    JsonElement? Environment,
    JsonElement Configuration)
{
    public static TestRunResponse FromModel(TestRun run) => new(
        run.Id,
        run.TestSuite!.Name,
        run.TestSuite.TestType,
        run.Agent?.Name,
        run.GraphicsApi,
        run.EngineVersion,
        run.SceneName,
        run.Width,
        run.Height,
        run.Status,
        run.UpdateBaseline,
        run.CreatedAt,
        run.StartedAt,
        run.CompletedAt,
        run.ErrorMessage,
        run.ExitCode,
        run.PeakMemoryBytes,
        run.FrameTimeChangePercent,
        run.Environment is null ? null : JsonSerializer.Deserialize<JsonElement>(run.Environment),
        JsonSerializer.Deserialize<JsonElement>(run.Configuration));
}

public record PagedResponse<T>(IReadOnlyList<T> Items, int TotalCount, int Page, int PageSize);

/// <summary>Query parameters of GET /api/test-runs.</summary>
public class TestRunFilter
{
    public string? GraphicsApi { get; set; }
    public TestRunStatus? Status { get; set; }
    public string? TestSuite { get; set; }
    public DateTimeOffset? From { get; set; }
    public DateTimeOffset? To { get; set; }
    public int Page { get; set; } = 1;
    public int PageSize { get; set; } = 20;
}

public record TestResultResponse(string TestName, TestType TestType, TestResultStatus Status, double DurationMs, string? ErrorMessage)
{
    public static TestResultResponse FromModel(TestResult result) =>
        new(result.TestName, result.TestType, result.Status, result.DurationMs, result.ErrorMessage);
}

public record BenchmarkMetricResponse(
    string Stage,
    bool IsTrial,
    double AverageFps,
    double AverageFrameTimeMs,
    double P95FrameTimeMs,
    double CpuFrameTimeMs,
    double? GpuFrameTimeMs,
    int DrawCalls,
    int ObjectCount,
    long MemoryBytes)
{
    public static BenchmarkMetricResponse FromModel(BenchmarkMetric metric) => new(
        metric.Stage, metric.IsTrial, metric.AverageFps, metric.AverageFrameTimeMs, metric.P95FrameTimeMs,
        metric.CpuFrameTimeMs, metric.GpuFrameTimeMs, metric.DrawCalls, metric.ObjectCount, metric.MemoryBytes);
}

public record ArtifactResponse(Guid Id, ArtifactType ArtifactType, string FileName, string StoragePath, DateTime CreatedAt)
{
    public static ArtifactResponse FromModel(Artifact artifact) =>
        new(artifact.Id, artifact.ArtifactType, Path.GetFileName(artifact.StoragePath), artifact.StoragePath, artifact.CreatedAt);
}

public record VisualComparisonResponse(
    Guid? BaselineArtifactId,
    Guid ActualArtifactId,
    Guid? HeatmapArtifactId,
    double? Mae,
    double? ChangedPixelPercent,
    double? Ssim,
    double Threshold,
    bool Passed)
{
    public static VisualComparisonResponse FromModel(VisualComparison comparison) => new(
        comparison.BaselineArtifactId, comparison.ActualArtifactId, comparison.HeatmapArtifactId, comparison.Mae,
        comparison.ChangedPixelPercent, comparison.Ssim, comparison.Threshold, comparison.Passed);
}

public record TestSuiteResponse(Guid Id, string Name, string Description, TestType TestType, JsonElement Configuration);

/// <summary>Everything the test configuration page offers for selection.</summary>
public record TestOptionsResponse(
    IReadOnlyList<string> GraphicsApis,
    IReadOnlyList<string> Scenes,
    IReadOnlyList<ResolutionDto> Resolutions,
    IReadOnlyList<string> EngineVersions);

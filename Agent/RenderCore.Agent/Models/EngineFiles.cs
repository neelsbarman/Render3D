namespace RenderCore.Agent.Models;

// Files that are written by the C++ engine and the Python scripts.

/// <summary>result.json, see QA/Contracts/test-result.schema.json.</summary>
public record EngineResult(string Status, string? ErrorMessage, EngineMetrics? Metrics);

public record EngineMetrics(
    double AverageFps,
    double AverageFrameTimeMs,
    double P95FrameTimeMs,
    double CpuFrameTimeMs,
    double? GpuFrameTimeMs,
    int DrawCalls,
    int ObjectCount,
    long MemoryBytes);

/// <summary>functional.json</summary>
public record FunctionalReport(List<FunctionalTest> Tests);

public record FunctionalTest(string Name, TestResultStatus Status, double DurationMs, string? ErrorMessage);

/// <summary>environment.json</summary>
public record EngineEnvironment(string GpuName, string DriverVersion, string OperatingSystem);

/// <summary>visual-result.json</summary>
public record VisualReport(bool Passed, string Message, double? Mae, double? ChangedPixelPercent, double? Ssim);

/// <summary>performance-result.json</summary>
public record PerformanceReport(bool Passed, string Message, double? RegressionPercent);

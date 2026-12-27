using System.ComponentModel.DataAnnotations;
using System.Text.Json;
using RenderCore.Api.Models;

namespace RenderCore.Api.DTOs;

/// <summary>Body of POST /api/agents/jobs/{id}/complete.</summary>
public class TestResultRequest
{
    [Required, MinLength(1)]
    public List<SubmittedTestResult> Results { get; set; } = [];

    public List<SubmittedMetric> Metrics { get; set; } = [];
    public List<SubmittedArtifact> Artifacts { get; set; } = [];
    public SubmittedVisualComparison? VisualComparison { get; set; }
    public double? FrameTimeChangePercent { get; set; }
    public int? ExitCode { get; set; }
    public long? PeakMemoryBytes { get; set; }
    public JsonElement? Environment { get; set; }
}

public class SubmittedTestResult
{
    [Required, MaxLength(200)]
    public string TestName { get; set; } = "";

    public TestType TestType { get; set; }
    public TestResultStatus Status { get; set; }

    [Range(0, double.MaxValue)]
    public double DurationMs { get; set; }

    public string? ErrorMessage { get; set; }
}

public class SubmittedMetric
{
    [Required, MaxLength(100)]
    public string Stage { get; set; } = "";

    public bool IsTrial { get; set; }

    [Range(0, double.MaxValue)]
    public double AverageFps { get; set; }

    [Range(0, double.MaxValue)]
    public double AverageFrameTimeMs { get; set; }

    [Range(0, double.MaxValue)]
    public double P95FrameTimeMs { get; set; }

    [Range(0, double.MaxValue)]
    public double CpuFrameTimeMs { get; set; }

    [Range(0, double.MaxValue)]
    public double? GpuFrameTimeMs { get; set; }

    [Range(0, int.MaxValue)]
    public int DrawCalls { get; set; }

    [Range(0, int.MaxValue)]
    public int ObjectCount { get; set; }

    [Range(0, long.MaxValue)]
    public long MemoryBytes { get; set; }
}

public class SubmittedArtifact
{
    public ArtifactType ArtifactType { get; set; }

    /// <summary>Path relative to the artifact storage. Has to be inside the folder of the run.</summary>
    [Required]
    public string StoragePath { get; set; } = "";
}

public class SubmittedVisualComparison
{
    public double? Mae { get; set; }
    public double? ChangedPixelPercent { get; set; }
    public double? Ssim { get; set; }
    public double Threshold { get; set; }
    public bool Passed { get; set; }
}

/// <summary>Body of POST /api/agents/jobs/{id}/fail: the test could not be carried out.</summary>
public class JobFailureRequest
{
    /// <summary>Error or TimedOut.</summary>
    public TestRunStatus Status { get; set; } = TestRunStatus.Error;

    [Required]
    public string ErrorMessage { get; set; } = "";

    public int? ExitCode { get; set; }
    public long? PeakMemoryBytes { get; set; }
    public List<SubmittedArtifact> Artifacts { get; set; } = [];
}

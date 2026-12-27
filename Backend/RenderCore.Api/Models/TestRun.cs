using System.ComponentModel.DataAnnotations;

namespace RenderCore.Api.Models;

/// <summary>One execution of a test suite.</summary>
public class TestRun
{
    public Guid Id { get; set; }
    public Guid TestSuiteId { get; set; }
    public TestSuite? TestSuite { get; set; }

    /// <summary>Empty until the run has been assigned.</summary>
    public Guid? AgentId { get; set; }
    public TestAgent? Agent { get; set; }

    public string GraphicsApi { get; set; } = "";
    public string EngineVersion { get; set; } = "";
    public string SceneName { get; set; } = "";
    public int Width { get; set; }
    public int Height { get; set; }

    /// <summary>
    /// Copy of the suite configuration including the user's benchmark settings. Old runs stay
    /// understandable when the suite is changed later.
    /// </summary>
    public string Configuration { get; set; } = "{}";

    /// <summary>Store the results of this run as the new baseline.</summary>
    public bool UpdateBaseline { get; set; }

    public TestRunStatus Status { get; set; }
    public DateTime CreatedAt { get; set; }
    public DateTime? StartedAt { get; set; }
    public DateTime? CompletedAt { get; set; }
    public string? ErrorMessage { get; set; }

    public int? ExitCode { get; set; }
    public long? PeakMemoryBytes { get; set; }

    /// <summary>Change of the average frame time compared with the baseline.</summary>
    public double? FrameTimeChangePercent { get; set; }

    /// <summary>JSON document with the GPU, driver and operating system of this run.</summary>
    public string? Environment { get; set; }

    public List<TestResult> Results { get; set; } = [];
    public List<BenchmarkMetric> Metrics { get; set; } = [];
    public List<Artifact> Artifacts { get; set; } = [];
    public List<VisualComparison> VisualComparisons { get; set; } = [];

    /// <summary>
    /// PostgreSQL's xmin column. An update fails if somebody else changed the run in the
    /// meantime, for example when it is cancelled at the moment it completes.
    /// </summary>
    [Timestamp]
    public uint Version { get; set; }

    public bool IsFinished => Status is not (TestRunStatus.Queued or TestRunStatus.Running);

    public void Finish(TestRunStatus status, string? errorMessage)
    {
        Status = status;
        ErrorMessage = errorMessage;
        CompletedAt = DateTime.UtcNow;
    }
}

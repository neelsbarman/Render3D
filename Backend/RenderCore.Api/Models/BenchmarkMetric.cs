namespace RenderCore.Api.Models;

/// <summary>Measurements of one benchmark. A run has one record per trial or stress stage.</summary>
public class BenchmarkMetric
{
    public Guid Id { get; set; }
    public Guid TestRunId { get; set; }
    public TestRun? TestRun { get; set; }

    /// <summary>For example "Trial 1" or "1000 objects".</summary>
    public string Stage { get; set; } = "";

    /// <summary>Position of the stage in the run.</summary>
    public int Sequence { get; set; }

    /// <summary>Repeated trials can be compared between versions, stress stages cannot.</summary>
    public bool IsTrial { get; set; }

    public double AverageFps { get; set; }
    public double AverageFrameTimeMs { get; set; }
    public double P95FrameTimeMs { get; set; }
    public double CpuFrameTimeMs { get; set; }

    /// <summary>Empty if the driver does not support GPU timing.</summary>
    public double? GpuFrameTimeMs { get; set; }

    public int DrawCalls { get; set; }
    public int ObjectCount { get; set; }
    public long MemoryBytes { get; set; }
}

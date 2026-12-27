namespace RenderCore.Api.Models;

/// <summary>Comparison of a screenshot with its reference image.</summary>
public class VisualComparison
{
    public Guid Id { get; set; }
    public Guid TestRunId { get; set; }
    public Guid? BaselineArtifactId { get; set; }
    public Guid ActualArtifactId { get; set; }
    public Guid? HeatmapArtifactId { get; set; }

    // Empty if there was no baseline to compare with.
    public double? Mae { get; set; }
    public double? ChangedPixelPercent { get; set; }
    public double? Ssim { get; set; }

    /// <summary>Allowed percentage of changed pixels.</summary>
    public double Threshold { get; set; }

    public bool Passed { get; set; }
}

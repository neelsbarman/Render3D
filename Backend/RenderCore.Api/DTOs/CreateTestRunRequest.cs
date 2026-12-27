using System.ComponentModel.DataAnnotations;

namespace RenderCore.Api.DTOs;

/// <summary>Body of POST /api/test-runs.</summary>
public class CreateTestRunRequest
{
    [Required]
    public string GraphicsApi { get; set; } = "";

    [Required]
    public string Scene { get; set; } = "";

    /// <summary>Name of the test suite. Spaces are optional.</summary>
    [Required]
    public string TestSuite { get; set; } = "";

    [Required]
    public ResolutionDto? Resolution { get; set; }

    [Required]
    [RegularExpression(@"^\d+\.\d+\.\d+$", ErrorMessage = "The engine version must look like 1.2.3.")]
    public string EngineVersion { get; set; } = "";

    /// <summary>Replaces the benchmark settings of the suite.</summary>
    public BenchmarkSettingsDto? Benchmark { get; set; }

    /// <summary>Approve the results of this run as the new baseline.</summary>
    public bool UpdateBaseline { get; set; }
}

public class ResolutionDto
{
    [Range(16, 8192)]
    public int Width { get; set; }

    [Range(16, 8192)]
    public int Height { get; set; }
}

public class BenchmarkSettingsDto
{
    [Range(0, 10000)]
    public int WarmupFrames { get; set; }

    [Range(1, 100000)]
    public int Frames { get; set; }

    [Range(1, 20)]
    public int Trials { get; set; }

    [Range(0, 1000)]
    public double MaxRegressionPercent { get; set; }
}

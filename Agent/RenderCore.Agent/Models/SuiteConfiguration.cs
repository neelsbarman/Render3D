namespace RenderCore.Agent.Models;

/// <summary>Configuration part of a test suite, see QA/Contracts/test-suite.schema.json.</summary>
public record SuiteConfiguration(
    List<string> Checks,
    int TimeoutSeconds,
    FunctionalSettings? Functional,
    VisualSettings? Visual,
    PerformanceSettings? Performance,
    StressSettings? Stress);

public record FunctionalSettings(List<string> RequiredTests);

public record VisualSettings(
    int CaptureFrame,
    int PixelTolerance,
    double MaxMae,
    double MaxChangedPixelPercent,
    double MinSsim);

public record PerformanceSettings(int WarmupFrames, int Frames, int Trials, double MaxRegressionPercent);

public record StressSettings(double MaxFrameTimeMs, List<StressStage> Stages);

public record StressStage(string Name, int Objects, int Frames);

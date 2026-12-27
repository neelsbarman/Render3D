namespace RenderCore.Api.Models;

/// <summary>Outcome of a single check inside a test run.</summary>
public class TestResult
{
    public Guid Id { get; set; }
    public Guid TestRunId { get; set; }
    public string TestName { get; set; } = "";
    public TestType TestType { get; set; }
    public TestResultStatus Status { get; set; }
    public double DurationMs { get; set; }
    public string? ErrorMessage { get; set; }
}

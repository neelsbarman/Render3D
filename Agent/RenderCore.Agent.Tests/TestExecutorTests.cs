using Microsoft.Extensions.Logging.Abstractions;
using Microsoft.Extensions.Options;
using RenderCore.Agent.Models;

namespace RenderCore.Agent.Tests;

/// <summary>Runs whole jobs, but replaces the engine and Python with a fake that writes their files.</summary>
public sealed class TestExecutorTests : IDisposable
{
    private readonly string m_directory = Path.Combine(Path.GetTempPath(), $"rendercore-agent-{Guid.NewGuid()}");
    private readonly FakeProcesses m_processes = new();
    private readonly TestExecutor m_executor;
    private readonly ArtifactCollectionService m_artifacts;
    private readonly JobResult m_result = new();

    public TestExecutorTests()
    {
        var configuration = Options.Create(new AgentConfiguration
        {
            EngineBuildsDirectory = Path.Combine(m_directory, "builds"),
            QaDirectory = Path.Combine(m_directory, "qa"),
            ArtifactDirectory = Path.Combine(m_directory, "artifacts"),
            PythonPath = "python",
        });
        var buildDirectory = Path.Combine(m_directory, "builds", "1.0.0");
        Directory.CreateDirectory(buildDirectory);
        File.WriteAllText(Path.Combine(buildDirectory, OperatingSystem.IsWindows() ? "RenderCore.exe" : "RenderCore"), "");

        var engine = new EngineRunner(m_processes, configuration);
        m_executor = new TestExecutor(engine, new QaAnalysisService(m_processes, configuration), NullLogger<TestExecutor>.Instance);
        m_artifacts = new ArtifactCollectionService(configuration);
    }

    public void Dispose() => Directory.Delete(m_directory, recursive: true);

    private async Task ExecuteAsync(SuiteConfiguration suite, string version = "1.0.0")
    {
        var job = new TestJob(Guid.NewGuid(), "OpenGL", version, "CubeScene", 1280, 720, false, suite);
        var runDirectory = m_artifacts.CreateRunDirectory(job.Id);
        await m_executor.ExecuteAsync(job, runDirectory, m_result, CancellationToken.None);
        m_result.Artifacts = m_artifacts.Collect(runDirectory);
    }

    private static SuiteConfiguration CreateSuite(params string[] checks) => new(
        [.. checks], 60,
        new FunctionalSettings(["CreateWindow", "RenderCube"]),
        new VisualSettings(60, 10, 2, 1, 0.95),
        new PerformanceSettings(10, 100, 3, 10),
        new StressSettings(50, [new StressStage("10 objects", 10, 100), new StressStage("100 objects", 100, 100)]));

    [Fact]
    public async Task CombinesTheResultsOfAllChecks()
    {
        await ExecuteAsync(CreateSuite("functional", "visual", "performance"));

        Assert.Equal(["CreateWindow", "RenderCube", "Visual regression", "Performance regression"],
            m_result.Results.Select(result => result.TestName));
        Assert.All(m_result.Results, result => Assert.Equal(TestResultStatus.Passed, result.Status));
        Assert.Equal(3, m_result.Metrics.Count);
        Assert.Equal(0.25, m_result.VisualComparison!.ChangedPixelPercent);
        Assert.Equal(3.5, m_result.FrameTimeChangePercent);
        Assert.Equal("Test GPU", m_result.Environment!.Value.GetProperty("gpuName").GetString());
        Assert.Contains(m_result.Artifacts, artifact => artifact.ArtifactType == ArtifactType.Screenshot);
        Assert.All(m_result.Artifacts, artifact => Assert.StartsWith("run-", artifact.StoragePath));
    }

    [Fact]
    public async Task MissingFunctionalCheckIsAFailure()
    {
        var suite = CreateSuite("functional") with { Functional = new FunctionalSettings(["CreateWindow", "LoadModel"]) };
        await ExecuteAsync(suite);

        var missing = Assert.Single(m_result.Results, result => result.TestName == "LoadModel");
        Assert.Equal(TestResultStatus.Failed, missing.Status);
    }

    [Fact]
    public async Task EngineCrashIsAFailedResult()
    {
        m_processes.EngineExitCode = unchecked((int)0xC0000005);
        await ExecuteAsync(CreateSuite("visual"));

        var failure = Assert.Single(m_result.Results);
        Assert.Equal(TestResultStatus.Failed, failure.Status);
        Assert.Contains("0xC0000005", failure.ErrorMessage);
        Assert.Contains(m_result.Artifacts, artifact => artifact.StoragePath.EndsWith("process.log"));
    }

    [Fact]
    public async Task EngineTimeoutIsNotATestResult()
    {
        m_processes.EngineTimesOut = true;
        await Assert.ThrowsAsync<EngineTimeoutException>(() => ExecuteAsync(CreateSuite("visual")));
    }

    [Fact]
    public async Task UnknownEngineVersionIsAnInfrastructureProblem()
    {
        await Assert.ThrowsAsync<TestInfrastructureException>(() => ExecuteAsync(CreateSuite("visual"), "9.9.9"));
        await Assert.ThrowsAsync<TestInfrastructureException>(() => ExecuteAsync(CreateSuite("visual"), "../1.0.0"));
    }

    [Fact]
    public async Task BrokenPythonScriptIsAnInfrastructureProblem()
    {
        m_processes.ScriptExitCode = 2;
        await Assert.ThrowsAsync<TestInfrastructureException>(() => ExecuteAsync(CreateSuite("visual")));
    }

    [Fact]
    public async Task StressStagesAboveTheLimitFail()
    {
        m_processes.FrameTimeMs = 80;
        await ExecuteAsync(CreateSuite("stress"));

        Assert.Equal(["Stress: 10 objects", "Stress: 100 objects"], m_result.Results.Select(result => result.TestName));
        Assert.All(m_result.Results, result => Assert.Equal(TestResultStatus.Failed, result.Status));
        Assert.All(m_result.Metrics, metric => Assert.False(metric.IsTrial));
    }
}

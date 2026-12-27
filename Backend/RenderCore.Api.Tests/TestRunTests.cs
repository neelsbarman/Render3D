using System.Net;
using System.Net.Http.Json;
using System.Text.Json;
using Microsoft.EntityFrameworkCore;
using RenderCore.Api.Data;
using RenderCore.Api.DTOs;
using RenderCore.Api.Models;
using RenderCore.Api.Services;

namespace RenderCore.Api.Tests;

/// <summary>Uses the HTTP API like the dashboard and an agent would. Every test has its own database.</summary>
public sealed class TestRunTests : IAsyncLifetime
{
    private readonly BackendFixture m_backend = new();
    private HttpClient m_dashboard = null!;
    private HttpClient m_agent = null!;

    public Task InitializeAsync()
    {
        if (!string.IsNullOrEmpty(PostgresFactAttribute.m_connectionString))
        {
            m_dashboard = m_backend.CreateClient();
            m_agent = m_backend.CreateAgentClient();
        }
        return Task.CompletedTask;
    }

    public async Task DisposeAsync() => await m_backend.DisposeAsync();

    // --------------------------------------------------------------------- helpers

    private static object CreateRequest(string suite = "VisualRegression", string scene = "PBR_Scene",
        string api = "OpenGL", string version = "1.0.0", object? benchmark = null) => new
    {
        graphicsApi = api, scene, testSuite = suite, resolution = new { width = 1920, height = 1080 },
        engineVersion = version, benchmark,
    };

    private async Task<Guid> CreateRunAsync(object? request = null)
    {
        var response = await m_dashboard.PostAsJsonAsync("/api/test-runs", request ?? CreateRequest());
        Assert.Equal(HttpStatusCode.Accepted, response.StatusCode);
        return (await ReadAsync<CreateTestRunResponse>(response)).RunId;
    }

    private Task ProcessQueueAsync() => m_backend.WithServiceAsync<TestExecutionService>(async execution =>
    {
        await execution.HandleLostAgentsAsync();
        await execution.AssignQueuedRunsAsync();
    });

    private async Task<Guid> CreateRunningRunAsync(object? request = null)
    {
        var id = await CreateRunAsync(request);
        await ProcessQueueAsync();
        (await m_agent.PostAsync($"/api/agents/jobs/{id}/start", null)).EnsureSuccessStatusCode();
        return id;
    }

    private async Task<TestRunResponse> GetRunAsync(Guid id) =>
        (await m_dashboard.GetFromJsonAsync<TestRunResponse>($"/api/test-runs/{id}", BackendFixture.m_json))!;

    private static async Task<T> ReadAsync<T>(HttpResponseMessage response) =>
        (await response.Content.ReadFromJsonAsync<T>(BackendFixture.m_json))!;

    private Task<HttpResponseMessage> CompleteAsync(Guid id, TestResultRequest request) =>
        m_agent.PostAsJsonAsync($"/api/agents/jobs/{id}/complete", request, BackendFixture.m_json);

    private static TestResultRequest CreateVisualResult(Guid id, bool passed) => new()
    {
        Results = [new SubmittedTestResult
        {
            TestName = "Visual regression", TestType = TestType.Visual, DurationMs = 100,
            Status = passed ? TestResultStatus.Passed : TestResultStatus.Failed,
            ErrorMessage = passed ? null : "3% of the pixels changed.",
        }],
        Artifacts =
        [
            new SubmittedArtifact { ArtifactType = ArtifactType.Screenshot, StoragePath = $"run-{id}/visual/actual.png" },
            new SubmittedArtifact { ArtifactType = ArtifactType.Baseline, StoragePath = $"run-{id}/visual/expected.png" },
        ],
        VisualComparison = new SubmittedVisualComparison { Mae = 0.4, ChangedPixelPercent = passed ? 0.5 : 3, Ssim = 0.99, Threshold = 1, Passed = passed },
        ExitCode = 0,
        Environment = JsonSerializer.Deserialize<JsonElement>("""{"gpuName": "Test GPU"}"""),
    };

    private async Task CompleteBenchmarkAsync(string version, params double[] frameTimes)
    {
        var id = await CreateRunningRunAsync(CreateRequest("PerformanceBenchmark", version: version));
        var request = new TestResultRequest
        {
            Results = [new SubmittedTestResult { TestName = "Performance regression", TestType = TestType.Performance }],
            Metrics = frameTimes.Select((time, index) => new SubmittedMetric
            {
                Stage = $"Trial {index + 1}", IsTrial = true, AverageFrameTimeMs = time, AverageFps = 1000 / time,
                P95FrameTimeMs = time, DrawCalls = 500,
            }).ToList(),
        };
        (await CompleteAsync(id, request)).EnsureSuccessStatusCode();
    }

    // ----------------------------------------------------------------------- tests

    [PostgresFact]
    public async Task ExampleFromTheArchitectureDocumentWorks()
    {
        await m_backend.RegisterAgentAsync(m_agent);

        var id = await CreateRunAsync();
        Assert.Equal(TestRunStatus.Queued, (await GetRunAsync(id)).Status);

        await ProcessQueueAsync();
        var job = await m_agent.GetFromJsonAsync<JobResponse>("/api/agents/jobs/next", BackendFixture.m_json);
        Assert.Equal(id, job!.Id);
        Assert.Equal("PBRScene", job.Scene);

        (await m_agent.PostAsync($"/api/agents/jobs/{id}/start", null)).EnsureSuccessStatusCode();
        Assert.Equal(TestRunStatus.Running, (await GetRunAsync(id)).Status);

        (await CompleteAsync(id, CreateVisualResult(id, passed: true))).EnsureSuccessStatusCode();

        var run = await GetRunAsync(id);
        Assert.Equal(TestRunStatus.Passed, run.Status);
        Assert.Equal("test-agent", run.AgentName);
        Assert.Equal("Test GPU", run.Environment!.Value.GetProperty("gpuName").GetString());

        var comparison = Assert.Single((await m_dashboard.GetFromJsonAsync<List<VisualComparisonResponse>>(
            $"/api/test-runs/{id}/comparisons", BackendFixture.m_json))!);
        Assert.Equal(0.5, comparison.ChangedPixelPercent);
        Assert.NotNull(comparison.BaselineArtifactId);
        Assert.Null(comparison.HeatmapArtifactId);
    }

    [PostgresFact]
    public async Task RunFailsIfOneCheckFails()
    {
        await m_backend.RegisterAgentAsync(m_agent);
        var id = await CreateRunningRunAsync();

        (await CompleteAsync(id, CreateVisualResult(id, passed: false))).EnsureSuccessStatusCode();

        var run = await GetRunAsync(id);
        Assert.Equal(TestRunStatus.Failed, run.Status);
        Assert.Contains("3% of the pixels changed", run.ErrorMessage);
    }

    [PostgresFact]
    public async Task MissingChecksAreRejected()
    {
        await m_backend.RegisterAgentAsync(m_agent);
        var id = await CreateRunningRunAsync(CreateRequest("Basic Rendering Regression"));

        var response = await CompleteAsync(id, CreateVisualResult(id, passed: true));

        Assert.Equal(HttpStatusCode.BadRequest, response.StatusCode);
        Assert.Equal(TestRunStatus.Running, (await GetRunAsync(id)).Status);
    }

    [PostgresFact]
    public async Task InvalidRequestsAreRejected()
    {
        await m_backend.RegisterAgentAsync(m_agent);

        async Task ExpectAsync(HttpStatusCode expected, object request) =>
            Assert.Equal(expected, (await m_dashboard.PostAsJsonAsync("/api/test-runs", request)).StatusCode);

        await ExpectAsync(HttpStatusCode.BadRequest, CreateRequest(suite: "Unknown"));
        await ExpectAsync(HttpStatusCode.BadRequest, CreateRequest(scene: "Unknown"));
        await ExpectAsync(HttpStatusCode.BadRequest, CreateRequest(api: "DirectX12"));
        await ExpectAsync(HttpStatusCode.BadRequest, CreateRequest(version: "latest"));
        await ExpectAsync(HttpStatusCode.BadRequest, CreateRequest(suite: "StressTest", scene: "CubeScene"));
        await ExpectAsync(HttpStatusCode.BadRequest, CreateRequest(benchmark: new { frames = 100, trials = 1 }));
        await ExpectAsync(HttpStatusCode.BadRequest, new { graphicsApi = "OpenGL" });
        // The agent only has OpenGL and does not have version 3.0.0.
        await ExpectAsync(HttpStatusCode.Conflict, CreateRequest(api: "DirectX11"));
        await ExpectAsync(HttpStatusCode.Conflict, CreateRequest(version: "3.0.0"));
        Assert.Equal(HttpStatusCode.NotFound, (await m_dashboard.GetAsync($"/api/test-runs/{Guid.NewGuid()}")).StatusCode);
    }

    [PostgresFact]
    public async Task BenchmarkSettingsReplaceTheSuiteSettings()
    {
        await m_backend.RegisterAgentAsync(m_agent);
        var benchmark = new { warmupFrames = 5, frames = 42, trials = 2, maxRegressionPercent = 25.0 };
        var id = await CreateRunAsync(CreateRequest("PerformanceBenchmark", benchmark: benchmark));

        var performance = (await GetRunAsync(id)).Configuration.GetProperty("performance");
        Assert.Equal(42, performance.GetProperty("frames").GetInt32());
        Assert.Equal(25, performance.GetProperty("maxRegressionPercent").GetDouble());
    }

    [PostgresFact]
    public async Task OnlyKnownAgentsAreAccepted()
    {
        foreach (var client in new[] { m_dashboard, m_backend.CreateAgentClient(key: "wrong"), m_backend.CreateAgentClient("stranger") })
        {
            Assert.Equal(HttpStatusCode.Unauthorized, (await client.GetAsync("/api/agents/jobs/next")).StatusCode);
            Assert.Equal(HttpStatusCode.Unauthorized, (await client.PostAsJsonAsync("/api/agents/register", new { })).StatusCode);
        }
        // The list is part of the dashboard and stays public.
        Assert.Equal(HttpStatusCode.OK, (await m_dashboard.GetAsync("/api/agents")).StatusCode);
    }

    [PostgresFact]
    public async Task AgentsCannotTouchTheJobsOfOthers()
    {
        await m_backend.RegisterAgentAsync(m_agent);
        var id = await CreateRunningRunAsync();
        var other = m_backend.CreateAgentClient(BackendFixture.m_secondAgentName);
        await m_backend.RegisterAgentAsync(other);

        var response = await other.PostAsJsonAsync($"/api/agents/jobs/{id}/complete", CreateVisualResult(id, true), BackendFixture.m_json);

        Assert.Equal(HttpStatusCode.NotFound, response.StatusCode);
        Assert.Equal(TestRunStatus.Running, (await GetRunAsync(id)).Status);
    }

    [PostgresFact]
    public async Task ArtifactsOutsideTheRunFolderAreRejected()
    {
        await m_backend.RegisterAgentAsync(m_agent);
        var id = await CreateRunningRunAsync();

        foreach (var path in new[] { "../secret.txt", $"run-{id}/../../secret.txt", "C:/Windows/win.ini", "/etc/passwd", $"run-{Guid.NewGuid()}/actual.png" })
        {
            var request = CreateVisualResult(id, passed: true);
            request.Artifacts[0].StoragePath = path;
            Assert.Equal(HttpStatusCode.BadRequest, (await CompleteAsync(id, request)).StatusCode);
        }
    }

    [PostgresFact]
    public async Task ArtifactContentCanBeDownloaded()
    {
        await m_backend.RegisterAgentAsync(m_agent);
        var id = await CreateRunningRunAsync();
        Directory.CreateDirectory(Path.Combine(m_backend.ArtifactDirectory, $"run-{id}", "visual"));
        await File.WriteAllTextAsync(Path.Combine(m_backend.ArtifactDirectory, $"run-{id}", "visual", "actual.png"), "image");
        (await CompleteAsync(id, CreateVisualResult(id, true))).EnsureSuccessStatusCode();

        var artifacts = (await m_dashboard.GetFromJsonAsync<List<ArtifactResponse>>($"/api/test-runs/{id}/artifacts", BackendFixture.m_json))!;
        var screenshot = artifacts.Single(artifact => artifact.ArtifactType == ArtifactType.Screenshot);
        var missingFile = artifacts.Single(artifact => artifact.ArtifactType == ArtifactType.Baseline);

        var response = await m_dashboard.GetAsync($"/api/artifacts/{screenshot.Id}/content");
        Assert.Equal("image/png", response.Content.Headers.ContentType!.MediaType);
        Assert.Equal("image", await response.Content.ReadAsStringAsync());
        Assert.Equal(HttpStatusCode.NotFound, (await m_dashboard.GetAsync($"/api/artifacts/{missingFile.Id}/content")).StatusCode);
    }

    [PostgresFact]
    public async Task CancellingStopsTheAgent()
    {
        await m_backend.RegisterAgentAsync(m_agent);
        var id = await CreateRunningRunAsync();

        async Task<bool> MustStopAsync() => (await ReadAsync<HeartbeatResponse>(
            await m_agent.PostAsJsonAsync("/api/agents/heartbeat", new HeartbeatRequest { CurrentRunId = id }))).StopCurrentRun;

        Assert.False(await MustStopAsync());
        (await m_dashboard.PostAsync($"/api/test-runs/{id}/cancel", null)).EnsureSuccessStatusCode();
        Assert.True(await MustStopAsync());

        // A result that arrives too late does not overwrite the status.
        Assert.Equal(HttpStatusCode.Conflict, (await CompleteAsync(id, CreateVisualResult(id, true))).StatusCode);
        Assert.Equal(TestRunStatus.Cancelled, (await GetRunAsync(id)).Status);
        Assert.Equal(HttpStatusCode.Conflict, (await m_dashboard.PostAsync($"/api/test-runs/{id}/cancel", null)).StatusCode);
    }

    [PostgresFact]
    public async Task LostAgentsProduceAnErrorAndQueuedRunsMoveOn()
    {
        await m_backend.RegisterAgentAsync(m_agent);
        var runningId = await CreateRunningRunAsync();
        var queuedId = await CreateRunAsync();

        await m_backend.WithServiceAsync<RenderCoreDbContext>(database => database.TestAgents.ExecuteUpdateAsync(agents =>
            agents.SetProperty(agent => agent.LastHeartbeat, DateTime.UtcNow.AddMinutes(-5))));
        var secondAgent = m_backend.CreateAgentClient(BackendFixture.m_secondAgentName);
        await m_backend.RegisterAgentAsync(secondAgent);
        await ProcessQueueAsync();

        var lostRun = await GetRunAsync(runningId);
        Assert.Equal(TestRunStatus.Error, lostRun.Status);
        Assert.Contains("stopped responding", lostRun.ErrorMessage);
        Assert.Equal(queuedId, (await secondAgent.GetFromJsonAsync<JobResponse>("/api/agents/jobs/next", BackendFixture.m_json))!.Id);
    }

    [PostgresFact]
    public async Task TimeoutsAreDifferentFromFailures()
    {
        await m_backend.RegisterAgentAsync(m_agent);
        var id = await CreateRunningRunAsync();

        var failure = new JobFailureRequest { Status = TestRunStatus.TimedOut, ErrorMessage = "The engine did not finish." };
        (await m_agent.PostAsJsonAsync($"/api/agents/jobs/{id}/fail", failure, BackendFixture.m_json)).EnsureSuccessStatusCode();

        Assert.Equal(TestRunStatus.TimedOut, (await GetRunAsync(id)).Status);
    }

    [PostgresFact]
    public async Task RunsCanBeFiltered()
    {
        await m_backend.RegisterAgentAsync(m_agent);
        var id = await CreateRunningRunAsync();
        await CompleteAsync(id, CreateVisualResult(id, passed: false));
        await CreateRunAsync(CreateRequest("FunctionalTests"));

        async Task<int> CountAsync(string query) => (await m_dashboard.GetFromJsonAsync<PagedResponse<TestRunResponse>>(
            $"/api/test-runs?{query}", BackendFixture.m_json))!.TotalCount;

        Assert.Equal(2, await CountAsync(""));
        Assert.Equal(1, await CountAsync("status=Failed"));
        Assert.Equal(1, await CountAsync("testSuite=Functional%20Tests"));
        Assert.Equal(0, await CountAsync("graphicsApi=DirectX11"));
        Assert.Equal(2, await CountAsync($"from={DateTime.UtcNow.AddHours(-1):O}&to={DateTime.UtcNow.AddHours(1):O}"));
        Assert.Equal(0, await CountAsync($"to={DateTime.UtcNow.AddHours(-1):O}"));
    }

    [PostgresFact]
    public async Task VersionsCanBeCompared()
    {
        await m_backend.RegisterAgentAsync(m_agent);
        await CompleteBenchmarkAsync("1.0.0", 8.0, 30.0, 8.2);
        await CompleteBenchmarkAsync("1.1.0", 9.5, 9.6, 9.7);

        var workload = Assert.Single((await m_dashboard.GetFromJsonAsync<List<BenchmarkWorkloadResponse>>(
            "/api/benchmarks/workloads", BackendFixture.m_json))!);
        Assert.Equal(["1.0.0", "1.1.0"], workload.EngineVersions);

        var url = $"/api/benchmarks/compare?baselineVersion=1.0.0&currentVersion=1.1.0&scene=PBRScene&graphicsApi=OpenGL" +
                  $"&width=1920&height=1080&agentId={workload.AgentId}";
        var comparison = (await m_dashboard.GetFromJsonAsync<BenchmarkComparisonResponse>(url, BackendFixture.m_json))!;
        Assert.Equal(8.2, comparison.Baseline.AverageFrameTimeMs); // median, not the disturbed 30 ms trial
        Assert.Equal(9.6, comparison.Current.AverageFrameTimeMs);
        Assert.Equal(17.07, comparison.FrameTimeChangePercent, 0.01);
        Assert.True(comparison.IsRegression);
        Assert.Equal(2, comparison.History.Count);

        Assert.Equal(HttpStatusCode.NotFound, (await m_dashboard.GetAsync(url.Replace("1.1.0", "2.0.0"))).StatusCode);

        var summary = (await m_dashboard.GetFromJsonAsync<DashboardSummaryResponse>("/api/dashboard/summary", BackendFixture.m_json))!;
        Assert.Equal(2, summary.TotalRuns);
        Assert.Equal(2, summary.PassedRuns);
    }
}

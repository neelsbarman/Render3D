using System.Text.Json;
using System.Text.Json.Nodes;
using Microsoft.Extensions.Options;
using RenderCore.Api.Configuration;
using RenderCore.Api.DTOs;
using RenderCore.Api.Models;
using RenderCore.Api.Repositories;

namespace RenderCore.Api.Services;

/// <summary>Creates, lists and cancels test runs on behalf of the dashboard.</summary>
public class TestRunService(
    TestRunRepository testRuns,
    TestSuiteRepository testSuites,
    AgentRepository agents,
    IOptions<TestOptions> testOptions)
{
    private const int m_maxPageSize = 100;

    public async Task<TestRun> CreateAsync(CreateTestRunRequest request)
    {
        var suite = (await testSuites.GetActiveAsync()).FirstOrDefault(s => HasSameName(s.Name, request.TestSuite))
            ?? throw new InvalidRequestException($"The test suite '{request.TestSuite}' does not exist.");

        if (!testOptions.Value.GraphicsApis.Contains(request.GraphicsApi))
        {
            throw new InvalidRequestException($"The graphics API '{request.GraphicsApi}' is not supported.");
        }

        var configuration = JsonNode.Parse(suite.Configuration)!.AsObject();
        var scene = FindScene(request.Scene, configuration);
        ApplyBenchmarkSettings(configuration, request.Benchmark);

        // A busy agent is fine because the run can wait. Without any suitable agent it would wait forever.
        var hasAgent = (await agents.GetAllAsync()).Any(agent =>
            agent.Status != AgentStatus.Offline && CanExecute(agent, request.GraphicsApi, request.EngineVersion));
        if (!hasAgent)
        {
            throw new ConflictException(
                $"No connected agent can run engine {request.EngineVersion} with {request.GraphicsApi}.");
        }

        var run = new TestRun
        {
            Id = Guid.NewGuid(),
            TestSuiteId = suite.Id,
            GraphicsApi = request.GraphicsApi,
            EngineVersion = request.EngineVersion,
            SceneName = scene,
            Width = request.Resolution!.Width,
            Height = request.Resolution.Height,
            Configuration = configuration.ToJsonString(),
            UpdateBaseline = request.UpdateBaseline,
            Status = TestRunStatus.Queued,
            CreatedAt = DateTime.UtcNow,
        };
        testRuns.Add(run);
        await testRuns.SaveChangesAsync();
        return run;
    }

    public async Task<TestRun> GetAsync(Guid id) =>
        await testRuns.FindAsync(id) ?? throw new NotFoundException($"The test run {id} does not exist.");

    public async Task<PagedResponse<TestRunResponse>> SearchAsync(TestRunFilter filter)
    {
        filter.Page = Math.Max(filter.Page, 1);
        filter.PageSize = Math.Clamp(filter.PageSize, 1, m_maxPageSize);

        var (runs, totalCount) = await testRuns.SearchAsync(filter);
        return new PagedResponse<TestRunResponse>(
            runs.Select(TestRunResponse.FromModel).ToList(), totalCount, filter.Page, filter.PageSize);
    }

    public async Task<List<TestResult>> GetResultsAsync(Guid id)
    {
        await RequireRunAsync(id);
        return await testRuns.GetResultsAsync(id);
    }

    public async Task<List<Artifact>> GetArtifactsAsync(Guid id)
    {
        await RequireRunAsync(id);
        return await testRuns.GetArtifactsAsync(id);
    }

    /// <summary>
    /// Queued runs are cancelled immediately. For running ones, the agent is told to stop the
    /// engine with its next heartbeat.
    /// </summary>
    public async Task<TestRun> CancelAsync(Guid id)
    {
        var run = await GetAsync(id);
        if (run.IsFinished)
        {
            throw new ConflictException($"The test run has already finished with status {run.Status}.");
        }
        run.Finish(TestRunStatus.Cancelled, "Cancelled by the user.");
        await testRuns.SaveChangesAsync();
        return run;
    }

    public async Task RequireRunAsync(Guid id)
    {
        if (!await testRuns.ExistsAsync(id))
        {
            throw new NotFoundException($"The test run {id} does not exist.");
        }
    }

    public static bool CanExecute(TestAgent agent, string graphicsApi, string engineVersion) =>
        agent.SupportedApis.Contains(graphicsApi) && agent.EngineVersions.Contains(engineVersion);

    // Accepts "PBR_Scene" for "PBRScene" and "VisualRegression" for "Visual Regression".
    private static bool HasSameName(string first, string second)
    {
        static string Normalize(string name) => name.Replace(" ", "").Replace("_", "");
        return string.Equals(Normalize(first), Normalize(second), StringComparison.OrdinalIgnoreCase);
    }

    private string FindScene(string requestedScene, JsonObject configuration)
    {
        var scene = testOptions.Value.Scenes.FirstOrDefault(name => HasSameName(name, requestedScene))
            ?? throw new InvalidRequestException($"The scene '{requestedScene}' does not exist.");

        var requiredScene = configuration["scene"]?.GetValue<string>();
        if (requiredScene is not null && requiredScene != scene)
        {
            throw new InvalidRequestException($"This test suite only works with the scene {requiredScene}.");
        }
        return scene;
    }

    private static void ApplyBenchmarkSettings(JsonObject configuration, BenchmarkSettingsDto? settings)
    {
        if (settings is null)
        {
            return;
        }
        if (!configuration.ContainsKey("performance"))
        {
            throw new InvalidRequestException("This test suite has no benchmark, so it cannot use benchmark settings.");
        }
        configuration["performance"] = JsonSerializer.SerializeToNode(settings, JsonSerializerOptions.Web);
    }
}

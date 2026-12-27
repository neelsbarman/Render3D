using Microsoft.AspNetCore.Mvc;
using RenderCore.Api.DTOs;
using RenderCore.Api.Services;

namespace RenderCore.Api.Controllers;

[ApiController]
[Route("api/test-runs")]
public class TestRunsController(
    TestRunService testRuns,
    BenchmarkService benchmarks,
    VisualRegressionService visualRegression) : ControllerBase
{
    [HttpPost]
    public async Task<ActionResult<CreateTestRunResponse>> Create(CreateTestRunRequest request)
    {
        var run = await testRuns.CreateAsync(request);

        // 202 instead of 201: the test is accepted, but it has not been executed yet.
        return AcceptedAtAction(nameof(Get), new { id = run.Id },
            new CreateTestRunResponse(run.Id, run.Status, "Test run created successfully"));
    }

    [HttpGet]
    public Task<PagedResponse<TestRunResponse>> List([FromQuery] TestRunFilter filter) => testRuns.SearchAsync(filter);

    [HttpGet("{id:guid}")]
    public async Task<TestRunResponse> Get(Guid id) => TestRunResponse.FromModel(await testRuns.GetAsync(id));

    [HttpPost("{id:guid}/cancel")]
    public async Task<TestRunResponse> Cancel(Guid id) => TestRunResponse.FromModel(await testRuns.CancelAsync(id));

    [HttpGet("{id:guid}/results")]
    public async Task<IEnumerable<TestResultResponse>> GetResults(Guid id) =>
        (await testRuns.GetResultsAsync(id)).Select(TestResultResponse.FromModel);

    [HttpGet("{id:guid}/metrics")]
    public async Task<IEnumerable<BenchmarkMetricResponse>> GetMetrics(Guid id)
    {
        await testRuns.RequireRunAsync(id);
        return (await benchmarks.GetForRunAsync(id)).Select(BenchmarkMetricResponse.FromModel);
    }

    [HttpGet("{id:guid}/artifacts")]
    public async Task<IEnumerable<ArtifactResponse>> GetArtifacts(Guid id) =>
        (await testRuns.GetArtifactsAsync(id)).Select(ArtifactResponse.FromModel);

    [HttpGet("{id:guid}/comparisons")]
    public async Task<IEnumerable<VisualComparisonResponse>> GetComparisons(Guid id)
    {
        await testRuns.RequireRunAsync(id);
        return (await visualRegression.GetForRunAsync(id)).Select(VisualComparisonResponse.FromModel);
    }
}

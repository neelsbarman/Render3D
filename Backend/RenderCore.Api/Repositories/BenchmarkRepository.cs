using Microsoft.EntityFrameworkCore;
using RenderCore.Api.Data;
using RenderCore.Api.Models;

namespace RenderCore.Api.Repositories;

public class BenchmarkRepository(RenderCoreDbContext database)
{
    public Task<List<BenchmarkMetric>> GetForRunAsync(Guid runId) =>
        database.BenchmarkMetrics.AsNoTracking().Where(metric => metric.TestRunId == runId)
            .OrderBy(metric => metric.Sequence).ToListAsync();

    /// <summary>Finished runs that contain benchmark trials, oldest first.</summary>
    public Task<List<TestRun>> GetBenchmarkedRunsAsync() =>
        database.TestRuns.AsNoTracking()
            .Include(run => run.Agent)
            .Include(run => run.Metrics.Where(metric => metric.IsTrial))
            .Where(run => run.AgentId != null && run.CompletedAt != null && run.Metrics.Any(metric => metric.IsTrial))
            .OrderBy(run => run.CompletedAt)
            .ToListAsync();

    public Task<double?> GetAverageFpsAsync() =>
        database.BenchmarkMetrics.Where(metric => metric.IsTrial).AverageAsync(metric => (double?)metric.AverageFps);
}

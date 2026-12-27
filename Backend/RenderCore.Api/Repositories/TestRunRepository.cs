using Microsoft.EntityFrameworkCore;
using RenderCore.Api.Data;
using RenderCore.Api.DTOs;
using RenderCore.Api.Models;

namespace RenderCore.Api.Repositories;

public class TestRunRepository(RenderCoreDbContext database)
{
    private IQueryable<TestRun> RunsWithDetails => database.TestRuns.Include(run => run.TestSuite).Include(run => run.Agent);

    public void Add(TestRun run) => database.TestRuns.Add(run);

    public Task SaveChangesAsync() => database.SaveChangesAsync();

    public Task<TestRun?> FindAsync(Guid id) => RunsWithDetails.FirstOrDefaultAsync(run => run.Id == id);

    public Task<bool> ExistsAsync(Guid id) => database.TestRuns.AnyAsync(run => run.Id == id);

    public async Task<(List<TestRun> Runs, int TotalCount)> SearchAsync(TestRunFilter filter)
    {
        var query = RunsWithDetails.AsNoTracking();

        if (!string.IsNullOrEmpty(filter.GraphicsApi))
        {
            query = query.Where(run => run.GraphicsApi == filter.GraphicsApi);
        }
        if (filter.Status is not null)
        {
            query = query.Where(run => run.Status == filter.Status);
        }
        if (!string.IsNullOrEmpty(filter.TestSuite))
        {
            query = query.Where(run => run.TestSuite!.Name == filter.TestSuite);
        }
        if (filter.From is { } from)
        {
            query = query.Where(run => run.CreatedAt >= from.UtcDateTime);
        }
        if (filter.To is { } to)
        {
            query = query.Where(run => run.CreatedAt < to.UtcDateTime);
        }

        var totalCount = await query.CountAsync();
        var runs = await query
            .OrderByDescending(run => run.CreatedAt)
            .Skip((filter.Page - 1) * filter.PageSize)
            .Take(filter.PageSize)
            .ToListAsync();
        return (runs, totalCount);
    }

    public Task<List<TestRun>> GetByStatusAsync(TestRunStatus status) =>
        RunsWithDetails.Where(run => run.Status == status).OrderBy(run => run.CreatedAt).ToListAsync();

    public Task<TestRun?> FindNextJobAsync(Guid agentId) =>
        database.TestRuns
            .Where(run => run.AgentId == agentId && run.Status == TestRunStatus.Queued)
            .OrderBy(run => run.CreatedAt)
            .FirstOrDefaultAsync();

    public Task<List<TestRun>> GetRunningOnAgentAsync(Guid agentId) =>
        database.TestRuns.Where(run => run.AgentId == agentId && run.Status == TestRunStatus.Running).ToListAsync();

    public Task<Dictionary<TestRunStatus, int>> CountByStatusAsync() =>
        database.TestRuns.GroupBy(run => run.Status).ToDictionaryAsync(group => group.Key, group => group.Count());

    /// <summary>Newest runs that failed because they were slower than the baseline.</summary>
    public Task<List<TestRun>> GetRecentRegressionsAsync(int count) =>
        RunsWithDetails.AsNoTracking()
            .Where(run => run.FrameTimeChangePercent != null && run.Results.Any(result =>
                result.TestType == TestType.Performance && result.Status == TestResultStatus.Failed))
            .OrderByDescending(run => run.CompletedAt)
            .Take(count)
            .ToListAsync();

    public Task<List<TestResult>> GetResultsAsync(Guid runId) =>
        database.TestResults.AsNoTracking().Where(result => result.TestRunId == runId)
            .OrderBy(result => result.TestType).ThenBy(result => result.TestName).ToListAsync();

    public Task<List<VisualComparison>> GetComparisonsAsync(Guid runId) =>
        database.VisualComparisons.AsNoTracking().Where(comparison => comparison.TestRunId == runId).ToListAsync();

    public Task<List<Artifact>> GetArtifactsAsync(Guid runId) =>
        database.Artifacts.AsNoTracking().Where(artifact => artifact.TestRunId == runId)
            .OrderBy(artifact => artifact.StoragePath).ToListAsync();

    public Task<Artifact?> FindArtifactAsync(Guid artifactId) =>
        database.Artifacts.AsNoTracking().FirstOrDefaultAsync(artifact => artifact.Id == artifactId);
}

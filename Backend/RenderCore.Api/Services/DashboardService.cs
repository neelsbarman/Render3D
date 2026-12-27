using RenderCore.Api.DTOs;
using RenderCore.Api.Models;
using RenderCore.Api.Repositories;

namespace RenderCore.Api.Services;

/// <summary>Collects the numbers for the overview page.</summary>
public class DashboardService(TestRunRepository testRuns, BenchmarkRepository benchmarks)
{
    private const int m_recentCount = 5;

    public async Task<DashboardSummaryResponse> GetSummaryAsync()
    {
        var counts = await testRuns.CountByStatusAsync();
        int Count(params TestRunStatus[] statuses) => statuses.Sum(status => counts.GetValueOrDefault(status));

        var (recentRuns, _) = await testRuns.SearchAsync(new TestRunFilter { PageSize = m_recentCount });
        var regressions = await testRuns.GetRecentRegressionsAsync(m_recentCount);

        return new DashboardSummaryResponse(
            counts.Values.Sum(),
            Count(TestRunStatus.Passed),
            Count(TestRunStatus.Failed),
            Count(TestRunStatus.Queued, TestRunStatus.Running),
            await benchmarks.GetAverageFpsAsync(),
            regressions.Select(TestRunResponse.FromModel).ToList(),
            recentRuns.Select(TestRunResponse.FromModel).ToList());
    }
}

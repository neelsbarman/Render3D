using RenderCore.Api.DTOs;
using RenderCore.Api.Models;
using RenderCore.Api.Repositories;

namespace RenderCore.Api.Services;

/// <summary>Compares benchmark results of different engine versions.</summary>
public class BenchmarkService(BenchmarkRepository benchmarks)
{
    /// <summary>Same limit as in the QA test suites.</summary>
    private const double m_allowedRegressionPercent = 10.0;

    public Task<List<BenchmarkMetric>> GetForRunAsync(Guid runId) => benchmarks.GetForRunAsync(runId);

    /// <summary>
    /// Groups the benchmarked runs by machine, scene, API and resolution. Results are only
    /// comparable inside such a group.
    /// </summary>
    public async Task<List<BenchmarkWorkloadResponse>> GetWorkloadsAsync()
    {
        var runs = await benchmarks.GetBenchmarkedRunsAsync();
        return runs
            .GroupBy(run => new { AgentId = run.AgentId!.Value, run.SceneName, run.GraphicsApi, run.Width, run.Height })
            .Select(group => new BenchmarkWorkloadResponse(
                group.Key.AgentId,
                group.First().Agent!.Name,
                group.Key.SceneName,
                group.Key.GraphicsApi,
                group.Key.Width,
                group.Key.Height,
                group.Select(run => run.EngineVersion).Distinct().OrderBy(Version.Parse).ToList()))
            .OrderBy(workload => workload.Scene).ThenBy(workload => workload.GraphicsApi)
            .ToList();
    }

    public async Task<BenchmarkComparisonResponse> CompareAsync(BenchmarkCompareQuery query)
    {
        var history = (await benchmarks.GetBenchmarkedRunsAsync())
            .Where(run => run.AgentId == query.AgentId && run.SceneName == query.Scene &&
                          run.GraphicsApi == query.GraphicsApi && run.Width == query.Width && run.Height == query.Height &&
                          (run.EngineVersion == query.BaselineVersion || run.EngineVersion == query.CurrentVersion))
            .Select(Summarize)
            .ToList();

        var baseline = FindNewest(history, query.BaselineVersion);
        var current = FindNewest(history, query.CurrentVersion);
        var change = 100.0 * (current.AverageFrameTimeMs - baseline.AverageFrameTimeMs) / baseline.AverageFrameTimeMs;

        return new BenchmarkComparisonResponse(
            baseline, current, change, m_allowedRegressionPercent, change > m_allowedRegressionPercent, history);
    }

    private static BenchmarkSummary FindNewest(List<BenchmarkSummary> history, string version) =>
        history.FindLast(summary => summary.EngineVersion == version)
        ?? throw new NotFoundException($"There are no benchmark results of version {version} for this workload.");

    private static BenchmarkSummary Summarize(TestRun run)
    {
        var trials = run.Metrics;
        var gpuTimes = trials.Where(trial => trial.GpuFrameTimeMs != null).Select(trial => trial.GpuFrameTimeMs!.Value).ToList();
        var frameTime = Median(trials.Select(trial => trial.AverageFrameTimeMs));

        return new BenchmarkSummary(
            run.Id,
            run.EngineVersion,
            run.CompletedAt!.Value,
            1000.0 / frameTime,
            frameTime,
            Median(trials.Select(trial => trial.P95FrameTimeMs)),
            Median(trials.Select(trial => trial.CpuFrameTimeMs)),
            gpuTimes.Count > 0 ? Median(gpuTimes) : null,
            trials[0].DrawCalls,
            trials[0].ObjectCount,
            trials[0].MemoryBytes);
    }

    private static double Median(IEnumerable<double> values)
    {
        var sorted = values.Order().ToList();
        var middle = sorted.Count / 2;
        return sorted.Count % 2 == 1 ? sorted[middle] : (sorted[middle - 1] + sorted[middle]) / 2;
    }
}

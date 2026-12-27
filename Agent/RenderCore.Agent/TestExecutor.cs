using System.Text.Json;
using RenderCore.Agent.Models;

namespace RenderCore.Agent;

/// <summary>Carries out all checks of a job and collects their results.</summary>
public class TestExecutor(EngineRunner engine, QaAnalysisService analysis, ILogger<TestExecutor> logger)
{
    /// <summary>
    /// Adds everything to the given result, so the parts that are already done are not lost
    /// when a later step throws an exception.
    /// </summary>
    public async Task ExecuteAsync(TestJob job, string runDirectory, JobResult result, CancellationToken cancellationToken)
    {
        foreach (var check in job.Configuration.Checks)
        {
            logger.LogInformation("Run {Run}: starting {Check} check", job.Id, check);
            var directory = Path.Combine(runDirectory, check);
            try
            {
                await (check switch
                {
                    "functional" => RunFunctionalAsync(job, Require(job.Configuration.Functional), directory, result, cancellationToken),
                    "visual" => RunVisualAsync(job, Require(job.Configuration.Visual), directory, result, cancellationToken),
                    "performance" => RunPerformanceAsync(job, Require(job.Configuration.Performance), directory, result, cancellationToken),
                    "stress" => RunStressAsync(job, Require(job.Configuration.Stress), directory, result, cancellationToken),
                    _ => throw new TestInfrastructureException($"This agent does not know the check '{check}'."),
                });
            }
            catch (EngineFailedException exception)
            {
                // The engine is what we are testing, so its failure is a test result. The other
                // checks still run: they show whether only one feature is broken.
                result.Results.Add(new TestResult($"Engine ({check})", GetTestType(check), TestResultStatus.Failed, 0,
                    exception.Message));
            }
        }
    }

    private async Task RunFunctionalAsync(TestJob job, FunctionalSettings settings, string directory, JobResult result,
        CancellationToken cancellationToken)
    {
        await RunEngineAsync(job, ["--functional"], directory, result, cancellationToken);

        var report = await JsonFile.ReadAsync<FunctionalReport>(Path.Combine(directory, "functional.json"));
        result.Results.AddRange(report.Tests.Select(test =>
            new TestResult(test.Name, TestType.Functional, test.Status, test.DurationMs, test.ErrorMessage)));

        // An older engine might not have a check yet. That must not look like a success.
        var missingTests = settings.RequiredTests.Except(report.Tests.Select(test => test.Name));
        result.Results.AddRange(missingTests.Select(name => new TestResult(name, TestType.Functional,
            TestResultStatus.Failed, 0, "The engine did not run this required check.")));
    }

    private async Task RunVisualAsync(TestJob job, VisualSettings settings, string directory, JobResult result,
        CancellationToken cancellationToken)
    {
        var process = await RunEngineAsync(job, ["--capture", "--capture-frame", $"{settings.CaptureFrame}"], directory,
            result, cancellationToken);
        var report = await analysis.CompareImagesAsync(job, settings, directory, cancellationToken);

        result.VisualComparison = new VisualComparison(report.Mae, report.ChangedPixelPercent, report.Ssim,
            settings.MaxChangedPixelPercent, report.Passed);
        result.Results.Add(new TestResult("Visual regression", TestType.Visual, ToStatus(report.Passed),
            process.Duration.TotalMilliseconds, report.Passed ? null : report.Message));
    }

    private async Task RunPerformanceAsync(TestJob job, PerformanceSettings settings, string directory, JobResult result,
        CancellationToken cancellationToken)
    {
        var trialDirectories = new List<string>();
        var duration = TimeSpan.Zero;
        for (var trial = 1; trial <= settings.Trials; trial++)
        {
            var trialDirectory = Path.Combine(directory, $"trial-{trial}");
            var process = await RunBenchmarkAsync(job, $"Trial {trial}", isTrial: true,
                ["--warmup", $"{settings.WarmupFrames}", "--frames", $"{settings.Frames}"], trialDirectory, result, cancellationToken);
            trialDirectories.Add(trialDirectory);
            duration += process.Duration;
        }

        var report = await analysis.CheckPerformanceAsync(job, settings, trialDirectories, directory, cancellationToken);
        result.FrameTimeChangePercent = report.RegressionPercent;
        result.Results.Add(new TestResult("Performance regression", TestType.Performance, ToStatus(report.Passed),
            duration.TotalMilliseconds, report.Passed ? null : report.Message));
    }

    private async Task RunStressAsync(TestJob job, StressSettings settings, string directory, JobResult result,
        CancellationToken cancellationToken)
    {
        for (var i = 0; i < settings.Stages.Count; i++)
        {
            var stage = settings.Stages[i];
            var testName = $"Stress: {stage.Name}";
            try
            {
                var process = await RunBenchmarkAsync(job, stage.Name, isTrial: false,
                    ["--objects", $"{stage.Objects}", "--frames", $"{stage.Frames}"],
                    Path.Combine(directory, $"stage-{i + 1}"), result, cancellationToken);

                var frameTime = result.Metrics[^1].AverageFrameTimeMs;
                var passed = frameTime <= settings.MaxFrameTimeMs;
                result.Results.Add(new TestResult(testName, TestType.Performance, ToStatus(passed),
                    process.Duration.TotalMilliseconds,
                    passed ? null : $"The average frame time is {frameTime:F1} ms, allowed are {settings.MaxFrameTimeMs:F1} ms."));
            }
            catch (EngineFailedException exception)
            {
                // Report which stage broke the engine and continue with the next one.
                result.Results.Add(new TestResult(testName, TestType.Performance, TestResultStatus.Failed, 0, exception.Message));
            }
        }
    }

    private async Task<ProcessResult> RunBenchmarkAsync(TestJob job, string stage, bool isTrial, string[] arguments,
        string directory, JobResult result, CancellationToken cancellationToken)
    {
        var process = await RunEngineAsync(job, ["--benchmark", .. arguments], directory, result, cancellationToken);
        var metrics = (await JsonFile.ReadAsync<EngineResult>(Path.Combine(directory, "result.json"))).Metrics
            ?? throw new TestInfrastructureException("The engine did not report any benchmark metrics.");

        result.Metrics.Add(new BenchmarkMetric(stage, isTrial, metrics.AverageFps, metrics.AverageFrameTimeMs,
            metrics.P95FrameTimeMs, metrics.CpuFrameTimeMs, metrics.GpuFrameTimeMs, metrics.DrawCalls,
            metrics.ObjectCount, metrics.MemoryBytes));
        return process;
    }

    private async Task<ProcessResult> RunEngineAsync(TestJob job, string[] arguments, string directory, JobResult result,
        CancellationToken cancellationToken)
    {
        string[] allArguments = ["--scene", job.Scene, "--resolution", $"{job.Width}x{job.Height}", .. arguments];
        var (_, process) = await engine.RunAsync(job.EngineVersion, job.GraphicsApi, allArguments, directory,
            TimeSpan.FromSeconds(job.Configuration.TimeoutSeconds), cancellationToken);

        result.ExitCode = process.ExitCode;
        result.PeakMemoryBytes = Math.Max(result.PeakMemoryBytes ?? 0, process.PeakMemoryBytes);
        result.Environment ??= await JsonFile.ReadAsync<JsonElement>(Path.Combine(directory, "environment.json"));
        return process;
    }

    private static T Require<T>(T? settings) where T : class =>
        settings ?? throw new TestInfrastructureException($"The test suite has no {typeof(T).Name}.");

    private static TestResultStatus ToStatus(bool passed) => passed ? TestResultStatus.Passed : TestResultStatus.Failed;

    private static TestType GetTestType(string check) => check switch
    {
        "functional" => TestType.Functional,
        "visual" => TestType.Visual,
        _ => TestType.Performance,
    };
}

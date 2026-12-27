using System.Globalization;
using Microsoft.Extensions.Options;
using RenderCore.Agent.Models;

namespace RenderCore.Agent;

/// <summary>Runs the Python scripts that compare screenshots and benchmark results.</summary>
public class QaAnalysisService(ProcessExecutionService processes, IOptions<AgentConfiguration> configuration)
{
    private static readonly TimeSpan m_scriptTimeout = TimeSpan.FromMinutes(2);

    public async Task<VisualReport> CompareImagesAsync(
        TestJob job, VisualSettings settings, string directory, CancellationToken cancellationToken)
    {
        var baseline = GetBaselinePath(job, ".png");
        if (File.Exists(baseline) && !job.UpdateBaseline)
        {
            // Keep a copy with the results, because the baseline may be replaced later.
            File.Copy(baseline, Path.Combine(directory, "expected.png"), overwrite: true);
        }

        List<string> arguments =
        [
            Path.Combine(configuration.Value.QaDirectory, "VisualRegression", "image_compare.py"),
            "--baseline", baseline,
            "--actual", Path.Combine(directory, "actual.png"),
            "--output", directory,
            "--pixel-tolerance", Format(settings.PixelTolerance),
            "--max-mae", Format(settings.MaxMae),
            "--max-changed-percent", Format(settings.MaxChangedPixelPercent),
            "--min-ssim", Format(settings.MinSsim),
        ];
        if (job.UpdateBaseline)
        {
            arguments.Add("--update-baseline");
        }

        await RunScriptAsync(arguments, cancellationToken);
        if (job.UpdateBaseline)
        {
            File.Copy(baseline, Path.Combine(directory, "expected.png"), overwrite: true);
        }
        return await JsonFile.ReadAsync<VisualReport>(Path.Combine(directory, "visual-result.json"));
    }

    public async Task<PerformanceReport> CheckPerformanceAsync(
        TestJob job, PerformanceSettings settings, List<string> trialDirectories, string directory,
        CancellationToken cancellationToken)
    {
        List<string> arguments =
        [
            Path.Combine(configuration.Value.QaDirectory, "Performance", "regression_detector.py"),
            .. trialDirectories.Select(trial => Path.Combine(trial, "metrics.json")),
            "--baseline", GetBaselinePath(job, ".performance.json"),
            "--environment", Path.Combine(trialDirectories[0], "environment.json"),
            "--output", directory,
            "--max-regression", Format(settings.MaxRegressionPercent),
        ];
        if (job.UpdateBaseline)
        {
            arguments.Add("--update-baseline");
        }

        await RunScriptAsync(arguments, cancellationToken);
        return await JsonFile.ReadAsync<PerformanceReport>(Path.Combine(directory, "performance-result.json"));
    }

    private string GetBaselinePath(TestJob job, string extension) =>
        Path.Combine(configuration.Value.QaDirectory, "Baselines", job.GraphicsApi,
            $"{job.Scene}_{job.Width}x{job.Height}{extension}");

    private async Task RunScriptAsync(List<string> arguments, CancellationToken cancellationToken)
    {
        ProcessResult process;
        try
        {
            process = await processes.RunAsync(configuration.Value.PythonPath, arguments,
                configuration.Value.QaDirectory, m_scriptTimeout, cancellationToken);
        }
        catch (System.ComponentModel.Win32Exception exception)
        {
            throw new TestInfrastructureException($"Cannot start Python ({configuration.Value.PythonPath}): {exception.Message}");
        }

        // 0 = passed, 1 = failed. Everything else means that the script itself had a problem.
        if (process.TimedOut || process.ExitCode is not (0 or 1) || process.StandardError.Contains("Traceback"))
        {
            throw new TestInfrastructureException(
                $"The QA script {Path.GetFileName(arguments[0])} did not work: {process.StandardError.Trim()}");
        }
    }

    // Always a decimal point, no matter which language Windows is set to.
    private static string Format(double value) => value.ToString(CultureInfo.InvariantCulture);
}

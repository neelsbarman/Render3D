using System.Diagnostics;

namespace RenderCore.Agent.Tests;

public class ProcessExecutionServiceTests
{
    private readonly ProcessExecutionService m_service = new();

    /// <summary>Runs a command line with the shell of the operating system.</summary>
    private Task<ProcessResult> RunShellAsync(string windowsCommand, string linuxCommand, TimeSpan timeout,
        CancellationToken cancellationToken = default) =>
        OperatingSystem.IsWindows()
            ? m_service.RunAsync("cmd.exe", ["/c", windowsCommand], Path.GetTempPath(), timeout, cancellationToken)
            : m_service.RunAsync("/bin/sh", ["-c", linuxCommand], Path.GetTempPath(), timeout, cancellationToken);

    [Fact]
    public async Task CollectsOutputErrorAndExitCode()
    {
        var result = await RunShellAsync("echo hello& echo problem 1>&2& exit 3", "echo hello; echo problem >&2; exit 3",
            TimeSpan.FromSeconds(20));

        Assert.Equal(3, result.ExitCode);
        Assert.False(result.TimedOut);
        Assert.Contains("hello", result.StandardOutput);
        Assert.Contains("problem", result.StandardError);
    }

    [Fact]
    public async Task StopsProcessesThatTakeTooLong()
    {
        var stopwatch = Stopwatch.StartNew();
        var result = await RunShellAsync("ping -n 30 127.0.0.1", "sleep 30", TimeSpan.FromSeconds(1));

        Assert.True(result.TimedOut);
        Assert.True(stopwatch.Elapsed < TimeSpan.FromSeconds(15));
    }

    [Fact]
    public async Task CancellationStopsTheProcess()
    {
        using var cancellation = new CancellationTokenSource(TimeSpan.FromSeconds(1));
        await Assert.ThrowsAnyAsync<OperationCanceledException>(() =>
            RunShellAsync("ping -n 30 127.0.0.1", "sleep 30", TimeSpan.FromSeconds(30), cancellation.Token));
    }
}

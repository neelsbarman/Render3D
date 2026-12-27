using System.Diagnostics;
using System.Text;

namespace RenderCore.Agent;

public record ProcessResult(
    int ExitCode,
    bool TimedOut,
    string StandardOutput,
    string StandardError,
    TimeSpan Duration,
    long PeakMemoryBytes);

/// <summary>Starts other programs, collects their output and makes sure that they end.</summary>
public class ProcessExecutionService
{
    /// <summary>A program that writes endless output must not fill the memory of the agent.</summary>
    private const int m_maxOutputLength = 1_000_000;

    /// <summary>
    /// Runs the program until it exits. If it takes longer than the timeout, or the job is
    /// cancelled, the program and everything it started is killed.
    /// </summary>
    public virtual async Task<ProcessResult> RunAsync(
        string fileName, IEnumerable<string> arguments, string workingDirectory, TimeSpan timeout,
        CancellationToken cancellationToken)
    {
        using var process = new Process();
        process.StartInfo.FileName = fileName;
        process.StartInfo.WorkingDirectory = workingDirectory;
        process.StartInfo.RedirectStandardOutput = true;
        process.StartInfo.RedirectStandardError = true;
        process.StartInfo.UseShellExecute = false;
        process.StartInfo.CreateNoWindow = true;
        foreach (var argument in arguments)
        {
            process.StartInfo.ArgumentList.Add(argument);
        }

        // Both streams are read while the process runs. Reading them one after the other could
        // block forever when the process fills the pipe that nobody is reading.
        var output = new StringBuilder();
        var error = new StringBuilder();
        process.OutputDataReceived += (_, line) => AppendLine(output, line.Data);
        process.ErrorDataReceived += (_, line) => AppendLine(error, line.Data);

        var stopwatch = Stopwatch.StartNew();
        process.Start();
        process.BeginOutputReadLine();
        process.BeginErrorReadLine();

        using var stop = CancellationTokenSource.CreateLinkedTokenSource(cancellationToken);
        stop.CancelAfter(timeout);

        var memoryWatcher = WatchMemoryAsync(process, stop.Token);
        var timedOut = false;
        try
        {
            await process.WaitForExitAsync(stop.Token);
        }
        catch (OperationCanceledException)
        {
            process.Kill(entireProcessTree: true);
            await process.WaitForExitAsync(CancellationToken.None);
            cancellationToken.ThrowIfCancellationRequested();
            timedOut = true;
        }

        return new ProcessResult(process.ExitCode, timedOut, GetText(output), GetText(error), stopwatch.Elapsed,
            await memoryWatcher);
    }

    private static async Task<long> WatchMemoryAsync(Process process, CancellationToken cancellationToken)
    {
        long peak = 0;
        try
        {
            while (!process.HasExited)
            {
                process.Refresh();
                peak = Math.Max(peak, process.WorkingSet64);
                await Task.Delay(100, cancellationToken);
            }
        }
        catch (Exception exception) when (exception is OperationCanceledException or InvalidOperationException)
        {
            // The process ended or is being stopped. The highest value so far is still valid.
        }
        return peak;
    }

    private static void AppendLine(StringBuilder text, string? line)
    {
        lock (text)
        {
            if (line is not null && text.Length < m_maxOutputLength)
            {
                text.AppendLine(line);
            }
        }
    }

    private static string GetText(StringBuilder text)
    {
        lock (text)
        {
            return text.ToString();
        }
    }
}

using System.Text.Json;
using System.Text.RegularExpressions;
using Microsoft.Extensions.Options;
using RenderCore.Agent.Models;

namespace RenderCore.Agent;

/// <summary>The test could not be carried out. This says nothing about the quality of the engine.</summary>
public class TestInfrastructureException(string message) : Exception(message);

/// <summary>The engine did not finish in time.</summary>
public class EngineTimeoutException(string message) : Exception(message);

/// <summary>The engine crashed or reported an error.</summary>
public class EngineFailedException(string message) : Exception(message);

/// <summary>Finds the installed engine builds and starts them.</summary>
public partial class EngineRunner(ProcessExecutionService processes, IOptions<AgentConfiguration> configuration)
{
    private static readonly string m_executableName = OperatingSystem.IsWindows() ? "RenderCore.exe" : "RenderCore";

    [GeneratedRegex(@"^\d+\.\d+\.\d+$")]
    private static partial Regex VersionPattern();

    /// <summary>Installed versions, newest first.</summary>
    public List<string> GetInstalledVersions()
    {
        var directory = new DirectoryInfo(configuration.Value.EngineBuildsDirectory);
        if (!directory.Exists)
        {
            return [];
        }
        return directory.GetDirectories()
            .Where(build => VersionPattern().IsMatch(build.Name) && File.Exists(Path.Combine(build.FullName, m_executableName)))
            .Select(build => build.Name)
            .OrderByDescending(Version.Parse)
            .ToList();
    }

    /// <summary>
    /// Starts the engine in test mode and waits for it. The result files are in the output
    /// directory afterwards.
    /// </summary>
    public async Task<(EngineResult Result, ProcessResult Process)> RunAsync(
        string version, string graphicsApi, IEnumerable<string> arguments, string outputDirectory, TimeSpan timeout,
        CancellationToken cancellationToken)
    {
        if (!GetInstalledVersions().Contains(version))
        {
            throw new TestInfrastructureException($"Engine version {version} is not installed on this machine.");
        }
        var buildDirectory = Path.Combine(configuration.Value.EngineBuildsDirectory, version);

        Directory.CreateDirectory(outputDirectory);
        List<string> allArguments = ["--api", graphicsApi, "--test-mode", "--output", outputDirectory, .. arguments];
        var process = await processes.RunAsync(
            Path.Combine(buildDirectory, m_executableName), allArguments, buildDirectory, timeout, cancellationToken);

        // engine.log is written by the engine itself. This file also has the output of a crash.
        await File.WriteAllTextAsync(Path.Combine(outputDirectory, "process.log"),
            $"Arguments: {string.Join(' ', allArguments)}\nExit code: {process.ExitCode}\n" +
            $"Duration: {process.Duration.TotalSeconds:F1} s\n\n{process.StandardOutput}{process.StandardError}",
            CancellationToken.None);

        if (process.TimedOut)
        {
            throw new EngineTimeoutException($"The engine did not finish within {timeout.TotalSeconds:F0} seconds and was stopped.");
        }

        var resultPath = Path.Combine(outputDirectory, "result.json");
        var result = File.Exists(resultPath) ? await JsonFile.ReadAsync<EngineResult>(resultPath) : null;
        if (process.ExitCode != 0 || result is not { Status: "Completed" })
        {
            var reason = result?.ErrorMessage
                ?? $"The engine ended unexpectedly with exit code {process.ExitCode} (0x{process.ExitCode:X8}). See process.log.";
            throw new EngineFailedException(reason);
        }
        return (result, process);
    }
}

public static class JsonFile
{
    public static readonly JsonSerializerOptions m_options = new(JsonSerializerDefaults.Web)
    {
        Converters = { new System.Text.Json.Serialization.JsonStringEnumConverter() },
    };

    public static async Task<T> ReadAsync<T>(string path)
    {
        try
        {
            await using var file = File.OpenRead(path);
            return await JsonSerializer.DeserializeAsync<T>(file, m_options)
                ?? throw new TestInfrastructureException($"{Path.GetFileName(path)} is empty.");
        }
        catch (Exception exception) when (exception is JsonException or IOException)
        {
            throw new TestInfrastructureException($"Cannot read {Path.GetFileName(path)}: {exception.Message}");
        }
    }
}

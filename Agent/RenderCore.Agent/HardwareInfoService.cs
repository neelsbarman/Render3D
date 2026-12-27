using System.Runtime.InteropServices;
using Microsoft.Extensions.Options;
using RenderCore.Agent.Models;

namespace RenderCore.Agent;

/// <summary>Finds out what this machine can do.</summary>
public class HardwareInfoService(
    EngineRunner engine, IOptions<AgentConfiguration> configuration, ILogger<HardwareInfoService> logger)
{
    private static readonly string[] m_graphicsApis = ["OpenGL", "DirectX11"];

    /// <summary>
    /// Starts the engine once per graphics API. An API is only reported as supported if the
    /// engine could really initialize it with the installed driver.
    /// </summary>
    public async Task<AgentRegistration> CollectAsync(CancellationToken cancellationToken)
    {
        var versions = engine.GetInstalledVersions();
        if (versions.Count == 0)
        {
            throw new TestInfrastructureException(
                $"No engine build was found in {configuration.Value.EngineBuildsDirectory}. Run the build-engine script first.");
        }

        var supportedApis = new List<string>();
        EngineEnvironment? environment = null;
        foreach (var api in m_graphicsApis)
        {
            var directory = Path.Combine(Path.GetTempPath(), $"rendercore-probe-{Guid.NewGuid()}");
            try
            {
                await engine.RunAsync(versions[0], api, ["--probe"], directory, TimeSpan.FromSeconds(30), cancellationToken);
                environment ??= await JsonFile.ReadAsync<EngineEnvironment>(Path.Combine(directory, "environment.json"));
                supportedApis.Add(api);
            }
            catch (Exception exception) when (exception is EngineFailedException or EngineTimeoutException)
            {
                logger.LogInformation("{Api} is not available: {Reason}", api, exception.Message);
            }
            finally
            {
                if (Directory.Exists(directory))
                {
                    Directory.Delete(directory, recursive: true);
                }
            }
        }

        if (environment is null)
        {
            throw new TestInfrastructureException("The engine cannot use any graphics API on this machine.");
        }
        return new AgentRegistration(environment.OperatingSystem, GetCpuName(), environment.GpuName,
            environment.DriverVersion, supportedApis, versions);
    }

    private static string GetCpuName()
    {
        string? name = null;
        if (OperatingSystem.IsWindows())
        {
            name = Microsoft.Win32.Registry.GetValue(
                @"HKEY_LOCAL_MACHINE\HARDWARE\DESCRIPTION\System\CentralProcessor\0", "ProcessorNameString", null) as string;
        }
        else if (File.Exists("/proc/cpuinfo"))
        {
            name = File.ReadLines("/proc/cpuinfo").FirstOrDefault(line => line.StartsWith("model name"))?.Split(':')[1];
        }
        return name?.Trim() ?? RuntimeInformation.ProcessArchitecture.ToString();
    }
}

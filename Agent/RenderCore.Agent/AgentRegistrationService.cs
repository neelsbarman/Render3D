using Microsoft.Extensions.Options;
using RenderCore.Agent.Models;

namespace RenderCore.Agent;

/// <summary>Tells the backend that this machine exists.</summary>
public class AgentRegistrationService(
    BackendClient backend, HardwareInfoService hardware, IOptions<AgentConfiguration> configuration,
    ILogger<AgentRegistrationService> logger)
{
    private static readonly TimeSpan m_retryDelay = TimeSpan.FromSeconds(5);

    /// <summary>Waits for the backend if it is not running yet.</summary>
    public async Task RegisterAsync(CancellationToken cancellationToken)
    {
        var registration = await hardware.CollectAsync(cancellationToken);
        while (true)
        {
            try
            {
                await backend.RegisterAsync(registration, cancellationToken);
                logger.LogInformation("Registered as {Name}: {Gpu}, {Apis}, engine versions {Versions}",
                    configuration.Value.Name, registration.GpuName, string.Join(" and ", registration.SupportedApis),
                    string.Join(", ", registration.EngineVersions));
                return;
            }
            catch (HttpRequestException exception)
            {
                logger.LogWarning("The backend is not available, trying again: {Message}", exception.Message);
                await Task.Delay(m_retryDelay, cancellationToken);
            }
        }
    }
}

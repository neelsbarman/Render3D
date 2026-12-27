using Microsoft.Extensions.Options;
using RenderCore.Api.Configuration;
using RenderCore.Api.Services;

namespace RenderCore.Api.BackgroundJobs;

/// <summary>
/// Works on the queue in the database: assigns waiting runs to agents and cleans up runs whose
/// agent disappeared.
/// </summary>
public class TestExecutionWorker(
    IServiceScopeFactory scopeFactory,
    IOptions<ExecutionOptions> options,
    ILogger<TestExecutionWorker> logger) : BackgroundService
{
    protected override async Task ExecuteAsync(CancellationToken stoppingToken)
    {
        using var timer = new PeriodicTimer(TimeSpan.FromSeconds(options.Value.PollIntervalSeconds));
        try
        {
            while (await timer.WaitForNextTickAsync(stoppingToken))
            {
                await ProcessQueueAsync();
            }
        }
        catch (OperationCanceledException)
        {
            // The application is shutting down.
        }
    }

    private async Task ProcessQueueAsync()
    {
        try
        {
            using var scope = scopeFactory.CreateScope();
            var execution = scope.ServiceProvider.GetRequiredService<TestExecutionService>();
            await execution.HandleLostAgentsAsync();
            await execution.AssignQueuedRunsAsync();
        }
        catch (Exception exception)
        {
            // For example a short database outage, or a run that was cancelled at the same
            // moment. The next round starts with fresh data.
            logger.LogWarning(exception, "The test queue could not be processed, trying again");
        }
    }
}

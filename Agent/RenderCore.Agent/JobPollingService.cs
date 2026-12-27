using System.Net;
using Microsoft.Extensions.Options;
using RenderCore.Agent.Models;

namespace RenderCore.Agent;

/// <summary>Main loop of the agent: ask for a job, execute it, submit the result.</summary>
public class JobPollingService(
    BackendClient backend,
    AgentRegistrationService registration,
    TestExecutor executor,
    ArtifactCollectionService artifacts,
    ResultSubmissionService submission,
    IOptions<AgentConfiguration> configuration,
    IHostApplicationLifetime lifetime,
    ILogger<JobPollingService> logger) : BackgroundService
{
    protected override async Task ExecuteAsync(CancellationToken stoppingToken)
    {
        try
        {
            await registration.RegisterAsync(stoppingToken);
            while (!stoppingToken.IsCancellationRequested)
            {
                await PollAsync(stoppingToken);
                await Task.Delay(TimeSpan.FromSeconds(configuration.Value.PollIntervalSeconds), stoppingToken);
            }
        }
        catch (OperationCanceledException) when (stoppingToken.IsCancellationRequested)
        {
            // The agent is shutting down.
        }
        catch (Exception exception) when (exception is BackendRejectedException or TestInfrastructureException)
        {
            // Wrong key or no engine build: waiting does not help, somebody has to fix the setup.
            logger.LogCritical("The agent cannot work: {Message}", exception.Message);
            Environment.ExitCode = 1;
            lifetime.StopApplication();
        }
    }

    private async Task PollAsync(CancellationToken stoppingToken)
    {
        try
        {
            await backend.SendHeartbeatAsync(null, stoppingToken);
            if (await backend.GetNextJobAsync(stoppingToken) is { } job)
            {
                try
                {
                    await ProcessJobAsync(job, stoppingToken);
                }
                catch (HttpRequestException exception)
                {
                    // The backend may still wait for this run. Registering again ends it.
                    logger.LogWarning("Run {Run}: lost the connection: {Message}", job.Id, exception.Message);
                    await registration.RegisterAsync(stoppingToken);
                }
            }
        }
        catch (HttpRequestException exception)
        {
            logger.LogWarning("The backend is not available: {Message}", exception.Message);
        }
        catch (BackendRejectedException exception) when (exception.StatusCode == HttpStatusCode.Conflict)
        {
            // The database was reset, or the run was cancelled in this moment.
            logger.LogWarning("{Message}. Registering again.", exception.Message);
            await registration.RegisterAsync(stoppingToken);
        }
    }

    private async Task ProcessJobAsync(TestJob job, CancellationToken stoppingToken)
    {
        await backend.StartJobAsync(job.Id, stoppingToken);
        logger.LogInformation("Run {Run}: {Api}, {Scene}, {Width}x{Height}, engine {Version}",
            job.Id, job.GraphicsApi, job.Scene, job.Width, job.Height, job.EngineVersion);

        var runDirectory = artifacts.CreateRunDirectory(job.Id);
        var result = new JobResult();

        using var jobCancellation = CancellationTokenSource.CreateLinkedTokenSource(stoppingToken);
        using var heartbeatCancellation = CancellationTokenSource.CreateLinkedTokenSource(stoppingToken);
        var heartbeat = SendHeartbeatsAsync(job.Id, jobCancellation, heartbeatCancellation.Token);
        try
        {
            await executor.ExecuteAsync(job, runDirectory, result, jobCancellation.Token);
            result.Artifacts = artifacts.Collect(runDirectory);
            await submission.SubmitAsync(job.Id, result, stoppingToken);
        }
        catch (OperationCanceledException) when (!stoppingToken.IsCancellationRequested)
        {
            // The backend has already set the final status.
            logger.LogInformation("Run {Run}: stopped because it was cancelled", job.Id);
        }
        catch (EngineTimeoutException exception)
        {
            await ReportFailureAsync(JobFailureStatus.TimedOut, exception.Message);
        }
        catch (BackendRejectedException exception) when (exception.StatusCode == HttpStatusCode.Conflict)
        {
            logger.LogInformation("Run {Run}: the result is no longer needed: {Message}", job.Id, exception.Message);
        }
        catch (Exception exception) when (exception is not (OperationCanceledException or HttpRequestException))
        {
            logger.LogError(exception, "Run {Run} could not be executed", job.Id);
            await ReportFailureAsync(JobFailureStatus.Error, exception.Message);
        }
        finally
        {
            await heartbeatCancellation.CancelAsync();
            await heartbeat;
        }

        Task ReportFailureAsync(JobFailureStatus status, string message) =>
            submission.SubmitFailureAsync(job.Id,
                new JobFailure(status, message, result.ExitCode, result.PeakMemoryBytes, artifacts.Collect(runDirectory)),
                stoppingToken);
    }

    /// <summary>Shows the backend that we are still alive and finds out if the run was cancelled.</summary>
    private async Task SendHeartbeatsAsync(Guid runId, CancellationTokenSource jobCancellation, CancellationToken cancellationToken)
    {
        using var timer = new PeriodicTimer(TimeSpan.FromSeconds(configuration.Value.HeartbeatIntervalSeconds));
        try
        {
            while (await timer.WaitForNextTickAsync(cancellationToken))
            {
                try
                {
                    if ((await backend.SendHeartbeatAsync(runId, cancellationToken)).StopCurrentRun)
                    {
                        await jobCancellation.CancelAsync();
                        return;
                    }
                }
                catch (Exception exception) when (exception is HttpRequestException or BackendRejectedException)
                {
                    logger.LogWarning("The heartbeat failed: {Message}", exception.Message);
                }
            }
        }
        catch (OperationCanceledException)
        {
            // The job is done.
        }
    }
}

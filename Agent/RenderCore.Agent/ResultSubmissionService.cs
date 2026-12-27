using RenderCore.Agent.Models;

namespace RenderCore.Agent;

/// <summary>Sends the outcome of a job to the backend.</summary>
public class ResultSubmissionService(BackendClient backend, ILogger<ResultSubmissionService> logger)
{
    private const int m_maxAttempts = 5;
    private static readonly TimeSpan m_retryDelay = TimeSpan.FromSeconds(3);

    public Task SubmitAsync(Guid runId, JobResult result, CancellationToken cancellationToken) =>
        SendAsync(runId, () => backend.CompleteJobAsync(runId, result, cancellationToken), cancellationToken);

    public Task SubmitFailureAsync(Guid runId, JobFailure failure, CancellationToken cancellationToken) =>
        SendAsync(runId, () => backend.FailJobAsync(runId, failure, cancellationToken), cancellationToken);

    // A test can take minutes, so a short network problem should not throw the result away.
    private async Task SendAsync(Guid runId, Func<Task> send, CancellationToken cancellationToken)
    {
        for (var attempt = 1; ; attempt++)
        {
            try
            {
                await send();
                logger.LogInformation("Run {Run}: result submitted", runId);
                return;
            }
            catch (HttpRequestException exception) when (attempt < m_maxAttempts)
            {
                logger.LogWarning("Run {Run}: could not submit the result, trying again: {Message}", runId, exception.Message);
                await Task.Delay(m_retryDelay, cancellationToken);
            }
        }
    }
}

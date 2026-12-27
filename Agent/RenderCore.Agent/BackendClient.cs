using System.Net;
using System.Net.Http.Json;
using RenderCore.Agent.Models;

namespace RenderCore.Agent;

/// <summary>The backend understood the request but refused it.</summary>
public class BackendRejectedException(HttpStatusCode statusCode, string message) : Exception(message)
{
    public HttpStatusCode StatusCode { get; } = statusCode;
}

/// <summary>Calls the agent endpoints of the backend. The name and key are sent with every request.</summary>
public class BackendClient(HttpClient http)
{
    public Task RegisterAsync(AgentRegistration registration, CancellationToken cancellationToken) =>
        PostAsync("api/agents/register", registration, cancellationToken);

    public async Task<HeartbeatResponse> SendHeartbeatAsync(Guid? currentRunId, CancellationToken cancellationToken)
    {
        using var response = await PostAsync("api/agents/heartbeat", new HeartbeatRequest(currentRunId), cancellationToken);
        return (await response.Content.ReadFromJsonAsync<HeartbeatResponse>(JsonFile.m_options, cancellationToken))!;
    }

    /// <summary>Returns null if there is nothing to do.</summary>
    public async Task<TestJob?> GetNextJobAsync(CancellationToken cancellationToken)
    {
        using var response = await SendAsync(() => http.GetAsync("api/agents/jobs/next", cancellationToken), cancellationToken);
        return response.StatusCode == HttpStatusCode.NoContent
            ? null
            : await response.Content.ReadFromJsonAsync<TestJob>(JsonFile.m_options, cancellationToken);
    }

    public Task StartJobAsync(Guid runId, CancellationToken cancellationToken) =>
        PostAsync<object?>($"api/agents/jobs/{runId}/start", null, cancellationToken);

    public Task CompleteJobAsync(Guid runId, JobResult result, CancellationToken cancellationToken) =>
        PostAsync($"api/agents/jobs/{runId}/complete", result, cancellationToken);

    public Task FailJobAsync(Guid runId, JobFailure failure, CancellationToken cancellationToken) =>
        PostAsync($"api/agents/jobs/{runId}/fail", failure, cancellationToken);

    private Task<HttpResponseMessage> PostAsync<T>(string path, T body, CancellationToken cancellationToken) =>
        SendAsync(() => http.PostAsJsonAsync(path, body, JsonFile.m_options, cancellationToken), cancellationToken);

    private static async Task<HttpResponseMessage> SendAsync(Func<Task<HttpResponseMessage>> send, CancellationToken cancellationToken)
    {
        try
        {
            var response = await send();
            await RequireSuccessAsync(response, cancellationToken);
            return response;
        }
        catch (OperationCanceledException exception) when (!cancellationToken.IsCancellationRequested)
        {
            // HttpClient reports a timeout as a cancellation, but nobody has cancelled anything.
            throw new HttpRequestException("The backend did not answer in time.", exception);
        }
    }

    private static async Task RequireSuccessAsync(HttpResponseMessage response, CancellationToken cancellationToken)
    {
        if (response.IsSuccessStatusCode)
        {
            return;
        }
        var message = await response.Content.ReadAsStringAsync(cancellationToken);
        if ((int)response.StatusCode >= 500)
        {
            // Treated like a connection problem: trying again later can help.
            throw new HttpRequestException($"The backend has a problem ({(int)response.StatusCode}): {message}");
        }
        throw new BackendRejectedException(response.StatusCode, $"The backend refused the request ({(int)response.StatusCode}): {message}");
    }
}

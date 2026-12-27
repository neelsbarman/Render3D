using System.Net;
using System.Net.Http.Json;
using Microsoft.Extensions.Hosting.Internal;
using Microsoft.Extensions.Logging.Abstractions;
using Microsoft.Extensions.Options;
using RenderCore.Agent.Models;

namespace RenderCore.Agent.Tests;

/// <summary>Runs the main loop of the agent against a backend that sometimes does not answer.</summary>
public sealed class JobPollingServiceTests : IDisposable
{
    private static readonly TimeSpan m_patience = TimeSpan.FromSeconds(15);

    private readonly string m_directory = Path.Combine(Path.GetTempPath(), $"rendercore-agent-{Guid.NewGuid()}");
    private readonly FakeProcesses m_processes = new();
    private readonly FakeBackend m_backend = new();
    private readonly JobPollingService m_agent;

    public JobPollingServiceTests()
    {
        var configuration = Options.Create(new AgentConfiguration
        {
            EngineBuildsDirectory = Path.Combine(m_directory, "builds"),
            QaDirectory = Path.Combine(m_directory, "qa"),
            ArtifactDirectory = Path.Combine(m_directory, "artifacts"),
            PythonPath = "python",
            PollIntervalSeconds = 1,
            HeartbeatIntervalSeconds = 1,
        });
        var buildDirectory = Path.Combine(m_directory, "builds", "1.0.0");
        Directory.CreateDirectory(buildDirectory);
        File.WriteAllText(Path.Combine(buildDirectory, OperatingSystem.IsWindows() ? "RenderCore.exe" : "RenderCore"), "");

        var http = new HttpClient(m_backend) { BaseAddress = new Uri("http://backend/"), Timeout = TimeSpan.FromMilliseconds(300) };
        var client = new BackendClient(http);
        var engine = new EngineRunner(m_processes, configuration);
        m_agent = new JobPollingService(
            client,
            new AgentRegistrationService(client, new HardwareInfoService(engine, configuration, NullLogger<HardwareInfoService>.Instance),
                configuration, NullLogger<AgentRegistrationService>.Instance),
            new TestExecutor(engine, new QaAnalysisService(m_processes, configuration), NullLogger<TestExecutor>.Instance),
            new ArtifactCollectionService(configuration),
            new ResultSubmissionService(client, NullLogger<ResultSubmissionService>.Instance),
            configuration,
            new ApplicationLifetime(NullLogger<ApplicationLifetime>.Instance),
            NullLogger<JobPollingService>.Instance);
    }

    public void Dispose()
    {
        m_agent.Dispose();
        Directory.Delete(m_directory, recursive: true);
    }

    private static TestJob CreateJob() => new(Guid.NewGuid(), "OpenGL", "1.0.0", "CubeScene", 1280, 720, false,
        new SuiteConfiguration(["visual"], 60, null, new VisualSettings(60, 10, 2, 1, 0.95), null, null));

    [Theory]
    [InlineData("register")]
    [InlineData("heartbeat")]
    [InlineData("jobs/next")]
    public async Task KeepsWorkingIfTheBackendDoesNotAnswer(string request)
    {
        m_backend.UnansweredRequest = request;
        await m_agent.StartAsync(CancellationToken.None);

        // The first one gets no answer, the second one shows that the agent tried again.
        await m_backend.WaitForAsync(request, 2, m_patience);

        await m_agent.StopAsync(CancellationToken.None);
        Assert.True(m_agent.ExecuteTask!.IsCompletedSuccessfully);
    }

    [Fact]
    public async Task SendsTheResultAgainIfTheBackendDoesNotAnswer()
    {
        m_backend.Job = CreateJob();
        m_backend.UnansweredRequest = "complete";
        await m_agent.StartAsync(CancellationToken.None);

        await m_backend.WaitForAsync("complete", 2, m_patience);

        await m_agent.StopAsync(CancellationToken.None);
    }

    [Fact]
    public async Task KeepsSendingHeartbeatsDuringARun()
    {
        m_backend.Job = CreateJob();
        m_backend.UnansweredRequest = "heartbeat during run";
        m_processes.EngineDuration = TimeSpan.FromSeconds(4);
        await m_agent.StartAsync(CancellationToken.None);

        await m_backend.WaitForAsync("heartbeat during run", 2, m_patience);
        await m_backend.WaitForAsync("complete", 1, m_patience);

        await m_agent.StopAsync(CancellationToken.None);
    }

    [Fact]
    public async Task RegistersAgainIfTheConnectionIsLostDuringARun()
    {
        m_backend.Job = CreateJob();
        m_backend.UnansweredRequest = "start";
        await m_agent.StartAsync(CancellationToken.None);

        // Otherwise the backend would show the run as running until its time limit.
        await m_backend.WaitForAsync("register", 2, m_patience);

        await m_agent.StopAsync(CancellationToken.None);
    }

    /// <summary>Answers every request, except the first one of the chosen kind.</summary>
    private sealed class FakeBackend : HttpMessageHandler
    {
        private readonly List<string> m_requests = [];

        public string UnansweredRequest { get; set; } = "";
        public TestJob? Job { get; set; }

        public async Task WaitForAsync(string request, int count, TimeSpan timeout)
        {
            var end = DateTime.UtcNow + timeout;
            while (Count(request) < count)
            {
                Assert.True(DateTime.UtcNow < end, $"Expected {count} x '{request}', got {Count(request)}.");
                await Task.Delay(50);
            }
        }

        private int Count(string request)
        {
            lock (m_requests)
            {
                return m_requests.Count(item => item == request);
            }
        }

        protected override async Task<HttpResponseMessage> SendAsync(HttpRequestMessage message, CancellationToken cancellationToken)
        {
            var request = await GetNameAsync(message, cancellationToken);
            lock (m_requests)
            {
                m_requests.Add(request);
            }
            if (request == UnansweredRequest && Count(request) == 1)
            {
                await Task.Delay(Timeout.Infinite, cancellationToken);
            }

            if (request.StartsWith("heartbeat"))
            {
                return new HttpResponseMessage { Content = JsonContent.Create(new HeartbeatResponse(false), options: JsonFile.m_options) };
            }
            if (request == "jobs/next" && Job is { } job)
            {
                Job = null;
                return new HttpResponseMessage { Content = JsonContent.Create(job, options: JsonFile.m_options) };
            }
            return new HttpResponseMessage(HttpStatusCode.NoContent);
        }

        private static async Task<string> GetNameAsync(HttpRequestMessage message, CancellationToken cancellationToken)
        {
            var path = message.RequestUri!.AbsolutePath;
            if (path.EndsWith("/heartbeat"))
            {
                var heartbeat = await message.Content!.ReadFromJsonAsync<HeartbeatRequest>(JsonFile.m_options, cancellationToken);
                return heartbeat!.CurrentRunId is null ? "heartbeat" : "heartbeat during run";
            }
            return path.EndsWith("/jobs/next") ? "jobs/next" : path.Split('/')[^1];
        }
    }
}

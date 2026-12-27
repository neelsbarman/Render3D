using System.Text.Json;
using Microsoft.Extensions.Options;
using RenderCore.Api.Configuration;
using RenderCore.Api.DTOs;
using RenderCore.Api.Models;
using RenderCore.Api.Repositories;

namespace RenderCore.Api.Services;

/// <summary>Moves test runs through their life: queued, assigned, running, finished.</summary>
public class TestExecutionService(
    TestRunRepository testRuns,
    AgentRepository agents,
    ArtifactStorage artifactStorage,
    VisualRegressionService visualRegression,
    IOptions<ExecutionOptions> options,
    ILogger<TestExecutionService> logger)
{
    // ------------------------------------------------ called by the background worker

    /// <summary>Finds agents that disappeared and gives up on the runs they were working on.</summary>
    public async Task HandleLostAgentsAsync()
    {
        var oldestHeartbeat = DateTime.UtcNow.AddSeconds(-options.Value.HeartbeatTimeoutSeconds);
        foreach (var agent in await agents.GetAllAsync())
        {
            if (agent.Status != AgentStatus.Offline && agent.LastHeartbeat < oldestHeartbeat)
            {
                agent.Status = AgentStatus.Offline;
                logger.LogWarning("Agent {Name} stopped responding", agent.Name);
            }
        }

        foreach (var run in await testRuns.GetByStatusAsync(TestRunStatus.Running))
        {
            if (run.Agent is { Status: AgentStatus.Offline })
            {
                run.Finish(TestRunStatus.Error, $"The agent {run.Agent.Name} stopped responding.");
            }
            else if (run.StartedAt < DateTime.UtcNow.AddMinutes(-options.Value.RunTimeoutMinutes))
            {
                run.Finish(TestRunStatus.TimedOut,
                    $"The test run took longer than {options.Value.RunTimeoutMinutes} minutes.");
            }
        }
        await testRuns.SaveChangesAsync();
    }

    /// <summary>Gives every idle agent the oldest queued run it can execute.</summary>
    public async Task AssignQueuedRunsAsync()
    {
        var queuedRuns = await testRuns.GetByStatusAsync(TestRunStatus.Queued);

        // Runs that wait for an agent that is offline by now can be taken over by another one.
        foreach (var run in queuedRuns.Where(run => run.Agent is { Status: AgentStatus.Offline }))
        {
            run.Agent = null;
            run.AgentId = null;
        }

        var idleAgents = (await agents.GetAllAsync())
            .Where(agent => agent.Status == AgentStatus.Online && queuedRuns.All(run => run.AgentId != agent.Id))
            .ToList();

        foreach (var run in queuedRuns.Where(run => run.AgentId is null))
        {
            var agent = idleAgents.Find(candidate =>
                TestRunService.CanExecute(candidate, run.GraphicsApi, run.EngineVersion));
            if (agent is not null)
            {
                run.AgentId = agent.Id;
                idleAgents.Remove(agent);
                logger.LogInformation("Assigned run {Run} to agent {Agent}", run.Id, agent.Name);
            }
            else if (run.CreatedAt < DateTime.UtcNow.AddMinutes(-options.Value.QueueTimeoutMinutes))
            {
                run.Finish(TestRunStatus.Error,
                    $"No suitable agent was available for {options.Value.QueueTimeoutMinutes} minutes.");
            }
        }
        await testRuns.SaveChangesAsync();
    }

    // ----------------------------------------------------------- called by the agents

    public Task<TestRun?> GetNextJobAsync(TestAgent agent) => testRuns.FindNextJobAsync(agent.Id);

    public async Task StartAsync(TestAgent agent, Guid runId)
    {
        var run = await GetOwnRunAsync(agent, runId, TestRunStatus.Queued);
        run.Status = TestRunStatus.Running;
        run.StartedAt = DateTime.UtcNow;
        agent.Status = AgentStatus.Busy;
        await testRuns.SaveChangesAsync();
    }

    public async Task<TestRun> CompleteAsync(TestAgent agent, Guid runId, TestResultRequest request)
    {
        var run = await GetOwnRunAsync(agent, runId, TestRunStatus.Running);
        RequireAllChecks(run, request.Results);

        run.Results = request.Results.Select(result => new TestResult
        {
            TestName = result.TestName,
            TestType = result.TestType,
            Status = result.Status,
            DurationMs = result.DurationMs,
            ErrorMessage = result.ErrorMessage,
        }).ToList();

        run.Metrics = request.Metrics.Select((metric, index) => new BenchmarkMetric
        {
            Stage = metric.Stage,
            Sequence = index,
            IsTrial = metric.IsTrial,
            AverageFps = metric.AverageFps,
            AverageFrameTimeMs = metric.AverageFrameTimeMs,
            P95FrameTimeMs = metric.P95FrameTimeMs,
            CpuFrameTimeMs = metric.CpuFrameTimeMs,
            GpuFrameTimeMs = metric.GpuFrameTimeMs,
            DrawCalls = metric.DrawCalls,
            ObjectCount = metric.ObjectCount,
            MemoryBytes = metric.MemoryBytes,
        }).ToList();

        run.Artifacts = CreateArtifacts(run, request.Artifacts);
        if (request.VisualComparison is not null)
        {
            run.VisualComparisons = [visualRegression.CreateComparison(request.VisualComparison, run.Artifacts)];
        }

        run.ExitCode = request.ExitCode;
        run.PeakMemoryBytes = request.PeakMemoryBytes;
        run.FrameTimeChangePercent = request.FrameTimeChangePercent;
        run.Environment = request.Environment?.GetRawText();

        // A run only passes if every single check passed.
        var failures = run.Results.Where(result => result.Status == TestResultStatus.Failed).ToList();
        run.Finish(failures.Count == 0 ? TestRunStatus.Passed : TestRunStatus.Failed,
            failures.Count == 0 ? null : string.Join("\n", failures.Select(DescribeFailure)));

        agent.Status = AgentStatus.Online;
        await testRuns.SaveChangesAsync();
        logger.LogInformation("Run {Run} finished with status {Status}", run.Id, run.Status);
        return run;
    }

    public async Task FailAsync(TestAgent agent, Guid runId, JobFailureRequest request)
    {
        if (request.Status is not (TestRunStatus.Error or TestRunStatus.TimedOut))
        {
            throw new InvalidRequestException("The status of a failed job must be Error or TimedOut.");
        }

        var run = await GetOwnRunAsync(agent, runId, TestRunStatus.Running);
        run.Artifacts = CreateArtifacts(run, request.Artifacts);
        run.ExitCode = request.ExitCode;
        run.PeakMemoryBytes = request.PeakMemoryBytes;
        run.Finish(request.Status, request.ErrorMessage);
        agent.Status = AgentStatus.Online;
        await testRuns.SaveChangesAsync();
        logger.LogWarning("Run {Run} could not be executed: {Message}", run.Id, request.ErrorMessage);
    }

    /// <summary>An agent may only change runs that are assigned to it and in the expected state.</summary>
    private async Task<TestRun> GetOwnRunAsync(TestAgent agent, Guid runId, TestRunStatus expectedStatus)
    {
        var run = await testRuns.FindAsync(runId);
        if (run is null || run.AgentId != agent.Id)
        {
            throw new NotFoundException($"The job {runId} is not assigned to this agent.");
        }
        if (run.Status != expectedStatus)
        {
            throw new ConflictException($"The job has the status {run.Status}, expected was {expectedStatus}.");
        }
        return run;
    }

    /// <summary>Makes sure that a forgotten check cannot turn into a passed run.</summary>
    private static void RequireAllChecks(TestRun run, List<SubmittedTestResult> results)
    {
        // If the engine crashed, the remaining checks could not run and the run has failed anyway.
        if (results.Any(result => result.Status == TestResultStatus.Failed))
        {
            return;
        }

        using var configuration = JsonDocument.Parse(run.Configuration);
        foreach (var check in configuration.RootElement.GetProperty("checks").EnumerateArray())
        {
            var requiredType = check.GetString() switch
            {
                "functional" => TestType.Functional,
                "visual" => TestType.Visual,
                _ => TestType.Performance, // performance and stress
            };
            if (results.All(result => result.TestType != requiredType))
            {
                throw new InvalidRequestException($"The results of the check '{check.GetString()}' are missing.");
            }
        }
    }

    private List<Artifact> CreateArtifacts(TestRun run, List<SubmittedArtifact> submitted) =>
        submitted.Select(artifact => new Artifact
        {
            Id = Guid.NewGuid(),
            ArtifactType = artifact.ArtifactType,
            StoragePath = artifactStorage.ValidatePath(run.Id, artifact.StoragePath),
            CreatedAt = DateTime.UtcNow,
        }).ToList();

    private static string DescribeFailure(TestResult result) =>
        string.IsNullOrEmpty(result.ErrorMessage) ? $"{result.TestName} failed." : $"{result.TestName}: {result.ErrorMessage}";
}

using RenderCore.Api.DTOs;
using RenderCore.Api.Models;
using RenderCore.Api.Repositories;

namespace RenderCore.Api.Services;

/// <summary>Keeps track of the machines that execute tests.</summary>
public class AgentService(AgentRepository agents, TestRunRepository testRuns, ILogger<AgentService> logger)
{
    public Task<List<TestAgent>> GetAllAsync() => agents.GetAllAsync();

    public async Task<TestAgent> GetByNameAsync(string name) =>
        await agents.FindByNameAsync(name)
        ?? throw new ConflictException($"The agent '{name}' has to register before it can do anything else.");

    /// <summary>Called when an agent starts. Creates it or updates its machine information.</summary>
    public async Task<TestAgent> RegisterAsync(string name, RegisterAgentRequest request)
    {
        var agent = await agents.FindByNameAsync(name);
        if (agent is null)
        {
            agent = new TestAgent { Id = Guid.NewGuid(), Name = name };
            agents.Add(agent);
        }

        agent.OperatingSystem = request.OperatingSystem;
        agent.CpuName = request.CpuName;
        agent.GpuName = request.GpuName;
        agent.DriverVersion = request.DriverVersion;
        agent.SupportedApis = request.SupportedApis;
        agent.EngineVersions = request.EngineVersions;
        agent.Status = AgentStatus.Online;
        agent.LastHeartbeat = DateTime.UtcNow;

        // An agent that registers cannot be working on anything.
        foreach (var run in await testRuns.GetRunningOnAgentAsync(agent.Id))
        {
            run.Finish(TestRunStatus.Error, "The agent was restarted or lost the connection while the test was running.");
        }

        await agents.SaveChangesAsync();
        logger.LogInformation("Agent {Name} registered: {Gpu}, engine versions {Versions}",
            name, agent.GpuName, string.Join(", ", agent.EngineVersions));
        return agent;
    }

    public async Task<HeartbeatResponse> HeartbeatAsync(string name, Guid? currentRunId)
    {
        var agent = await GetByNameAsync(name);
        agent.LastHeartbeat = DateTime.UtcNow;
        agent.Status = currentRunId is null ? AgentStatus.Online : AgentStatus.Busy;
        await agents.SaveChangesAsync();

        if (currentRunId is not { } runId)
        {
            return new HeartbeatResponse(false);
        }
        var run = await testRuns.FindAsync(runId);
        return new HeartbeatResponse(run is null || run.IsFinished);
    }
}

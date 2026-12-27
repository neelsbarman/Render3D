using System.ComponentModel.DataAnnotations;
using System.Text.Json;
using RenderCore.Api.Models;

namespace RenderCore.Api.DTOs;

/// <summary>Body of POST /api/agents/register. The name comes from the agent's credentials.</summary>
public class RegisterAgentRequest
{
    [Required, MaxLength(200)]
    public string OperatingSystem { get; set; } = "";

    [Required, MaxLength(200)]
    public string CpuName { get; set; } = "";

    [Required, MaxLength(200)]
    public string GpuName { get; set; } = "";

    [Required, MaxLength(200)]
    public string DriverVersion { get; set; } = "";

    [Required, MinLength(1)]
    public List<string> SupportedApis { get; set; } = [];

    [Required, MinLength(1)]
    public List<string> EngineVersions { get; set; } = [];
}

public class HeartbeatRequest
{
    /// <summary>The run the agent is working on.</summary>
    public Guid? CurrentRunId { get; set; }
}

/// <param name="StopCurrentRun">The run was cancelled or timed out, so the agent should stop the engine.</param>
public record HeartbeatResponse(bool StopCurrentRun);

/// <summary>Everything an agent needs to execute a test run.</summary>
public record JobResponse(
    Guid Id,
    string GraphicsApi,
    string EngineVersion,
    string Scene,
    int Width,
    int Height,
    bool UpdateBaseline,
    JsonElement Configuration)
{
    public static JobResponse FromModel(TestRun run) => new(
        run.Id, run.GraphicsApi, run.EngineVersion, run.SceneName, run.Width, run.Height, run.UpdateBaseline,
        JsonSerializer.Deserialize<JsonElement>(run.Configuration));
}

public record AgentResponse(
    Guid Id,
    string Name,
    string OperatingSystem,
    string CpuName,
    string GpuName,
    string DriverVersion,
    IReadOnlyList<string> SupportedApis,
    IReadOnlyList<string> EngineVersions,
    AgentStatus Status,
    DateTime LastHeartbeat)
{
    public static AgentResponse FromModel(TestAgent agent) => new(
        agent.Id, agent.Name, agent.OperatingSystem, agent.CpuName, agent.GpuName, agent.DriverVersion,
        agent.SupportedApis, agent.EngineVersions, agent.Status, agent.LastHeartbeat);
}

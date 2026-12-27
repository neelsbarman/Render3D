namespace RenderCore.Api.Models;

/// <summary>A machine that can execute tests.</summary>
public class TestAgent
{
    public Guid Id { get; set; }
    public string Name { get; set; } = "";
    public string OperatingSystem { get; set; } = "";
    public string CpuName { get; set; } = "";
    public string GpuName { get; set; } = "";
    public string DriverVersion { get; set; } = "";
    public List<string> SupportedApis { get; set; } = [];

    /// <summary>Engine builds that are installed on the machine.</summary>
    public List<string> EngineVersions { get; set; } = [];

    public AgentStatus Status { get; set; }
    public DateTime LastHeartbeat { get; set; }

    public List<TestRun> TestRuns { get; set; } = [];
}

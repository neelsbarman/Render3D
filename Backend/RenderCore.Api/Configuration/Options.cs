namespace RenderCore.Api.Configuration;

/// <summary>Agents that are allowed to connect. Keys come from the environment, never from the repository.</summary>
public class AgentAuthenticationOptions
{
    public const string m_section = "AgentAuthentication";

    public List<AgentCredential> Agents { get; set; } = [];
}

public class AgentCredential
{
    public string Name { get; set; } = "";
    public string Key { get; set; } = "";
}

/// <summary>Folder shared with the agents. The database only stores paths relative to it.</summary>
public class ArtifactStorageOptions
{
    public const string m_section = "ArtifactStorage";

    public string RootPath { get; set; } = "";
}

public class ExecutionOptions
{
    public const string m_section = "Execution";

    public int PollIntervalSeconds { get; set; } = 2;
    public int HeartbeatTimeoutSeconds { get; set; } = 30;
    public int RunTimeoutMinutes { get; set; } = 60;
    public int QueueTimeoutMinutes { get; set; } = 60;
}

/// <summary>Values that can be selected for a test run.</summary>
public class TestOptions
{
    public const string m_section = "TestOptions";

    public List<string> GraphicsApis { get; set; } = [];
    public List<string> Scenes { get; set; } = [];
    public List<Resolution> Resolutions { get; set; } = [];
}

public class Resolution
{
    public int Width { get; set; }
    public int Height { get; set; }
}

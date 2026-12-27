namespace RenderCore.Agent;

/// <summary>Settings from the "Agent" section. Name and key are passed as environment variables.</summary>
public class AgentConfiguration
{
    public const string m_section = "Agent";

    public string BackendUrl { get; set; } = "";
    public string Name { get; set; } = "";
    public string Key { get; set; } = "";

    /// <summary>Contains one folder per engine version, see build-engine.ps1.</summary>
    public string EngineBuildsDirectory { get; set; } = "";

    public string QaDirectory { get; set; } = "";

    /// <summary>Folder that is shared with the backend.</summary>
    public string ArtifactDirectory { get; set; } = "";

    /// <summary>Python with the packages from QA/requirements.txt.</summary>
    public string PythonPath { get; set; } = "";

    public int PollIntervalSeconds { get; set; } = 2;
    public int HeartbeatIntervalSeconds { get; set; } = 5;

    /// <summary>Checks the required values and turns relative paths into absolute ones.</summary>
    public void Prepare(string baseDirectory)
    {
        if (string.IsNullOrEmpty(Name) || string.IsNullOrEmpty(Key))
        {
            throw new InvalidOperationException(
                "The agent needs credentials. Set the environment variables Agent__Name and Agent__Key.");
        }

        EngineBuildsDirectory = Path.GetFullPath(EngineBuildsDirectory, baseDirectory);
        QaDirectory = Path.GetFullPath(QaDirectory, baseDirectory);
        ArtifactDirectory = Path.GetFullPath(ArtifactDirectory, baseDirectory);
        if (string.IsNullOrEmpty(PythonPath))
        {
            PythonPath = OperatingSystem.IsWindows() ? "python" : "python3";
        }
    }
}

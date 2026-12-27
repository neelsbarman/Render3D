namespace RenderCore.Api.Models;

/// <summary>Reference to a file that was created by a test run.</summary>
public class Artifact
{
    public Guid Id { get; set; }
    public Guid TestRunId { get; set; }
    public ArtifactType ArtifactType { get; set; }

    /// <summary>Path relative to the artifact storage, with forward slashes.</summary>
    public string StoragePath { get; set; } = "";

    public DateTime CreatedAt { get; set; }
}

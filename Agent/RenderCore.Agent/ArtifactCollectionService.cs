using Microsoft.Extensions.Options;
using RenderCore.Agent.Models;

namespace RenderCore.Agent;

/// <summary>Manages the folder of a test run and lists the files that were created in it.</summary>
public class ArtifactCollectionService(IOptions<AgentConfiguration> configuration)
{
    /// <summary>The backend expects exactly this folder name.</summary>
    public string CreateRunDirectory(Guid runId)
    {
        var directory = Path.Combine(configuration.Value.ArtifactDirectory, $"run-{runId}");
        Directory.CreateDirectory(directory);
        return directory;
    }

    public List<Artifact> Collect(string runDirectory)
    {
        var artifacts = new List<Artifact>();
        foreach (var path in Directory.EnumerateFiles(runDirectory, "*", SearchOption.AllDirectories).Order())
        {
            if (GetArtifactType(Path.GetFileName(path)) is { } type)
            {
                var relativePath = Path.GetRelativePath(configuration.Value.ArtifactDirectory, path).Replace('\\', '/');
                artifacts.Add(new Artifact(type, relativePath));
            }
        }
        return artifacts;
    }

    private static ArtifactType? GetArtifactType(string fileName) => fileName switch
    {
        "actual.png" => ArtifactType.Screenshot,
        "expected.png" => ArtifactType.Baseline,
        "heatmap.png" => ArtifactType.Heatmap,
        _ when fileName.EndsWith(".log") => ArtifactType.Log,
        _ when fileName.EndsWith(".json") => ArtifactType.Json,
        _ => null,
    };
}

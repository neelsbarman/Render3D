using Microsoft.Extensions.Options;
using RenderCore.Api.Configuration;

namespace RenderCore.Api.Services;

/// <summary>Access to the folder that the backend shares with the agents.</summary>
public class ArtifactStorage
{
    private readonly string m_rootPath;

    public ArtifactStorage(IOptions<ArtifactStorageOptions> options, IHostEnvironment environment)
    {
        m_rootPath = Path.GetFullPath(options.Value.RootPath, environment.ContentRootPath);
    }

    /// <summary>
    /// Returns the path in its normalized form. Only files inside the folder of the run are
    /// accepted, so a wrong path can never expose other files of the server.
    /// </summary>
    public string ValidatePath(Guid runId, string storagePath)
    {
        var fullPath = Path.GetFullPath(storagePath, m_rootPath);
        var runDirectory = Path.Combine(m_rootPath, GetRunFolder(runId)) + Path.DirectorySeparatorChar;
        if (!fullPath.StartsWith(runDirectory, StringComparison.Ordinal))
        {
            throw new InvalidRequestException($"The artifact path '{storagePath}' is outside the folder of the run.");
        }
        return Path.GetRelativePath(m_rootPath, fullPath).Replace('\\', '/');
    }

    public string GetFullPath(string storagePath) => Path.GetFullPath(storagePath, m_rootPath);

    /// <summary>The agent uses the same naming rule.</summary>
    public static string GetRunFolder(Guid runId) => $"run-{runId}";
}

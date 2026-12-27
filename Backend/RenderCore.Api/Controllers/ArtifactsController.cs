using Microsoft.AspNetCore.Mvc;
using RenderCore.Api.Repositories;
using RenderCore.Api.Services;

namespace RenderCore.Api.Controllers;

[ApiController]
[Route("api/artifacts")]
public class ArtifactsController(TestRunRepository testRuns, ArtifactStorage storage) : ControllerBase
{
    /// <summary>Returns the file itself: an image, a log or a JSON document.</summary>
    [HttpGet("{id:guid}/content")]
    public async Task<IActionResult> GetContent(Guid id)
    {
        var artifact = await testRuns.FindArtifactAsync(id)
            ?? throw new NotFoundException($"The artifact {id} does not exist.");

        var path = storage.GetFullPath(artifact.StoragePath);
        if (!System.IO.File.Exists(path))
        {
            throw new NotFoundException($"The file {artifact.StoragePath} is no longer in the artifact storage.");
        }

        var contentType = Path.GetExtension(path).ToLowerInvariant() switch
        {
            ".png" => "image/png",
            ".json" => "application/json",
            _ => "text/plain; charset=utf-8",
        };
        return PhysicalFile(path, contentType);
    }
}

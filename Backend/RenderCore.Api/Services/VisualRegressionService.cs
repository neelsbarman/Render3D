using RenderCore.Api.DTOs;
using RenderCore.Api.Models;
using RenderCore.Api.Repositories;

namespace RenderCore.Api.Services;

/// <summary>Stores and returns screenshot comparisons. The comparison itself is done by the QA scripts.</summary>
public class VisualRegressionService(TestRunRepository testRuns)
{
    /// <summary>Connects the measured values with the images they belong to.</summary>
    public VisualComparison CreateComparison(SubmittedVisualComparison submitted, List<Artifact> artifacts)
    {
        Artifact? Find(ArtifactType type) => artifacts.Find(artifact => artifact.ArtifactType == type);

        var actual = Find(ArtifactType.Screenshot)
            ?? throw new InvalidRequestException("A visual comparison needs a screenshot artifact.");
        var baseline = Find(ArtifactType.Baseline);
        if (submitted.Passed && baseline is null)
        {
            throw new InvalidRequestException("A visual comparison cannot pass without a baseline image.");
        }

        return new VisualComparison
        {
            ActualArtifactId = actual.Id,
            BaselineArtifactId = baseline?.Id,
            HeatmapArtifactId = Find(ArtifactType.Heatmap)?.Id,
            Mae = submitted.Mae,
            ChangedPixelPercent = submitted.ChangedPixelPercent,
            Ssim = submitted.Ssim,
            Threshold = submitted.Threshold,
            Passed = submitted.Passed,
        };
    }

    public Task<List<VisualComparison>> GetForRunAsync(Guid runId) => testRuns.GetComparisonsAsync(runId);
}

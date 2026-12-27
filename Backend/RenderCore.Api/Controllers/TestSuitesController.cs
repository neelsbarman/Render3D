using System.Text.Json;
using Microsoft.AspNetCore.Mvc;
using Microsoft.Extensions.Options;
using RenderCore.Api.Configuration;
using RenderCore.Api.DTOs;
using RenderCore.Api.Models;
using RenderCore.Api.Repositories;
using RenderCore.Api.Services;

namespace RenderCore.Api.Controllers;

[ApiController]
[Route("api/test-suites")]
public class TestSuitesController(
    TestSuiteRepository testSuites,
    AgentService agents,
    IOptions<TestOptions> testOptions) : ControllerBase
{
    [HttpGet]
    public async Task<IEnumerable<TestSuiteResponse>> List() =>
        (await testSuites.GetActiveAsync()).Select(suite => new TestSuiteResponse(
            suite.Id, suite.Name, suite.Description, suite.TestType,
            JsonSerializer.Deserialize<JsonElement>(suite.Configuration)));

    /// <summary>Values that can be selected when a test run is created.</summary>
    [HttpGet("options")]
    public async Task<TestOptionsResponse> GetOptions()
    {
        // Only offer engine versions that some connected agent can actually start.
        var engineVersions = (await agents.GetAllAsync())
            .Where(agent => agent.Status != AgentStatus.Offline)
            .SelectMany(agent => agent.EngineVersions)
            .Distinct()
            .OrderByDescending(Version.Parse)
            .ToList();

        var options = testOptions.Value;
        return new TestOptionsResponse(
            options.GraphicsApis,
            options.Scenes,
            options.Resolutions.Select(size => new ResolutionDto { Width = size.Width, Height = size.Height }).ToList(),
            engineVersions);
    }
}

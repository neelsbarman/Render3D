using Microsoft.AspNetCore.Mvc;
using RenderCore.Api.DTOs;
using RenderCore.Api.Middleware;
using RenderCore.Api.Services;

namespace RenderCore.Api.Controllers;

/// <summary>Everything except the list is only available to authenticated agents.</summary>
[ApiController]
[Route("api/agents")]
public class AgentsController(AgentService agents, TestExecutionService execution) : ControllerBase
{
    private string AgentName => AgentAuthenticationMiddleware.GetAgentName(HttpContext);

    [HttpGet]
    public async Task<IEnumerable<AgentResponse>> List() => (await agents.GetAllAsync()).Select(AgentResponse.FromModel);

    [HttpPost("register")]
    public async Task<AgentResponse> Register(RegisterAgentRequest request) =>
        AgentResponse.FromModel(await agents.RegisterAsync(AgentName, request));

    [HttpPost("heartbeat")]
    public Task<HeartbeatResponse> Heartbeat(HeartbeatRequest request) =>
        agents.HeartbeatAsync(AgentName, request.CurrentRunId);

    /// <summary>Returns 204 No Content if there is nothing to do.</summary>
    [HttpGet("jobs/next")]
    public async Task<ActionResult<JobResponse>> GetNextJob()
    {
        var agent = await agents.GetByNameAsync(AgentName);
        var run = await execution.GetNextJobAsync(agent);
        return run is null ? NoContent() : JobResponse.FromModel(run);
    }

    [HttpPost("jobs/{id:guid}/start")]
    public async Task<IActionResult> Start(Guid id)
    {
        await execution.StartAsync(await agents.GetByNameAsync(AgentName), id);
        return NoContent();
    }

    [HttpPost("jobs/{id:guid}/complete")]
    public async Task<ActionResult<TestRunResponse>> Complete(Guid id, TestResultRequest request)
    {
        var run = await execution.CompleteAsync(await agents.GetByNameAsync(AgentName), id, request);
        return TestRunResponse.FromModel(run);
    }

    [HttpPost("jobs/{id:guid}/fail")]
    public async Task<IActionResult> Fail(Guid id, JobFailureRequest request)
    {
        await execution.FailAsync(await agents.GetByNameAsync(AgentName), id, request);
        return NoContent();
    }
}

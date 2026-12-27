using Microsoft.AspNetCore.Mvc;
using RenderCore.Api.DTOs;
using RenderCore.Api.Services;

namespace RenderCore.Api.Controllers;

[ApiController]
[Route("api")]
public class MetricsController(DashboardService dashboard, BenchmarkService benchmarks) : ControllerBase
{
    [HttpGet("dashboard/summary")]
    public Task<DashboardSummaryResponse> GetSummary() => dashboard.GetSummaryAsync();

    [HttpGet("benchmarks/workloads")]
    public Task<List<BenchmarkWorkloadResponse>> GetWorkloads() => benchmarks.GetWorkloadsAsync();

    [HttpGet("benchmarks/compare")]
    public Task<BenchmarkComparisonResponse> Compare([FromQuery] BenchmarkCompareQuery query) => benchmarks.CompareAsync(query);
}

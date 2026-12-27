using System.Text.Json;
using System.Text.Json.Serialization;
using Microsoft.EntityFrameworkCore;
using RenderCore.Api.BackgroundJobs;
using RenderCore.Api.Configuration;
using RenderCore.Api.Data;
using RenderCore.Api.Middleware;
using RenderCore.Api.Repositories;
using RenderCore.Api.Services;

var builder = WebApplication.CreateBuilder(args);

var connectionString = builder.Configuration.GetConnectionString("RenderCore");
if (string.IsNullOrEmpty(connectionString))
{
    throw new InvalidOperationException(
        "The database connection is missing. Set the environment variable ConnectionStrings__RenderCore.");
}
builder.Services.AddDbContext<RenderCoreDbContext>(options => options.UseNpgsql(connectionString));

builder.Services.Configure<AgentAuthenticationOptions>(
    builder.Configuration.GetSection(AgentAuthenticationOptions.m_section));
builder.Services.Configure<ArtifactStorageOptions>(builder.Configuration.GetSection(ArtifactStorageOptions.m_section));
builder.Services.Configure<ExecutionOptions>(builder.Configuration.GetSection(ExecutionOptions.m_section));
builder.Services.Configure<TestOptions>(builder.Configuration.GetSection(TestOptions.m_section));

builder.Services.AddScoped<TestRunRepository>();
builder.Services.AddScoped<TestSuiteRepository>();
builder.Services.AddScoped<AgentRepository>();
builder.Services.AddScoped<BenchmarkRepository>();

builder.Services.AddScoped<TestRunService>();
builder.Services.AddScoped<TestExecutionService>();
builder.Services.AddScoped<AgentService>();
builder.Services.AddScoped<BenchmarkService>();
builder.Services.AddScoped<VisualRegressionService>();
builder.Services.AddScoped<DashboardService>();
builder.Services.AddScoped<TestSuiteSeeder>();
builder.Services.AddSingleton<ArtifactStorage>();

builder.Services.AddHostedService<TestExecutionWorker>();

builder.Services.AddControllers().AddJsonOptions(options =>
    options.JsonSerializerOptions.Converters.Add(new JsonStringEnumConverter()));

var app = builder.Build();

app.UseMiddleware<ExceptionHandlingMiddleware>();
app.UseMiddleware<AgentAuthenticationMiddleware>();
app.MapControllers();

using (var scope = app.Services.CreateScope())
{
    await scope.ServiceProvider.GetRequiredService<RenderCoreDbContext>().Database.MigrateAsync();

    var jsonOptions = new JsonSerializerOptions(JsonSerializerDefaults.Web);
    jsonOptions.Converters.Add(new JsonStringEnumConverter());
    await scope.ServiceProvider.GetRequiredService<TestSuiteSeeder>()
        .SeedAsync(Path.Combine(AppContext.BaseDirectory, "TestSuites"), jsonOptions);
}

app.Run();

/// <summary>Makes the entry point visible to the integration tests.</summary>
public partial class Program;

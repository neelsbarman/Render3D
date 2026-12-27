using Microsoft.Extensions.Options;
using RenderCore.Agent;

var builder = Host.CreateApplicationBuilder(args);

builder.Services.AddOptions<AgentConfiguration>()
    .Bind(builder.Configuration.GetSection(AgentConfiguration.m_section))
    .PostConfigure(configuration => configuration.Prepare(builder.Environment.ContentRootPath));

builder.Services.AddHttpClient<BackendClient>((services, http) =>
{
    var configuration = services.GetRequiredService<IOptions<AgentConfiguration>>().Value;
    http.BaseAddress = new Uri(configuration.BackendUrl.TrimEnd('/') + "/");
    // Well below the 30 seconds without a heartbeat after which the backend gives up on an agent.
    http.Timeout = TimeSpan.FromSeconds(10);
    http.DefaultRequestHeaders.Add("X-Agent-Name", configuration.Name);
    http.DefaultRequestHeaders.Add("X-Agent-Key", configuration.Key);
});

builder.Services.AddSingleton<ProcessExecutionService>();
builder.Services.AddSingleton<EngineRunner>();
builder.Services.AddSingleton<QaAnalysisService>();
builder.Services.AddSingleton<TestExecutor>();
builder.Services.AddSingleton<HardwareInfoService>();
builder.Services.AddSingleton<ArtifactCollectionService>();
builder.Services.AddSingleton<AgentRegistrationService>();
builder.Services.AddSingleton<ResultSubmissionService>();
builder.Services.AddHostedService<JobPollingService>();

try
{
    await builder.Build().RunAsync();
}
catch (InvalidOperationException exception)
{
    Console.Error.WriteLine(exception.Message);
    Environment.ExitCode = 1;
}

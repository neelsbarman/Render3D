using System.Net.Http.Json;
using System.Text.Json;
using System.Text.Json.Serialization;
using Microsoft.AspNetCore.Hosting;
using Microsoft.AspNetCore.Mvc.Testing;
using Microsoft.Extensions.DependencyInjection;
using Npgsql;
using RenderCore.Api.Data;
using RenderCore.Api.DTOs;

namespace RenderCore.Api.Tests;

/// <summary>
/// Skips a test if no PostgreSQL server is configured. Set RENDERCORE_TEST_DB to a connection
/// string without a database, for example "Host=localhost;Username=postgres;Password=...".
/// </summary>
public sealed class PostgresFactAttribute : FactAttribute
{
    public static readonly string? m_connectionString = Environment.GetEnvironmentVariable("RENDERCORE_TEST_DB");

    public PostgresFactAttribute()
    {
        if (string.IsNullOrEmpty(m_connectionString))
        {
            Skip = "RENDERCORE_TEST_DB is not set.";
        }
    }
}

/// <summary>Starts the real backend with an empty database that is deleted afterwards.</summary>
public sealed class BackendFixture : WebApplicationFactory<Program>
{
    public const string m_agentName = "test-agent";
    public const string m_secondAgentName = "second-agent";
    public const string m_agentKey = "key-for-tests";

    public static readonly JsonSerializerOptions m_json = new(JsonSerializerDefaults.Web)
    {
        Converters = { new JsonStringEnumConverter() },
    };

    private readonly string m_databaseName = $"rendercore_test_{Guid.NewGuid():N}";

    public string ArtifactDirectory { get; } = Path.Combine(Path.GetTempPath(), $"rendercore-api-{Guid.NewGuid()}");

    protected override void ConfigureWebHost(IWebHostBuilder builder)
    {
        var connection = new NpgsqlConnectionStringBuilder(PostgresFactAttribute.m_connectionString) { Database = m_databaseName };
        builder.UseSetting("ConnectionStrings:RenderCore", connection.ConnectionString);
        builder.UseSetting("AgentAuthentication:Agents:0:Name", m_agentName);
        builder.UseSetting("AgentAuthentication:Agents:0:Key", m_agentKey);
        builder.UseSetting("AgentAuthentication:Agents:1:Name", m_secondAgentName);
        builder.UseSetting("AgentAuthentication:Agents:1:Key", m_agentKey);
        builder.UseSetting("ArtifactStorage:RootPath", ArtifactDirectory);
        // The tests call the queue processing themselves instead of waiting for the worker.
        builder.UseSetting("Execution:PollIntervalSeconds", "86400");
    }

    public HttpClient CreateAgentClient(string name = m_agentName, string key = m_agentKey)
    {
        var client = CreateClient();
        client.DefaultRequestHeaders.Add("X-Agent-Name", name);
        client.DefaultRequestHeaders.Add("X-Agent-Key", key);
        return client;
    }

    public async Task RegisterAgentAsync(HttpClient agent, params string[] apis)
    {
        var response = await agent.PostAsJsonAsync("/api/agents/register", new RegisterAgentRequest
        {
            OperatingSystem = "Test OS", CpuName = "Test CPU", GpuName = "Test GPU", DriverVersion = "1.0",
            SupportedApis = apis.Length > 0 ? [.. apis] : ["OpenGL"], EngineVersions = ["1.0.0", "1.1.0"],
        });
        response.EnsureSuccessStatusCode();
    }

    public async Task WithServiceAsync<T>(Func<T, Task> action) where T : notnull
    {
        using var scope = Services.CreateScope();
        await action(scope.ServiceProvider.GetRequiredService<T>());
    }

    public override async ValueTask DisposeAsync()
    {
        if (!string.IsNullOrEmpty(PostgresFactAttribute.m_connectionString))
        {
            await WithServiceAsync<RenderCoreDbContext>(database => database.Database.EnsureDeletedAsync());
        }
        if (Directory.Exists(ArtifactDirectory))
        {
            Directory.Delete(ArtifactDirectory, recursive: true);
        }
        await base.DisposeAsync();
    }
}

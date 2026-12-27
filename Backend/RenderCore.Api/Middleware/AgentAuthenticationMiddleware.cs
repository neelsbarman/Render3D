using System.Security.Cryptography;
using System.Text;
using Microsoft.AspNetCore.Mvc;
using Microsoft.Extensions.Options;
using RenderCore.Api.Configuration;

namespace RenderCore.Api.Middleware;

/// <summary>
/// Protects the endpoints that are used by agents. Every agent has its own name and key, so an
/// unknown machine cannot register itself or submit benchmark data.
/// </summary>
public class AgentAuthenticationMiddleware(RequestDelegate next, IOptions<AgentAuthenticationOptions> options)
{
    public const string m_nameHeader = "X-Agent-Name";
    public const string m_keyHeader = "X-Agent-Key";

    private static readonly PathString[] m_protectedPaths =
        ["/api/agents/register", "/api/agents/heartbeat", "/api/agents/jobs"];

    public async Task InvokeAsync(HttpContext context)
    {
        if (!m_protectedPaths.Any(path => context.Request.Path.StartsWithSegments(path)))
        {
            await next(context);
            return;
        }

        var name = context.Request.Headers[m_nameHeader].ToString();
        var key = context.Request.Headers[m_keyHeader].ToString();
        var credential = options.Value.Agents.Find(agent => agent.Name == name);

        if (credential is null || credential.Key.Length == 0 || !KeysMatch(credential.Key, key))
        {
            context.Response.StatusCode = StatusCodes.Status401Unauthorized;
            await context.Response.WriteAsJsonAsync(new ProblemDetails
            {
                Status = StatusCodes.Status401Unauthorized,
                Title = "Unknown agent name or wrong key.",
            });
            return;
        }

        context.Items[m_nameHeader] = credential.Name;
        await next(context);
    }

    public static string GetAgentName(HttpContext context) => (string)context.Items[m_nameHeader]!;

    // Takes the same time for every wrong key, so the response time reveals nothing about it.
    private static bool KeysMatch(string expected, string actual) =>
        CryptographicOperations.FixedTimeEquals(
            SHA256.HashData(Encoding.UTF8.GetBytes(expected)), SHA256.HashData(Encoding.UTF8.GetBytes(actual)));
}

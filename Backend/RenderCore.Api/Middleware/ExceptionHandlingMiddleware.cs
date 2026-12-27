using Microsoft.AspNetCore.Mvc;
using Microsoft.EntityFrameworkCore;
using RenderCore.Api.Services;

namespace RenderCore.Api.Middleware;

/// <summary>Turns exceptions into error responses with a readable message.</summary>
public class ExceptionHandlingMiddleware(RequestDelegate next, ILogger<ExceptionHandlingMiddleware> logger)
{
    public async Task InvokeAsync(HttpContext context)
    {
        try
        {
            await next(context);
        }
        catch (Exception exception) when (!context.Response.HasStarted)
        {
            var (status, message) = exception switch
            {
                InvalidRequestException => (StatusCodes.Status400BadRequest, exception.Message),
                NotFoundException => (StatusCodes.Status404NotFound, exception.Message),
                ConflictException => (StatusCodes.Status409Conflict, exception.Message),
                DbUpdateConcurrencyException => (StatusCodes.Status409Conflict,
                    "The test run was changed by someone else at the same time."),
                _ => (StatusCodes.Status500InternalServerError, "An unexpected error occurred."),
            };
            if (status == StatusCodes.Status500InternalServerError)
            {
                logger.LogError(exception, "Request {Method} {Path} failed", context.Request.Method, context.Request.Path);
            }

            context.Response.StatusCode = status;
            await context.Response.WriteAsJsonAsync(new ProblemDetails { Status = status, Title = message });
        }
    }
}

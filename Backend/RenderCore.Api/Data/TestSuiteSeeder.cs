using System.Text.Json;
using Microsoft.EntityFrameworkCore;
using RenderCore.Api.Models;

namespace RenderCore.Api.Data;

/// <summary>Imports the suite definitions from QA/TestSuites into the database.</summary>
public class TestSuiteSeeder(RenderCoreDbContext database, ILogger<TestSuiteSeeder> logger)
{
    private sealed record SuiteFile(string Name, string Description, TestType TestType, JsonElement Configuration);

    public async Task SeedAsync(string directory, JsonSerializerOptions jsonOptions)
    {
        var existing = await database.TestSuites.ToDictionaryAsync(suite => suite.Name);
        var importedNames = new HashSet<string>();

        foreach (var path in Directory.GetFiles(directory, "*.json"))
        {
            var file = JsonSerializer.Deserialize<SuiteFile>(await File.ReadAllTextAsync(path), jsonOptions)
                ?? throw new InvalidDataException($"The test suite file {path} is empty.");

            if (!existing.TryGetValue(file.Name, out var suite))
            {
                suite = new TestSuite { Id = Guid.NewGuid(), Name = file.Name };
                database.TestSuites.Add(suite);
            }
            suite.Description = file.Description;
            suite.TestType = file.TestType;
            suite.Configuration = file.Configuration.GetRawText();
            suite.IsActive = true;
            importedNames.Add(file.Name);
        }

        // Suites that no longer exist are kept for the old runs, but cannot be started anymore.
        foreach (var suite in existing.Values.Where(suite => !importedNames.Contains(suite.Name)))
        {
            suite.IsActive = false;
        }

        await database.SaveChangesAsync();
        logger.LogInformation("Imported {Count} test suites", importedNames.Count);
    }
}

using Microsoft.EntityFrameworkCore;
using RenderCore.Api.Data;
using RenderCore.Api.Models;

namespace RenderCore.Api.Repositories;

public class TestSuiteRepository(RenderCoreDbContext database)
{
    public Task<List<TestSuite>> GetActiveAsync() =>
        database.TestSuites.AsNoTracking().Where(suite => suite.IsActive).OrderBy(suite => suite.Name).ToListAsync();
}

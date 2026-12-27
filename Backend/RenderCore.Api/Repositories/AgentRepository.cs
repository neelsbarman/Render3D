using Microsoft.EntityFrameworkCore;
using RenderCore.Api.Data;
using RenderCore.Api.Models;

namespace RenderCore.Api.Repositories;

public class AgentRepository(RenderCoreDbContext database)
{
    public void Add(TestAgent agent) => database.TestAgents.Add(agent);

    public Task SaveChangesAsync() => database.SaveChangesAsync();

    public Task<List<TestAgent>> GetAllAsync() => database.TestAgents.OrderBy(agent => agent.Name).ToListAsync();

    public Task<TestAgent?> FindByNameAsync(string name) =>
        database.TestAgents.FirstOrDefaultAsync(agent => agent.Name == name);
}

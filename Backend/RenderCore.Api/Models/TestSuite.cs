namespace RenderCore.Api.Models;

public class TestSuite
{
    public Guid Id { get; set; }
    public string Name { get; set; } = "";
    public string Description { get; set; } = "";
    public TestType TestType { get; set; }

    /// <summary>JSON document, see QA/Contracts/test-suite.schema.json.</summary>
    public string Configuration { get; set; } = "{}";

    public bool IsActive { get; set; } = true;

    public List<TestRun> TestRuns { get; set; } = [];
}

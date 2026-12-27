namespace RenderCore.Api.Models;

// All enums are stored as text, so the database stays readable.

public enum TestType { Functional, Visual, Performance, Combined }

public enum AgentStatus { Online, Busy, Offline }

/// <summary>
/// Failed means that the engine or a check failed. Error means that the test could not be
/// carried out, for example because the agent disappeared.
/// </summary>
public enum TestRunStatus { Queued, Running, Passed, Failed, Error, TimedOut, Cancelled }

public enum TestResultStatus { Passed, Failed }

public enum ArtifactType { Screenshot, Baseline, Heatmap, Log, Json }

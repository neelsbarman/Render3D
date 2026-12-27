namespace RenderCore.Agent.Tests;

/// <summary>Replaces the engine and Python: writes their files without starting a program.</summary>
internal sealed class FakeProcesses : ProcessExecutionService
{
    public int EngineExitCode { get; set; }
    public bool EngineTimesOut { get; set; }
    public int ScriptExitCode { get; set; }
    public double FrameTimeMs { get; set; } = 10;
    public TimeSpan EngineDuration { get; set; }

    public override async Task<ProcessResult> RunAsync(string fileName, IEnumerable<string> arguments,
        string workingDirectory, TimeSpan timeout, CancellationToken cancellationToken)
    {
        var list = arguments.ToList();
        var output = list[list.IndexOf("--output") + 1];
        if (fileName != "python" && !list.Contains("--probe"))
        {
            await Task.Delay(EngineDuration, cancellationToken);
        }
        var exitCode = fileName == "python" ? RunScript(list[0], output) : RunEngine(list, output);
        return new ProcessResult(exitCode, EngineTimesOut && fileName != "python", "", "", TimeSpan.FromSeconds(1), 1000);
    }

    private int RunScript(string script, string output)
    {
        if (script.EndsWith("image_compare.py"))
        {
            Write(output, "visual-result.json",
                """{"passed": true, "message": "ok", "mae": 0.1, "changedPixelPercent": 0.25, "ssim": 0.99}""");
        }
        else
        {
            Write(output, "performance-result.json", """{"passed": true, "message": "ok", "regressionPercent": 3.5}""");
        }
        return ScriptExitCode;
    }

    private int RunEngine(List<string> arguments, string output)
    {
        if (EngineExitCode != 0 || EngineTimesOut)
        {
            return EngineExitCode;
        }

        Write(output, "environment.json", """{"gpuName": "Test GPU", "driverVersion": "1.0", "operatingSystem": "Test OS"}""");
        Write(output, "result.json", $$"""
            {"status": "Completed", "errorMessage": null, "metrics": {"averageFps": 100, "averageFrameTimeMs": {{FrameTimeMs}},
             "p95FrameTimeMs": 12, "cpuFrameTimeMs": 1, "gpuFrameTimeMs": null, "drawCalls": 3, "objectCount": 2, "memoryBytes": 1000} }
            """);
        if (arguments.Contains("--functional"))
        {
            Write(output, "functional.json", """
                {"tests": [{"name": "CreateWindow", "status": "Passed", "durationMs": 1, "errorMessage": null},
                           {"name": "RenderCube", "status": "Passed", "durationMs": 1, "errorMessage": null}]}
                """);
        }
        if (arguments.Contains("--capture"))
        {
            Write(output, "actual.png", "image");
        }
        return 0;
    }

    private static void Write(string directory, string fileName, string text) =>
        File.WriteAllText(Path.Combine(directory, fileName), text);
}

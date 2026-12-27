using System.Text.Json;
using Microsoft.EntityFrameworkCore;
using Microsoft.EntityFrameworkCore.ChangeTracking;
using Microsoft.EntityFrameworkCore.Metadata.Builders;
using RenderCore.Api.Models;

namespace RenderCore.Api.Data;

public class RenderCoreDbContext(DbContextOptions<RenderCoreDbContext> options) : DbContext(options)
{
    public DbSet<TestSuite> TestSuites => Set<TestSuite>();
    public DbSet<TestAgent> TestAgents => Set<TestAgent>();
    public DbSet<TestRun> TestRuns => Set<TestRun>();
    public DbSet<TestResult> TestResults => Set<TestResult>();
    public DbSet<BenchmarkMetric> BenchmarkMetrics => Set<BenchmarkMetric>();
    public DbSet<Artifact> Artifacts => Set<Artifact>();
    public DbSet<VisualComparison> VisualComparisons => Set<VisualComparison>();

    protected override void ConfigureConventions(ModelConfigurationBuilder configuration)
    {
        configuration.Properties<TestType>().HaveConversion<string>().HaveMaxLength(20);
        configuration.Properties<AgentStatus>().HaveConversion<string>().HaveMaxLength(20);
        configuration.Properties<TestRunStatus>().HaveConversion<string>().HaveMaxLength(20);
        configuration.Properties<TestResultStatus>().HaveConversion<string>().HaveMaxLength(20);
        configuration.Properties<ArtifactType>().HaveConversion<string>().HaveMaxLength(20);
    }

    protected override void OnModelCreating(ModelBuilder modelBuilder)
    {
        modelBuilder.Entity<TestSuite>(suite =>
        {
            suite.Property(s => s.Name).HasMaxLength(200);
            suite.Property(s => s.Configuration).HasColumnType("jsonb");
            suite.HasIndex(s => s.Name).IsUnique();
        });

        modelBuilder.Entity<TestAgent>(agent =>
        {
            agent.Property(a => a.Name).HasMaxLength(200);
            agent.Property(a => a.OperatingSystem).HasMaxLength(200);
            agent.Property(a => a.CpuName).HasMaxLength(200);
            agent.Property(a => a.GpuName).HasMaxLength(200);
            agent.Property(a => a.DriverVersion).HasMaxLength(200);
            StoreAsJson(agent.Property(a => a.SupportedApis));
            StoreAsJson(agent.Property(a => a.EngineVersions));
            agent.HasIndex(a => a.Name).IsUnique();
        });

        modelBuilder.Entity<TestRun>(run =>
        {
            run.Property(r => r.GraphicsApi).HasMaxLength(20);
            run.Property(r => r.EngineVersion).HasMaxLength(20);
            run.Property(r => r.SceneName).HasMaxLength(100);
            run.Property(r => r.Configuration).HasColumnType("jsonb");
            run.Property(r => r.Environment).HasColumnType("jsonb");
            run.HasOne(r => r.TestSuite).WithMany(s => s.TestRuns).OnDelete(DeleteBehavior.Restrict);
            run.HasOne(r => r.Agent).WithMany(a => a.TestRuns).HasForeignKey(r => r.AgentId)
                .OnDelete(DeleteBehavior.Restrict);
            run.HasIndex(r => r.Status);
            run.HasIndex(r => r.CreatedAt);
        });

        modelBuilder.Entity<TestResult>().Property(r => r.TestName).HasMaxLength(200);
        modelBuilder.Entity<BenchmarkMetric>().Property(m => m.Stage).HasMaxLength(100);

        // The ids are assigned in the code because the comparisons refer to them. Without this
        // line EF would take an artifact that already has an id for an existing row.
        modelBuilder.Entity<Artifact>().Property(artifact => artifact.Id).ValueGeneratedNever();

        modelBuilder.Entity<VisualComparison>(comparison =>
        {
            comparison.HasOne<Artifact>().WithMany().HasForeignKey(c => c.BaselineArtifactId);
            comparison.HasOne<Artifact>().WithMany().HasForeignKey(c => c.ActualArtifactId);
            comparison.HasOne<Artifact>().WithMany().HasForeignKey(c => c.HeatmapArtifactId);
        });
    }

    private static void StoreAsJson(PropertyBuilder<List<string>> property)
    {
        property.HasColumnType("jsonb").HasConversion(
            list => JsonSerializer.Serialize(list, JsonSerializerOptions.Default),
            json => JsonSerializer.Deserialize<List<string>>(json, JsonSerializerOptions.Default) ?? new List<string>(),
            new ValueComparer<List<string>>(
                (first, second) => first!.SequenceEqual(second!),
                list => list.Aggregate(0, (hash, item) => HashCode.Combine(hash, item)),
                list => list.ToList()));
    }
}

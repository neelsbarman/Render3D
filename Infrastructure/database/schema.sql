-- Generated from the EF Core migrations; the backend creates this schema when it starts.
-- dotnet ef migrations script --project RenderCore.Api -o ../Infrastructure/database/schema.sql

CREATE TABLE IF NOT EXISTS "__EFMigrationsHistory" (
    "MigrationId" character varying(150) NOT NULL,
    "ProductVersion" character varying(32) NOT NULL,
    CONSTRAINT "PK___EFMigrationsHistory" PRIMARY KEY ("MigrationId")
);

START TRANSACTION;
CREATE TABLE "TestAgents" (
    "Id" uuid NOT NULL,
    "Name" character varying(200) NOT NULL,
    "OperatingSystem" character varying(200) NOT NULL,
    "CpuName" character varying(200) NOT NULL,
    "GpuName" character varying(200) NOT NULL,
    "DriverVersion" character varying(200) NOT NULL,
    "SupportedApis" jsonb NOT NULL,
    "EngineVersions" jsonb NOT NULL,
    "Status" character varying(20) NOT NULL,
    "LastHeartbeat" timestamp with time zone NOT NULL,
    CONSTRAINT "PK_TestAgents" PRIMARY KEY ("Id")
);

CREATE TABLE "TestSuites" (
    "Id" uuid NOT NULL,
    "Name" character varying(200) NOT NULL,
    "Description" text NOT NULL,
    "TestType" character varying(20) NOT NULL,
    "Configuration" jsonb NOT NULL,
    "IsActive" boolean NOT NULL,
    CONSTRAINT "PK_TestSuites" PRIMARY KEY ("Id")
);

CREATE TABLE "TestRuns" (
    "Id" uuid NOT NULL,
    "TestSuiteId" uuid NOT NULL,
    "AgentId" uuid,
    "GraphicsApi" character varying(20) NOT NULL,
    "EngineVersion" character varying(20) NOT NULL,
    "SceneName" character varying(100) NOT NULL,
    "Width" integer NOT NULL,
    "Height" integer NOT NULL,
    "Configuration" jsonb NOT NULL,
    "UpdateBaseline" boolean NOT NULL,
    "Status" character varying(20) NOT NULL,
    "CreatedAt" timestamp with time zone NOT NULL,
    "StartedAt" timestamp with time zone,
    "CompletedAt" timestamp with time zone,
    "ErrorMessage" text,
    "ExitCode" integer,
    "PeakMemoryBytes" bigint,
    "FrameTimeChangePercent" double precision,
    "Environment" jsonb,
    CONSTRAINT "PK_TestRuns" PRIMARY KEY ("Id"),
    CONSTRAINT "FK_TestRuns_TestAgents_AgentId" FOREIGN KEY ("AgentId") REFERENCES "TestAgents" ("Id") ON DELETE RESTRICT,
    CONSTRAINT "FK_TestRuns_TestSuites_TestSuiteId" FOREIGN KEY ("TestSuiteId") REFERENCES "TestSuites" ("Id") ON DELETE RESTRICT
);

CREATE TABLE "Artifacts" (
    "Id" uuid NOT NULL,
    "TestRunId" uuid NOT NULL,
    "ArtifactType" character varying(20) NOT NULL,
    "StoragePath" text NOT NULL,
    "CreatedAt" timestamp with time zone NOT NULL,
    CONSTRAINT "PK_Artifacts" PRIMARY KEY ("Id"),
    CONSTRAINT "FK_Artifacts_TestRuns_TestRunId" FOREIGN KEY ("TestRunId") REFERENCES "TestRuns" ("Id") ON DELETE CASCADE
);

CREATE TABLE "BenchmarkMetrics" (
    "Id" uuid NOT NULL,
    "TestRunId" uuid NOT NULL,
    "Stage" character varying(100) NOT NULL,
    "Sequence" integer NOT NULL,
    "IsTrial" boolean NOT NULL,
    "AverageFps" double precision NOT NULL,
    "AverageFrameTimeMs" double precision NOT NULL,
    "P95FrameTimeMs" double precision NOT NULL,
    "CpuFrameTimeMs" double precision NOT NULL,
    "GpuFrameTimeMs" double precision,
    "DrawCalls" integer NOT NULL,
    "ObjectCount" integer NOT NULL,
    "MemoryBytes" bigint NOT NULL,
    CONSTRAINT "PK_BenchmarkMetrics" PRIMARY KEY ("Id"),
    CONSTRAINT "FK_BenchmarkMetrics_TestRuns_TestRunId" FOREIGN KEY ("TestRunId") REFERENCES "TestRuns" ("Id") ON DELETE CASCADE
);

CREATE TABLE "TestResults" (
    "Id" uuid NOT NULL,
    "TestRunId" uuid NOT NULL,
    "TestName" character varying(200) NOT NULL,
    "TestType" character varying(20) NOT NULL,
    "Status" character varying(20) NOT NULL,
    "DurationMs" double precision NOT NULL,
    "ErrorMessage" text,
    CONSTRAINT "PK_TestResults" PRIMARY KEY ("Id"),
    CONSTRAINT "FK_TestResults_TestRuns_TestRunId" FOREIGN KEY ("TestRunId") REFERENCES "TestRuns" ("Id") ON DELETE CASCADE
);

CREATE TABLE "VisualComparisons" (
    "Id" uuid NOT NULL,
    "TestRunId" uuid NOT NULL,
    "BaselineArtifactId" uuid,
    "ActualArtifactId" uuid NOT NULL,
    "HeatmapArtifactId" uuid,
    "Mae" double precision,
    "ChangedPixelPercent" double precision,
    "Ssim" double precision,
    "Threshold" double precision NOT NULL,
    "Passed" boolean NOT NULL,
    CONSTRAINT "PK_VisualComparisons" PRIMARY KEY ("Id"),
    CONSTRAINT "FK_VisualComparisons_Artifacts_ActualArtifactId" FOREIGN KEY ("ActualArtifactId") REFERENCES "Artifacts" ("Id") ON DELETE CASCADE,
    CONSTRAINT "FK_VisualComparisons_Artifacts_BaselineArtifactId" FOREIGN KEY ("BaselineArtifactId") REFERENCES "Artifacts" ("Id"),
    CONSTRAINT "FK_VisualComparisons_Artifacts_HeatmapArtifactId" FOREIGN KEY ("HeatmapArtifactId") REFERENCES "Artifacts" ("Id"),
    CONSTRAINT "FK_VisualComparisons_TestRuns_TestRunId" FOREIGN KEY ("TestRunId") REFERENCES "TestRuns" ("Id") ON DELETE CASCADE
);

CREATE INDEX "IX_Artifacts_TestRunId" ON "Artifacts" ("TestRunId");

CREATE INDEX "IX_BenchmarkMetrics_TestRunId" ON "BenchmarkMetrics" ("TestRunId");

CREATE UNIQUE INDEX "IX_TestAgents_Name" ON "TestAgents" ("Name");

CREATE INDEX "IX_TestResults_TestRunId" ON "TestResults" ("TestRunId");

CREATE INDEX "IX_TestRuns_AgentId" ON "TestRuns" ("AgentId");

CREATE INDEX "IX_TestRuns_CreatedAt" ON "TestRuns" ("CreatedAt");

CREATE INDEX "IX_TestRuns_Status" ON "TestRuns" ("Status");

CREATE INDEX "IX_TestRuns_TestSuiteId" ON "TestRuns" ("TestSuiteId");

CREATE UNIQUE INDEX "IX_TestSuites_Name" ON "TestSuites" ("Name");

CREATE INDEX "IX_VisualComparisons_ActualArtifactId" ON "VisualComparisons" ("ActualArtifactId");

CREATE INDEX "IX_VisualComparisons_BaselineArtifactId" ON "VisualComparisons" ("BaselineArtifactId");

CREATE INDEX "IX_VisualComparisons_HeatmapArtifactId" ON "VisualComparisons" ("HeatmapArtifactId");

CREATE INDEX "IX_VisualComparisons_TestRunId" ON "VisualComparisons" ("TestRunId");

INSERT INTO "__EFMigrationsHistory" ("MigrationId", "ProductVersion")
VALUES ('20261226173639_InitialCreate', '10.0.16');

COMMIT;


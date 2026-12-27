# RenderCore

A 3D rendering engine in C++20 together with a platform that tests it automatically. The platform
starts the engine with a chosen scene and graphics API, takes a screenshot, measures CPU and GPU
times, compares everything with approved results and shows the outcome in a web dashboard.

New here? Read [How RenderCore works](docs/HOW_IT_WORKS.md) first.

![Test details with the expected image, the actual image and a heatmap](docs/images/dashboard-test-details.png)

## What it can do

- **Engine:** OpenGL and DirectX 11 behind one interface, physically based materials, textures and
  normal maps, directional, point and spot lights, scene graph, OBJ and glTF models, frustum
  culling, HDR rendering with tone mapping
- **Tests:** functional graphics checks, visual regression with MAE, changed pixels and SSIM,
  performance regression, stress tests with up to 10,000 objects
- **Platform:** ASP.NET Core backend with a job queue in PostgreSQL, a C# agent that runs the engine
  and survives crashes and timeouts, a React dashboard
- **Performance lab:** experiments about cache locality, memory layout, AVX2, GPU compute and draw calls

## Architecture

```mermaid
flowchart LR
    Dashboard["Dashboard<br/>React, TypeScript"] -- REST --> Backend["Backend<br/>ASP.NET Core"]
    Backend --> Database[(PostgreSQL)]
    Agent["QA agent<br/>C#"] -- "asks for jobs, sends results" --> Backend
    Agent -- "starts a process" --> Engine["Engine<br/>C++20"]
    Agent -- "starts a process" --> QA["Image and benchmark analysis<br/>Python, OpenCV"]
    Engine --> Files[("Artifacts<br/>images, logs, JSON")]
    QA --> Files
    Backend -- reads --> Files
```

| Folder | Content |
|---|---|
| [Engine](Engine) | Rendering engine, shaders, scenes, examples, performance lab, C++ tests |
| [QA](QA) | Image comparison, benchmark analysis, test suites, approved baselines |
| [Agent](Agent) | Program on the test machine that starts the engine |
| [Backend](Backend) | REST API, job queue, database |
| [Frontend](Frontend) | Dashboard |
| [Infrastructure](Infrastructure) | Build, start and test scripts, database schema |
| [docs](docs) | Documentation |

## Rendering pipeline

Scene file → update transforms → cull and sort objects → vertex shader → rasterization →
physically based pixel shader into an HDR image → tone mapping → window or screenshot.
The details are in [rendering-pipeline.md](docs/rendering-pipeline.md).

| Physically based materials | Lights |
|---|---|
| ![Spheres with different roughness and metallic values](QA/Baselines/OpenGL/PBRScene_1280x720.png) | ![Scene with colored lights](QA/Baselines/OpenGL/LightingScene_1280x720.png) |
| **Model loading** | **Stress scene** |
| ![Loaded chess pawn models](QA/Baselines/DirectX11/ModelScene_1280x720.png) | ![Grid of textured cubes](QA/Baselines/DirectX11/StressScene_1280x720.png) |

## Supported systems

| System | OpenGL 4.3 | DirectX 11 | DirectX 12 |
|---|---|---|---|
| Windows 10/11 | Yes | Yes | Planned, see [its README](Engine/backends/DirectX12/README.md) |
| Linux (X11) | Yes, but only compiled and unit tested so far | – | – |

## Getting started

### Requirements

- A GPU with a driver for OpenGL 4.3 (or DirectX 11 on Windows)
- Windows: Visual Studio 2022 (17.4 or newer) or 2026 with "Desktop development with C++"
- Linux: `sudo apt install cmake g++ xorg-dev libgl1-mesa-dev python3-venv curl`
- .NET 10 SDK, Node.js 24.15 or newer, Python 3.10 or newer
- Docker for the database, or your own PostgreSQL server

[DEPENDENCIES.md](docs/DEPENDENCIES.md) lists all tools and the libraries of every project.
[BUILD.md](docs/BUILD.md) explains how to build each project and what to do about common errors.

### Only the engine

```powershell
# Windows
./Infrastructure/scripts/build-engine.ps1
./Engine/builds/1.0.0/RenderCore.exe --scene PBRScene --api DirectX11
```

```bash
# Linux
bash Infrastructure/scripts/build-engine.sh
./Engine/builds/1.0.0/RenderCore --scene PBRScene
```

Move with WASD and Q/E, look around while holding the right mouse button, F12 saves a screenshot and
Esc quits. `--help` lists all options.

### The complete platform

```powershell
./Infrastructure/scripts/build-engine.ps1
./Infrastructure/scripts/start.ps1        # start.sh on Linux
```

Then open <http://localhost:5173>. The first start creates a file named `.env` with random passwords.

If PostgreSQL runs without Docker, copy `.env.example` to `.env`, enter the port and password of a
user named `rendercore` that may create databases, and add `-SkipDatabase` (Linux: `--skip-database`).

### First test

1. Open **New test**, choose *Basic Rendering Regression* and tick **Save the results as the new baseline**.
   Frame times depend on the computer, so every machine needs its own performance baseline.
2. Run the same test again without the tick. It is now compared with the baseline.
3. Change something, for example in `Engine/shaders/OpenGL/basic.frag`. Build it as a new version with
   `build-engine.ps1 -Version 1.1.0`, restart the agent and test version 1.1.0.
4. Open **Benchmarks** to compare both versions.

### Automated tests

```powershell
./Infrastructure/scripts/run-tests.ps1       # everything; -SkipGraphics without a GPU
./Infrastructure/scripts/check-images.ps1    # all scenes and APIs against the baseline images
```

## Quality checks

Every suite is a JSON file in [QA/TestSuites](QA/TestSuites). The limits are part of the suite:

| Check | Fails if |
|---|---|
| Functional | one of ten checks fails, such as loading a shader, drawing a cube or releasing all GPU memory |
| Visual | more than 1% of the pixels changed, MAE is above 2 or SSIM is below 0.95 |
| Performance | the median frame time is more than 10% above the baseline |
| Stress | the average frame time is above 100 ms, or the engine crashes |

[QA/Reports](QA/Reports/example-regression/README.md) has an example of a detected regression. More in
[qa-architecture.md](docs/qa-architecture.md) and [benchmark-methodology.md](docs/benchmark-methodology.md).

## Performance

Two engine versions in the dashboard. Version 1.1.0 has a shader that was made slower on purpose:

![Benchmark comparison of two engine versions](docs/images/dashboard-benchmarks.png)

The number of objects against the frame time, from the stress test:

![Stress test with 10 to 10,000 objects](docs/images/dashboard-stress-test.png)

Results of the performance lab (Core i9-12900H, RTX A1000 Laptop):

| Experiment | Slow | Fast | Factor |
|---|---|---|---|
| Read 64 MB: random or sequential | 141.5 ms | 6.3 ms | 22 |
| 2M particles: array of structures or structure of arrays | 5.40 ms | 0.46 ms | 12 |
| Matrix 1024×1024: basic or cache-blocked | 2883 ms | 394 ms | 7 |
| Dot product: scalar or AVX2 | 48.7 ms | 5.2 ms | 9 |
| Matrix 1024×1024: CPU cache-blocked or GPU | 375 ms | 11.5 ms | 32 |

## Limits

- The engine has no shadows, and DirectX 12 is not implemented.
- The dashboard has no login. The programs only listen on this computer; do not open them to a network as they are.
- The agent and the backend share the artifact folder, so they need the same computer or a network drive.

## Documentation

| Document | Content |
|---|---|
| [How RenderCore works](docs/HOW_IT_WORKS.md) | The whole project explained step by step |
| [Architecture](docs/architecture.md) | Components, responsibilities and decisions |
| [Rendering pipeline](docs/rendering-pipeline.md) | From the scene file to the pixel |
| [Graphics abstraction](docs/graphics-abstraction.md) | How OpenGL and DirectX 11 fit behind one interface |
| [QA architecture](docs/qa-architecture.md) | How the tests decide between passed and failed |
| [Benchmark methodology](docs/benchmark-methodology.md) | How times are measured and what they mean |
| [API contracts](docs/api-contracts.md) | REST API and file formats |
| [Database schema](docs/database-schema.md) | Tables and relationships |
| [Interview questions](docs/interview_questions.md) | Questions and answers about the project for students |
| [Building](docs/BUILD.md) | How to compile each project, step by step |
| [Dependencies](docs/DEPENDENCIES.md) | Tools and libraries needed to compile each project |

License: [MIT](LICENSE)

# DirectX 12 (not implemented)

DirectX 12 is a later milestone. Asking the engine for it (`--api DirectX12`) stops with a
clear error message instead of silently using another API.

What a DirectX 12 implementation of `IRenderer` would need on top of the DirectX 11 one:

- a command queue, one command allocator per frame in flight, and a command list
- a fence, so the CPU knows when the GPU has finished with a frame's resources
- resource barriers, e.g. render target -> shader resource between the two passes
- descriptor heaps, a root signature and pipeline state objects
- a timestamp query heap that is resolved into a readback buffer for the GPU timings

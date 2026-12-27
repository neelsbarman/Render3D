# RenderCore Performance Lab: small CPU and GPU experiments.

rendercore_add_program(RenderCorePerfLab
    main.cpp
    MemoryExperiments.cpp
    MatrixExperiments.cpp
    SimdExperiments.cpp
    SimdAvx2.cpp
    GpuExperiments.cpp
    ../src/PreferDedicatedGpu.cpp
)
target_link_libraries(RenderCorePerfLab PRIVATE glad)

# Only this file may use AVX2 instructions. The program checks the CPU before calling it.
if(MSVC)
    set_source_files_properties(SimdAvx2.cpp PROPERTIES COMPILE_OPTIONS "/arch:AVX2")
else()
    set_source_files_properties(SimdAvx2.cpp PROPERTIES COMPILE_OPTIONS "-mavx2;-mfma")
endif()

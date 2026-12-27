cmake_minimum_required(VERSION 3.24)

set(RENDERCORE_VERSION "1.0.0" CACHE STRING "Engine version reported in test results")
project(RenderCore LANGUAGES C CXX)

option(RENDERCORE_BUILD_TESTS "Build the GoogleTest suites" ON)
option(RENDERCORE_BUILD_EXAMPLES "Build the example programs" ON)
option(RENDERCORE_BUILD_PERFLAB "Build the CPU/GPU performance lab" ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Every program goes in one folder, next to the shaders, scenes and assets it needs.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

include(cmake/Dependencies.cmake)

# ---------------------------------------------------------------- engine library

add_library(RenderCoreEngine STATIC
    src/Core/Application.cpp
    src/Core/Config.cpp
    src/Core/Logger.cpp
    src/Window/Input.cpp
    src/Window/Window.cpp
    src/Renderer/GraphicsApi.cpp
    src/Renderer/RendererFactory.cpp
    src/Renderer/ResourceTracker.cpp
    src/Renderer/SceneRenderer.cpp
    src/Renderer/OpenGL/OpenGLBuffer.cpp
    src/Renderer/OpenGL/OpenGLFramebuffer.cpp
    src/Renderer/OpenGL/OpenGLRenderer.cpp
    src/Renderer/OpenGL/OpenGLShader.cpp
    src/Renderer/OpenGL/OpenGLTexture.cpp
    src/Scene/Camera.cpp
    src/Scene/CameraController.cpp
    src/Scene/Entity.cpp
    src/Scene/Frustum.cpp
    src/Scene/Light.cpp
    src/Scene/Scene.cpp
    src/Scene/SceneLoader.cpp
    src/Scene/Transform.cpp
    src/Assets/AssetManager.cpp
    src/Assets/Image.cpp
    src/Assets/MeshFactory.cpp
    src/Assets/ModelLoader.cpp
    src/Profiling/Metrics.cpp
    src/Profiling/Profiler.cpp
    src/Testing/CaptureManager.cpp
    src/Testing/FunctionalTests.cpp
    src/Testing/ResultWriter.cpp
    src/Testing/TestMode.cpp
)

target_include_directories(RenderCoreEngine PUBLIC include PRIVATE src)
target_compile_definitions(RenderCoreEngine PUBLIC RENDERCORE_VERSION="${RENDERCORE_VERSION}")
target_link_libraries(RenderCoreEngine
    PUBLIC glm::glm glfw nlohmann_json::nlohmann_json
    PRIVATE glad stb assimp::assimp)

if(WIN32)
    target_sources(RenderCoreEngine PRIVATE
        backends/DirectX11/DirectX11Renderer.cpp
        backends/DirectX11/DirectX11Resources.cpp
    )
    target_include_directories(RenderCoreEngine PRIVATE backends)
    target_compile_definitions(RenderCoreEngine PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(RenderCoreEngine PRIVATE d3d11 dxgi d3dcompiler dxguid)
endif()

function(rendercore_enable_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /MP)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra)
    endif()
endfunction()

rendercore_enable_warnings(RenderCoreEngine)

# Copy the runtime files next to the executables so a build folder is self-contained.
add_custom_target(CopyRuntimeFiles ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/shaders $<TARGET_FILE_DIR:RenderCore>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/scenes $<TARGET_FILE_DIR:RenderCore>/scenes
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:RenderCore>/assets
    COMMENT "Copying shaders, scenes and assets"
)

# ------------------------------------------------------------------- executables

function(rendercore_add_program target)
    add_executable(${target} ${ARGN})
    target_link_libraries(${target} PRIVATE RenderCoreEngine)
    rendercore_enable_warnings(${target})
    if(NOT target STREQUAL "RenderCore")
        add_dependencies(${target} CopyRuntimeFiles)
    endif()
endfunction()

rendercore_add_program(RenderCore src/main.cpp src/PreferDedicatedGpu.cpp)

if(RENDERCORE_BUILD_EXAMPLES)
    rendercore_add_program(ExampleTriangle examples/Triangle/main.cpp src/PreferDedicatedGpu.cpp)
    rendercore_add_program(ExampleTexturedCube examples/TexturedCube/main.cpp src/PreferDedicatedGpu.cpp)
    rendercore_add_program(ExamplePBRScene examples/PBRScene/main.cpp src/PreferDedicatedGpu.cpp)
endif()

if(RENDERCORE_BUILD_PERFLAB)
    add_subdirectory(perflab)
endif()

if(RENDERCORE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# `cmake --install` produces the versioned build folder used by the QA agent.
install(TARGETS RenderCore RUNTIME DESTINATION .)
install(DIRECTORY shaders scenes assets DESTINATION .)

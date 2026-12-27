include(GoogleTest)

function(rendercore_add_test target)
    rendercore_add_program(${target} ${ARGN})
    target_link_libraries(${target} PRIVATE GTest::gtest_main)
    target_include_directories(${target} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
endfunction()

# Unit tests: pure CPU code, run anywhere.
rendercore_add_test(RenderCoreUnitTests
    unit/CameraTests.cpp
    unit/ConfigTests.cpp
    unit/MeshFactoryTests.cpp
    unit/MetricsTests.cpp
    unit/SceneTests.cpp
    unit/SceneRendererTests.cpp
)
gtest_discover_tests(RenderCoreUnitTests DISCOVERY_MODE PRE_TEST PROPERTIES LABELS unit)

# Integration tests: read the real scenes and models, but use a fake renderer.
rendercore_add_test(RenderCoreIntegrationTests
    integration/AssetTests.cpp
    integration/SceneLoaderTests.cpp
)
gtest_discover_tests(RenderCoreIntegrationTests DISCOVERY_MODE PRE_TEST PROPERTIES LABELS integration)

# Graphics tests: need a GPU, a driver and a display.
rendercore_add_test(RenderCoreGraphicsTests
    graphics/RendererTests.cpp
    graphics/TestModeTests.cpp
    ../src/PreferDedicatedGpu.cpp
)
gtest_discover_tests(RenderCoreGraphicsTests DISCOVERY_MODE PRE_TEST PROPERTIES LABELS graphics)

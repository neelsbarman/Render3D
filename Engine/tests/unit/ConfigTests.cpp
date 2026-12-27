#include "RenderCore/Core/Config.h"

#include <gtest/gtest.h>

using namespace RenderCore;

TEST(ConfigTests, UsesDefaultsWithoutArguments) {
    const Config config = ParseCommandLine({});

    EXPECT_EQ(config.api, GraphicsApi::OpenGL);
    EXPECT_EQ(config.scene, "CubeScene");
    EXPECT_EQ(config.width, 1280);
    EXPECT_EQ(config.height, 720);
    EXPECT_FALSE(config.testMode);
}

TEST(ConfigTests, ReadsAllTestOptions) {
    const Config config = ParseCommandLine({"--api", "DirectX11", "--scene", "PBRScene", "--test-mode", "--capture",
                                            "--benchmark", "--resolution", "1920x1080", "--frames", "300",
                                            "--warmup", "10", "--objects", "50", "--output", "out"});

    EXPECT_EQ(config.api, GraphicsApi::DirectX11);
    EXPECT_EQ(config.scene, "PBRScene");
    EXPECT_TRUE(config.testMode);
    EXPECT_TRUE(config.capture);
    EXPECT_TRUE(config.benchmark);
    EXPECT_EQ(config.width, 1920);
    EXPECT_EQ(config.height, 1080);
    EXPECT_EQ(config.benchmarkFrames, 300);
    EXPECT_EQ(config.warmupFrames, 10);
    EXPECT_EQ(config.objectCount, 50);
    EXPECT_EQ(config.outputDirectory, "out");
}

class InvalidArgumentTests : public testing::TestWithParam<std::vector<std::string>> {};

TEST_P(InvalidArgumentTests, IsRejected) {
    EXPECT_THROW(ParseCommandLine(GetParam()), std::invalid_argument);
}

INSTANTIATE_TEST_SUITE_P(ConfigTests, InvalidArgumentTests, testing::Values(
    std::vector<std::string>{"--unknown"},
    std::vector<std::string>{"--api"},
    std::vector<std::string>{"--api", "Vulkan"},
    std::vector<std::string>{"--api", "DirectX12"},
    std::vector<std::string>{"--resolution", "1920"},
    std::vector<std::string>{"--resolution", "0x1080"},
    std::vector<std::string>{"--resolution", "1920x1080p"},
    std::vector<std::string>{"--frames", "-5"},
    std::vector<std::string>{"--frames", "many"},
    std::vector<std::string>{"--benchmark"},
    std::vector<std::string>{"--test-mode", "--output", "out"},
    std::vector<std::string>{"--test-mode", "--benchmark"}));

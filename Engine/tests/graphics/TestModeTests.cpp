#include "RenderCore/Testing/TestMode.h"

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include <fstream>

using namespace RenderCore;

class TestModeTests : public testing::Test {
protected:
    void SetUp() override {
        m_config.resourceDirectory = GetExecutableDirectory();
        m_config.testMode = true;
        m_config.width = 320;
        m_config.height = 180;
        m_config.outputDirectory = std::filesystem::temp_directory_path() / "rendercore-testmode";
        std::filesystem::remove_all(m_config.outputDirectory);

        Config probe = m_config;
        probe.probe = true;
        if (TestMode(probe).Run() != 0) {
            GTEST_SKIP() << "OpenGL is not available";
        }
    }

    void TearDown() override { std::filesystem::remove_all(m_config.outputDirectory); }

    nlohmann::json ReadJson(const std::string& fileName) {
        std::ifstream file(m_config.outputDirectory / fileName);
        return nlohmann::json::parse(file);
    }

    Config m_config;
};

TEST_F(TestModeTests, WritesAllResultFiles) {
    m_config.capture = true;
    m_config.benchmark = true;
    m_config.warmupFrames = 5;
    m_config.benchmarkFrames = 20;

    EXPECT_EQ(TestMode(m_config).Run(), 0);

    EXPECT_TRUE(std::filesystem::exists(m_config.outputDirectory / "actual.png"));
    EXPECT_TRUE(std::filesystem::exists(m_config.outputDirectory / "engine.log"));
    EXPECT_EQ(ReadJson("result.json")["status"], "Completed");
    EXPECT_FALSE(ReadJson("environment.json")["gpuName"].get<std::string>().empty());

    const nlohmann::json metrics = ReadJson("metrics.json");
    EXPECT_EQ(metrics["frameCount"], 20);
    EXPECT_EQ(metrics["samples"]["frameTimeMs"].size(), 20u);
    EXPECT_EQ(metrics["objectCount"], 2);
    EXPECT_EQ(metrics["drawCalls"], 3); // floor, crate and tone mapping
    EXPECT_GT(metrics["memoryBytes"], 0);
}

TEST_F(TestModeTests, ReportsFailuresInTheResultFile) {
    m_config.capture = true;
    m_config.scene = "MissingScene";

    EXPECT_EQ(TestMode(m_config).Run(), 1);

    const nlohmann::json result = ReadJson("result.json");
    EXPECT_EQ(result["status"], "Failed");
    EXPECT_NE(result["errorMessage"].get<std::string>().find("MissingScene"), std::string::npos);
}

TEST_F(TestModeTests, FunctionalChecksPass) {
    m_config.functionalTests = true;

    EXPECT_EQ(TestMode(m_config).Run(), 0);

    const nlohmann::json tests = ReadJson("functional.json")["tests"];
    EXPECT_EQ(tests.size(), 10u);
    for (const auto& test : tests) {
        EXPECT_EQ(test["status"], "Passed") << test.dump();
    }
}

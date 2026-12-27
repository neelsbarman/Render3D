#include "FakeRenderer.h"
#include "RenderCore/Assets/AssetManager.h"
#include "RenderCore/Core/Config.h"
#include "RenderCore/Scene/SceneLoader.h"

#include <gtest/gtest.h>

#include <fstream>

using namespace RenderCore;

class SceneLoaderTests : public testing::Test {
protected:
    std::unique_ptr<Scene> LoadText(const std::string& text) {
        const std::filesystem::path path = std::filesystem::temp_directory_path() / "rendercore-scene-test.json";
        std::ofstream(path) << text;
        return LoadScene(path, m_assets);
    }

    std::filesystem::path m_sceneDirectory = GetExecutableDirectory() / "scenes";
    FakeRenderer m_renderer;
    AssetManager m_assets{m_renderer, GetExecutableDirectory()};
};

TEST_F(SceneLoaderTests, LoadsEverySceneInTheProject) {
    int sceneCount = 0;
    for (const auto& file : std::filesystem::directory_iterator(m_sceneDirectory)) {
        const auto scene = LoadScene(file.path(), m_assets);
        EXPECT_GT(scene->GetObjectCount(), 0) << file.path();
        EXPECT_FALSE(scene->GetLights().empty()) << file.path();
        ++sceneCount;
    }
    EXPECT_GE(sceneCount, 5);
}

TEST_F(SceneLoaderTests, FindsScenesWithAndWithoutUnderscore) {
    EXPECT_EQ(FindSceneFile(m_sceneDirectory, "PBRScene"), FindSceneFile(m_sceneDirectory, "PBR_Scene"));
    EXPECT_THROW(FindSceneFile(m_sceneDirectory, "MissingScene"), std::runtime_error);
    EXPECT_THROW(FindSceneFile(m_sceneDirectory, "../scenes/PBRScene"), std::runtime_error);
}

TEST_F(SceneLoaderTests, ObjectCountOverridesTheGridSize) {
    const std::filesystem::path stressScene = FindSceneFile(m_sceneDirectory, "StressScene");
    EXPECT_EQ(LoadScene(stressScene, m_assets, 10)->GetObjectCount(), 10);
    EXPECT_EQ(LoadScene(stressScene, m_assets, 1234)->GetObjectCount(), 1234);
    EXPECT_THROW(LoadScene(FindSceneFile(m_sceneDirectory, "CubeScene"), m_assets, 10), std::runtime_error);
}

TEST_F(SceneLoaderTests, ReportsMistakesInTheFile) {
    EXPECT_THROW(LoadText("{ not json"), std::runtime_error);
    EXPECT_THROW(LoadText("{}"), std::runtime_error) << "no camera";
    EXPECT_THROW(LoadText(R"({"camera":{},"lights":[{"type":"laser"}]})"), std::runtime_error);
    EXPECT_THROW(LoadText(R"({"camera":{"position":[1,2]}})"), std::runtime_error);
    EXPECT_THROW(LoadText(R"({"camera":{},"entities":[{"mesh":"cube","material":"none"}]})"), std::runtime_error);
}

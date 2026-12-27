#include "FakeRenderer.h"
#include "RenderCore/Assets/AssetManager.h"
#include "RenderCore/Assets/ModelLoader.h"
#include "RenderCore/Core/Config.h"

#include <gtest/gtest.h>

#include <fstream>

using namespace RenderCore;

namespace {

std::filesystem::path AssetDirectory() {
    return GetExecutableDirectory() / "assets";
}

} // namespace

TEST(ModelLoaderTests, LoadsAllPartsOfTheModel) {
    const std::vector<ModelPart> parts = LoadModelFile(AssetDirectory() / "models" / "pawn.obj");

    ASSERT_EQ(parts.size(), 3u); // body, collar and head
    bool hasMetalPart = false;
    for (const ModelPart& part : parts) {
        EXPECT_FALSE(part.mesh.vertices.empty());
        EXPECT_FALSE(part.mesh.indices.empty());
        EXPECT_EQ(part.mesh.indices.size() % 3, 0u);
        EXPECT_NEAR(glm::length(part.mesh.vertices.front().normal), 1.0f, 1e-3f);
        hasMetalPart |= part.material.metallic > 0.5f;
    }
    EXPECT_TRUE(hasMetalPart) << "the PBR values of the .mtl file were not read";
}

TEST(ModelLoaderTests, ReportsMissingFiles) {
    EXPECT_THROW(LoadModelFile(AssetDirectory() / "models" / "missing.obj"), std::runtime_error);
}

TEST(ImageTests, SavedImageCanBeLoadedAgain) {
    const Image original{2, 2, {255, 0, 0, 255, 0, 255, 0, 255, 0, 0, 255, 255, 10, 20, 30, 40}};
    const std::filesystem::path path = std::filesystem::temp_directory_path() / "rendercore-image-test.png";

    SavePng(original, path);
    const Image loaded = LoadImageFile(path);
    std::filesystem::remove(path);

    EXPECT_EQ(loaded.width, 2);
    EXPECT_EQ(loaded.height, 2);
    EXPECT_EQ(loaded.pixels, original.pixels);
}

TEST(ImageTests, ReportsMissingFiles) {
    EXPECT_THROW(LoadImageFile("missing.png"), std::runtime_error);
}

TEST(AssetManagerTests, LoadsEveryAssetOnlyOnce) {
    FakeRenderer renderer;
    AssetManager assets(renderer, GetExecutableDirectory());

    EXPECT_EQ(assets.GetTexture("crate_albedo.png", TextureUsage::Color),
              assets.GetTexture("crate_albedo.png", TextureUsage::Color));
    EXPECT_EQ(renderer.texturesCreated, 1);
    EXPECT_EQ(assets.GetShader("basic"), assets.GetShader("basic"));
    EXPECT_EQ(renderer.shadersCreated, 1);
    EXPECT_EQ(assets.GetPrimitive("cube"), assets.GetPrimitive("cube"));
    EXPECT_THROW(assets.GetPrimitive("teapot"), std::runtime_error);
}

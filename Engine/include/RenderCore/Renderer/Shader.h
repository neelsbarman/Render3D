#pragma once

#include <filesystem>
#include <string>

namespace RenderCore {

// Each API loads its own source files for the same shader name:
//   OpenGL:     <directory>/OpenGL/<name>.vert and <name>.frag
//   DirectX 11: <directory>/DirectX/<name>.hlsl
struct ShaderConfig {
    std::filesystem::path directory;
    std::string name;
};

class Shader {
public:
    virtual ~Shader() = default;
    virtual const std::string& GetName() const = 0;
};

} // namespace RenderCore

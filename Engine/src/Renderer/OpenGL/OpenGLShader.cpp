#include "Renderer/OpenGL/OpenGLResources.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace RenderCore {

namespace {

std::string ReadTextFile(const std::filesystem::path& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Cannot open shader file: " + path.string());
    }
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

GLuint CompileStage(GLenum stage, const std::filesystem::path& path) {
    const std::string source = ReadTextFile(path);
    const char* sourcePointer = source.c_str();

    const GLuint shader = glCreateShader(stage);
    glShaderSource(shader, 1, &sourcePointer, nullptr);
    glCompileShader(shader);

    GLint succeeded = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &succeeded);
    if (!succeeded) {
        char message[1024] = {};
        glGetShaderInfoLog(shader, sizeof(message), nullptr, message);
        glDeleteShader(shader);
        throw std::runtime_error("Failed to compile " + path.filename().string() + ": " + message);
    }
    return shader;
}

} // namespace

OpenGLShader::OpenGLShader(ResourceTracker& tracker, const ShaderConfig& config)
    : m_tracked(tracker, ResourceType::Shader, 0), m_name(config.name) {
    const std::filesystem::path directory = config.directory / "OpenGL";

    const GLuint vertexShader = CompileStage(GL_VERTEX_SHADER, directory / (config.name + ".vert"));
    GLuint fragmentShader = 0;
    try {
        fragmentShader = CompileStage(GL_FRAGMENT_SHADER, directory / (config.name + ".frag"));
    } catch (...) {
        glDeleteShader(vertexShader);
        throw;
    }

    m_program = glCreateProgram();
    glAttachShader(m_program, vertexShader);
    glAttachShader(m_program, fragmentShader);
    glLinkProgram(m_program);

    // The linked program keeps its own copy.
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    GLint succeeded = GL_FALSE;
    glGetProgramiv(m_program, GL_LINK_STATUS, &succeeded);
    if (!succeeded) {
        char message[1024] = {};
        glGetProgramInfoLog(m_program, sizeof(message), nullptr, message);
        glDeleteProgram(m_program);
        throw std::runtime_error("Failed to link shader " + config.name + ": " + message);
    }
}

OpenGLShader::~OpenGLShader() {
    glDeleteProgram(m_program);
}

} // namespace RenderCore

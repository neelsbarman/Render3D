#include "Renderer/OpenGL/OpenGLResources.h"

#include <cstddef>

namespace RenderCore {

namespace {

void EnableAttribute(GLuint location, GLint componentCount, size_t offset) {
    glEnableVertexAttribArray(location);
    glVertexAttribPointer(location, componentCount, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void*>(offset));
}

} // namespace

OpenGLVertexBuffer::OpenGLVertexBuffer(ResourceTracker& tracker, const std::vector<Vertex>& vertices)
    : m_tracked(tracker, ResourceType::Buffer, vertices.size() * sizeof(Vertex)),
      m_vertexCount(static_cast<uint32_t>(vertices.size())) {
    glGenVertexArrays(1, &m_vertexArray);
    glBindVertexArray(m_vertexArray);

    glGenBuffers(1, &m_buffer);
    glBindBuffer(GL_ARRAY_BUFFER, m_buffer);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                 vertices.data(), GL_STATIC_DRAW);

    EnableAttribute(0, 3, offsetof(Vertex, position));
    EnableAttribute(1, 3, offsetof(Vertex, normal));
    EnableAttribute(2, 2, offsetof(Vertex, uv));
    EnableAttribute(3, 4, offsetof(Vertex, color));
}

OpenGLVertexBuffer::~OpenGLVertexBuffer() {
    glDeleteBuffers(1, &m_buffer);
    glDeleteVertexArrays(1, &m_vertexArray);
}

OpenGLIndexBuffer::OpenGLIndexBuffer(ResourceTracker& tracker, const std::vector<uint32_t>& indices)
    : m_tracked(tracker, ResourceType::Buffer, indices.size() * sizeof(uint32_t)),
      m_indexCount(static_cast<uint32_t>(indices.size())) {
    glGenBuffers(1, &m_buffer);
    // The element array binding belongs to the bound vertex array. Upload through
    // another target so we never change a mesh that happens to be bound.
    glBindBuffer(GL_COPY_WRITE_BUFFER, m_buffer);
    glBufferData(GL_COPY_WRITE_BUFFER, static_cast<GLsizeiptr>(indices.size() * sizeof(uint32_t)),
                 indices.data(), GL_STATIC_DRAW);
}

OpenGLIndexBuffer::~OpenGLIndexBuffer() {
    glDeleteBuffers(1, &m_buffer);
}

OpenGLUniformBuffer::OpenGLUniformBuffer(ResourceTracker& tracker, GLuint binding, size_t size)
    : m_tracked(tracker, ResourceType::Buffer, size), m_size(size) {
    glGenBuffers(1, &m_buffer);
    glBindBufferBase(GL_UNIFORM_BUFFER, binding, m_buffer);
    glBufferData(GL_UNIFORM_BUFFER, static_cast<GLsizeiptr>(size), nullptr, GL_DYNAMIC_DRAW);
}

OpenGLUniformBuffer::~OpenGLUniformBuffer() {
    glDeleteBuffers(1, &m_buffer);
}

void OpenGLUniformBuffer::Update(const void* data) {
    // Passing the full buffer lets the driver hand out fresh memory instead of
    // waiting for draws that still use the old contents.
    glBindBuffer(GL_UNIFORM_BUFFER, m_buffer);
    glBufferData(GL_UNIFORM_BUFFER, static_cast<GLsizeiptr>(m_size), data, GL_DYNAMIC_DRAW);
}

} // namespace RenderCore

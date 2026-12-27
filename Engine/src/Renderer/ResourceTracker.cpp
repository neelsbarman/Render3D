#include "RenderCore/Renderer/ResourceTracker.h"

#include <numeric>

namespace RenderCore {

int ResourceTracker::GetTotalCount() const {
    return std::accumulate(std::begin(m_counts), std::end(m_counts), 0);
}

std::string ResourceTracker::Describe() const {
    return std::to_string(GetCount(ResourceType::Buffer)) + " buffers, " +
           std::to_string(GetCount(ResourceType::Texture)) + " textures, " +
           std::to_string(GetCount(ResourceType::Shader)) + " shaders, " +
           std::to_string(GetCount(ResourceType::Framebuffer)) + " framebuffers, " +
           std::to_string(m_totalBytes / 1024) + " KB";
}

TrackedResource::TrackedResource(ResourceTracker& tracker, ResourceType type, uint64_t bytes)
    : m_tracker(tracker), m_type(type), m_bytes(bytes) {
    ++m_tracker.m_counts[static_cast<int>(m_type)];
    m_tracker.m_totalBytes += m_bytes;
}

TrackedResource::~TrackedResource() {
    --m_tracker.m_counts[static_cast<int>(m_type)];
    m_tracker.m_totalBytes -= m_bytes;
}

} // namespace RenderCore

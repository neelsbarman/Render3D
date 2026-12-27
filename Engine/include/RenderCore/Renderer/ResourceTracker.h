#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace RenderCore {

enum class ResourceType { Buffer, Texture, Shader, Framebuffer };

// Counts the GPU resources that are alive and estimates how much memory they use.
// The functional tests use it to detect leaks.
class ResourceTracker {
public:
    int GetCount(ResourceType type) const { return m_counts[static_cast<int>(type)]; }
    int GetTotalCount() const;
    uint64_t GetTotalBytes() const { return m_totalBytes; }
    std::string Describe() const;

private:
    friend class TrackedResource;

    static constexpr int kTypeCount = 4;
    int m_counts[kTypeCount] = {};
    uint64_t m_totalBytes = 0;
};

// Member of every GPU resource class: registers on construction, unregisters on destruction.
class TrackedResource {
public:
    TrackedResource(ResourceTracker& tracker, ResourceType type, uint64_t bytes);
    ~TrackedResource();

    TrackedResource(const TrackedResource&) = delete;
    TrackedResource& operator=(const TrackedResource&) = delete;

private:
    ResourceTracker& m_tracker;
    ResourceType m_type;
    uint64_t m_bytes;
};

} // namespace RenderCore

#pragma once

#include "prism/all_extern.hpp"
#include "prism/gpu/gpu.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

class Framework;

// Writes the traced world's depth into Minecraft's depth texture, in Minecraft's own depth convention. Minecraft's
// level passes run after the tracer for the sake of other mods' overlays (schematics, selection boxes, markers): they
// depth test against that texture, and without the traced depth in it they would draw through walls.
class McDepthWriter {
  public:
    struct Target {
        VkImage image = VK_NULL_HANDLE;
        VkFormat format = VK_FORMAT_UNDEFINED;
        // zScale, zOffset, wScale, wOffset of Minecraft's projection; see mc_depth.frag.
        float projection[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    };

    // Records the write into commandBuffer. linearDepth is the tracer's first hit depth, at any resolution; width x
    // height is the target's size. A target it cannot write (none, or another depth format) is left alone.
    void write(const std::shared_ptr<Framework> &framework,
               const std::shared_ptr<gpu::CommandBuffer> &commandBuffer,
               const std::shared_ptr<gpu::DeviceLocalImage> &linearDepth,
               const Target &target,
               uint32_t width,
               uint32_t height,
               uint32_t frameIndex);

    // Drops every resource (a rebuild, the renderer closing). What frames in flight still use retires once they end.
    void reset();

  private:
    // Some mods draw extra views at a size of their own between the main ones every few frames (Vivecraft's handheld
    // camera): the pipelines of a few sizes are kept, rather than making one again on every switch.
    struct SizedPipeline {
        uint32_t width = 0;
        uint32_t height = 0;
        std::shared_ptr<gpu::GraphicsPipeline> pipeline;
    };
    static constexpr size_t MAX_SIZES = 4;

    const std::shared_ptr<gpu::GraphicsPipeline> &pipelineFor(Framework &framework, uint32_t width, uint32_t height);

    // Oldest first.
    std::vector<SizedPipeline> sizes_;
    // One per frame slot.
    std::vector<std::shared_ptr<gpu::DescriptorTable>> tables_;
    std::shared_ptr<gpu::RenderPass> renderPass_;
};

#include "prism/render/mc_depth.hpp"

#include "prism/render/render_framework.hpp"
#include "prism/render/renderer.hpp"

#include <stdexcept>

namespace {

// The push constants of mc_depth.frag.
struct DepthConstants {
    float zScale;
    float zOffset;
    float wScale;
    float wOffset;
    uint32_t sourceWidth;
    uint32_t sourceHeight;
    uint32_t targetWidth;
    uint32_t targetHeight;
};
static_assert(sizeof(DepthConstants) == 32);

constexpr VkFormat kDepthFormat = VK_FORMAT_D32_SFLOAT;
constexpr VkPipelineStageFlags2 kDepthTests =
    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
constexpr VkAccessFlags2 kDepthAccess =
    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

std::shared_ptr<gpu::DescriptorTable> makeTable(const std::shared_ptr<gpu::Device> &device) {
    return gpu::DescriptorTableBuilder{}
        .beginDescriptorLayoutSet()
        .beginDescriptorLayoutSetBinding()
        .defineDescriptorLayoutSetBinding({
            .binding = 0, // the first hit depth
            .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
            .descriptorCount = 1,
            .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
        })
        .endDescriptorLayoutSetBinding()
        .endDescriptorLayoutSet()
        .definePushConstant({
            .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
            .offset = 0,
            .size = sizeof(DepthConstants),
        })
        .build(device);
}

// Every pixel is written, so what the texture held is not loaded. Minecraft keeps its textures in the GENERAL layout all
// their life.
std::shared_ptr<gpu::RenderPass> makeRenderPass(const std::shared_ptr<gpu::Device> &device) {
    return gpu::RenderPassBuilder{}
        .beginAttachmentDescription()
        .defineAttachmentDescription({
            .format = kDepthFormat,
            .samples = VK_SAMPLE_COUNT_1_BIT,
            .loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
            .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
            .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .initialLayout = VK_IMAGE_LAYOUT_GENERAL,
            .finalLayout = VK_IMAGE_LAYOUT_GENERAL,
        })
        .endAttachmentDescription()
        .beginAttachmentReference()
        .defineAttachmentReference({.attachment = 0, .layout = VK_IMAGE_LAYOUT_GENERAL})
        .endAttachmentReference()
        .beginSubpassDescription()
        .defineSubpassDescription({
            .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS,
            .depthStencilAttachmentIndex = 0,
        })
        .endSubpassDescription()
        .build(device);
}

// For this frame only: the texture is Minecraft's, which replaces it when the window changes size, and the next one may
// come with the same handle. Both go when the frame has ended.
std::shared_ptr<gpu::Framebuffer> makeFramebuffer(const std::shared_ptr<gpu::Device> &device,
                                                  const std::shared_ptr<gpu::RenderPass> &renderPass,
                                                  VkImage image,
                                                  uint32_t width,
                                                  uint32_t height) {
    VkImageViewCreateInfo viewInfo{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    viewInfo.image = image;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = kDepthFormat;
    viewInfo.subresourceRange = {VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1};
    VkImageView view = VK_NULL_HANDLE;
    if (vkCreateImageView(device->vkDevice(), &viewInfo, nullptr, &view) != VK_SUCCESS) {
        throw std::runtime_error("no view of Minecraft's depth texture");
    }
    gpu::retire::later([device, view] { vkDestroyImageView(device->vkDevice(), view, nullptr); });

    VkFramebufferCreateInfo info{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
    info.renderPass = renderPass->vkRenderPass();
    info.attachmentCount = 1;
    info.pAttachments = &view;
    info.width = width;
    info.height = height;
    info.layers = 1;
    VkFramebuffer framebuffer = VK_NULL_HANDLE;
    if (vkCreateFramebuffer(device->vkDevice(), &info, nullptr, &framebuffer) != VK_SUCCESS) {
        throw std::runtime_error("no framebuffer for Minecraft's depth texture");
    }
    return gpu::Framebuffer::create(device, framebuffer);
}

} // namespace

void McDepthWriter::reset() {
    sizes_.clear();
    tables_.clear();
    renderPass_ = nullptr;
}

const std::shared_ptr<gpu::GraphicsPipeline> &
McDepthWriter::pipelineFor(Framework &framework, uint32_t width, uint32_t height) {
    for (const SizedPipeline &size : sizes_) {
        if (size.width == width && size.height == height) return size.pipeline;
    }
    // The oldest size makes room; frames in flight keep what they use until they end (it retires).
    if (sizes_.size() >= MAX_SIZES) sizes_.erase(sizes_.begin());

    const auto shader = [&](const char *spirv) {
        return gpu::Shader::create(framework.device(), (Renderer::folderPath / "shaders" / spirv).string());
    };
    auto pipeline = gpu::GraphicsPipelineBuilder{}
                        .defineRenderPass(renderPass_, 0)
                        .beginShaderStage()
                        .defineShaderStage(shader("full_screen_vert.spv"), VK_SHADER_STAGE_VERTEX_BIT)
                        .defineShaderStage(shader("world/overlay/mc_depth_frag.spv"), VK_SHADER_STAGE_FRAGMENT_BIT)
                        .endShaderStage()
                        .defineVertexInputState<void>()
                        .defineViewportScissorState({
                            .viewport =
                                {
                                    .x = 0.0f,
                                    .y = 0.0f,
                                    .width = static_cast<float>(width),
                                    .height = static_cast<float>(height),
                                    .minDepth = 0.0f,
                                    .maxDepth = 1.0f,
                                },
                            .scissor = {.offset = {0, 0}, .extent = {width, height}},
                        })
                        // Without the test nothing is written either.
                        .defineDepthStencilState({
                            .depthTestEnable = VK_TRUE,
                            .depthWriteEnable = VK_TRUE,
                            .depthCompareOp = VK_COMPARE_OP_ALWAYS,
                        })
                        .definePipelineLayout(tables_[0])
                        .build(framework.device());
    return sizes_.emplace_back(SizedPipeline{width, height, std::move(pipeline)}).pipeline;
}

void McDepthWriter::write(const std::shared_ptr<Framework> &framework,
                          const std::shared_ptr<gpu::CommandBuffer> &commandBuffer,
                          const std::shared_ptr<gpu::DeviceLocalImage> &linearDepth,
                          const Target &target,
                          uint32_t width,
                          uint32_t height,
                          uint32_t frameIndex) {
    // Only the depth format Minecraft's main target uses.
    if (target.image == VK_NULL_HANDLE || target.format != kDepthFormat || linearDepth == nullptr) return;
    const uint32_t frameCount = framework->swapchain()->imageCount();
    if (frameIndex >= frameCount) return;
    const std::shared_ptr<gpu::Device> &device = framework->device();
    if (renderPass_ == nullptr) renderPass_ = makeRenderPass(device);
    while (tables_.size() < frameCount) tables_.push_back(makeTable(device));
    const std::shared_ptr<gpu::GraphicsPipeline> &pipeline = pipelineFor(*framework, width, height);
    const std::shared_ptr<gpu::DescriptorTable> &table = tables_[frameIndex];
    const auto framebuffer = makeFramebuffer(device, renderPass_, target.image, width, height);
    const VkCommandBuffer commands = commandBuffer->vkCommandBuffer();

    // After whatever wrote the hit depth, and whatever Minecraft did to its texture before.
    VkImageMemoryBarrier2 hits{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    hits.srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    hits.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT;
    hits.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
    hits.dstAccessMask = VK_ACCESS_2_SHADER_READ_BIT;
    hits.oldLayout = linearDepth->imageLayout();
    hits.newLayout = VK_IMAGE_LAYOUT_GENERAL;
    hits.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    hits.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    hits.image = linearDepth->vkImage();
    hits.subresourceRange = gpu::wholeColorSubresourceRange;
    VkMemoryBarrier2 texture{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
    texture.srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    texture.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT;
    texture.dstStageMask = kDepthTests;
    texture.dstAccessMask = kDepthAccess;
    VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dependency.memoryBarrierCount = 1;
    dependency.pMemoryBarriers = &texture;
    dependency.imageMemoryBarrierCount = 1;
    dependency.pImageMemoryBarriers = &hits;
    vkCmdPipelineBarrier2(commands, &dependency);
    // Read outside the layout tracking: its next tracked use waits on everything before it.
    linearDepth->imageLayout() = VK_IMAGE_LAYOUT_GENERAL;

    table->bindImage(linearDepth, VK_IMAGE_LAYOUT_GENERAL, 0, 0);
    const DepthConstants constants{
        .zScale = target.projection[0],
        .zOffset = target.projection[1],
        .wScale = target.projection[2],
        .wOffset = target.projection[3],
        .sourceWidth = linearDepth->width(),
        .sourceHeight = linearDepth->height(),
        .targetWidth = width,
        .targetHeight = height,
    };
    commandBuffer->beginRenderPass({
        .renderPass = renderPass_,
        .framebuffer = framebuffer,
        .renderAreaExtent = {width, height},
    });
    commandBuffer->bindDescriptorTable(table, VK_PIPELINE_BIND_POINT_GRAPHICS)->bindGraphicsPipeline(pipeline);
    vkCmdPushConstants(commands, table->vkPipelineLayout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(constants),
                       &constants);
    commandBuffer->draw(3, 1);
    commandBuffer->endRenderPass();

    // Ready for Minecraft's depth tests, and for whatever samples or copies its depth texture.
    commandBuffer->memoryBarrier(
        kDepthTests, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
        kDepthTests | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_TRANSFER_BIT,
        kDepthAccess | VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_TRANSFER_READ_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT);
}

#if defined(_MSC_VER) && !defined(_CRT_SECURE_NO_WARNINGS)
#define _CRT_SECURE_NO_WARNINGS // getenv
#endif
// Vulkan backend. Records into the host's command buffer and draws to the image it names.
#include "internal.h"
#include "shader.h"

#if defined(__EMSCRIPTEN__) // browsers have WebGL
namespace mg {
bool vulkan_init(void*, void*, void*, void*, void*, int, std::string& err) { err = "There is no Vulkan in a browser"; return false; }
void vulkan_target(void*, unsigned long long, unsigned long long, int, int, int, int) {}
unsigned vulkan_shader_hash() { return 0; }
}
#else

#include <cstddef>
#include <functional>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace mg {
namespace {

#include "vk.h"
#include "spirv.inc"

// ---- functions, found by name ------------------------------------------------------------

#define INSTANCE_FUNCTIONS(X) X(GetPhysicalDeviceMemoryProperties) X(GetPhysicalDeviceProperties) X(GetDeviceProcAddr)
#define DEVICE_FUNCTIONS(X) \
    X(CreateImage) X(DestroyImage) X(CreateImageView) X(DestroyImageView) X(CreateBuffer) X(DestroyBuffer) X(AllocateMemory) X(FreeMemory) X(BindImageMemory) X(BindBufferMemory) X(MapMemory) \
    X(GetImageMemoryRequirements) X(GetBufferMemoryRequirements) X(CreateSampler) X(DestroySampler) X(CreateDescriptorSetLayout) X(DestroyDescriptorSetLayout) X(CreateDescriptorPool) \
    X(DestroyDescriptorPool) X(AllocateDescriptorSets) X(FreeDescriptorSets) X(UpdateDescriptorSets) X(CreatePipelineLayout) X(DestroyPipelineLayout) X(CreateShaderModule) X(DestroyShaderModule) \
    X(CreateGraphicsPipelines) X(DestroyPipeline) X(CreateRenderPass) X(DestroyRenderPass) X(CreateFramebuffer) X(DestroyFramebuffer) X(DeviceWaitIdle) X(CmdPipelineBarrier) X(CmdCopyImage) \
    X(CmdResolveImage) X(CmdCopyBufferToImage) X(CmdBeginRenderPass) X(CmdEndRenderPass) X(CmdBindPipeline) X(CmdBindDescriptorSets) X(CmdBindVertexBuffers) X(CmdPushConstants) X(CmdSetViewport) \
    X(CmdSetScissor) X(CmdDraw)
struct Functions {
#define X(n) PFN_vk##n n = nullptr;
    INSTANCE_FUNCTIONS(X) DEVICE_FUNCTIONS(X)
#undef X
} vk;

#if defined(_WIN32)
void* open_library(const char* n) { return (void*)LoadLibraryA(n); }
void* find_in(void* l, const char* n) { return (void*)GetProcAddress((HMODULE)l, n); }
void close_library(void* l) { if (l) FreeLibrary((HMODULE)l); }
#else
void* open_library(const char* n) { return dlopen(n, RTLD_NOW | RTLD_LOCAL); }
void* find_in(void* l, const char* n) { return dlsym(l, n); }
void close_library(void* l) { if (l) dlclose(l); }
#endif

// ---- resources -----------------------------------------------------------------------------

struct FrameData { float view[2], time, emit; };
struct PostData { float px[2], dir[2], mode, gain; };
constexpr int BLOOM = 6;
constexpr uint32_t SETS = 128; // for each pool

struct Image { VkImage image = VK_NULL_HANDLE; VkDeviceMemory memory = VK_NULL_HANDLE; VkImageView view = VK_NULL_HANDLE; VkDescriptorSet set = VK_NULL_HANDLE; VkDescriptorPool pool = VK_NULL_HANDLE; VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED; int w = 0, h = 0; };
struct Target : Image { VkFramebuffer frame = VK_NULL_HANDLE; VkFormat f = VK_FORMAT_UNDEFINED; };
struct Texture : Image { std::vector<u8> pending; bool used = false; };
struct Surface { VkImage image; VkFramebuffer frame; VkFormat f; int samples, w, h; };
struct Chain { Target blur[3], bloom[BLOOM]; int w = 0, h = 0, used = 0; };
struct Buffer { VkBuffer buffer = VK_NULL_HANDLE; VkDeviceMemory memory = VK_NULL_HANDLE; u8* data = nullptr; size_t size = 0; };
// What one frame uses. When its turn comes again, the host has waited for the GPU to finish it.
struct Slot { std::vector<Buffer> pages; size_t at = 0; std::vector<std::function<void()>> dead; };
enum Load { KEEP, CLEAR, FORGET };
struct Pass { VkFormat f; int samples; Load load; VkRenderPass p; };
enum Blend { NONE = -1, ADD = -2, SCREEN = -3 };
struct Pipe { int kind; VkFormat f; int samples; VkPipeline p; }; // kind: 0 shapes, 1 and up the custom effects, below 0 a Blend

void* loader = nullptr;
VkPhysicalDevice gpu = VK_NULL_HANDLE;
VkDevice dev = VK_NULL_HANDLE;
VkPhysicalDeviceMemoryProperties memoryTypes;
uint32_t largest = 4096;
std::vector<Slot> slots;
size_t current = 0;
int currentFrame = -1;
VkSampler nearest = VK_NULL_HANDLE, smooth = VK_NULL_HANDLE;
VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
VkPipelineLayout mainLayout = VK_NULL_HANDLE, postLayout = VK_NULL_HANDLE;
VkShaderModule vs = VK_NULL_HANDLE, ps = VK_NULL_HANDLE, postVs = VK_NULL_HANDLE, postPs = VK_NULL_HANDLE;
std::vector<VkShaderModule> custom;
std::vector<VkDescriptorPool> pools;
std::vector<Pass> passes;
std::vector<Pipe> pipes;
Texture atlas, nothing; // nothing: a clear pixel for shapes without a picture
std::vector<Texture> textures; // texture ids are positions in here, plus one
std::vector<Chain> chains;
Target *blur = nullptr, *bloom = nullptr;
// Set by mg_vulkan_target for the next render only.
VkCommandBuffer cmd = VK_NULL_HANDLE;
Surface host{};
VkImageView hostView = VK_NULL_HANDLE;

template <class T> T info(VkStructureType t) { T v{}; v.sType = t; return v; }
void later(std::function<void()> f) { slots[current].dead.push_back(std::move(f)); }

void recycle(Slot& s) {
    for (auto& d : s.dead) d();
    s.dead.clear();
    for (size_t i = 0; i + 1 < s.pages.size(); i++) { vk.DestroyBuffer(dev, s.pages[i].buffer, nullptr); vk.FreeMemory(dev, s.pages[i].memory, nullptr); } // the last page is the largest
    if (s.pages.size() > 1) s.pages.erase(s.pages.begin(), s.pages.end() - 1);
    s.at = 0;
}
bool memory(const VkMemoryRequirements& need, VkMemoryPropertyFlags want, VkDeviceMemory& out) {
    for (uint32_t i = 0; i < memoryTypes.memoryTypeCount; i++)
        if (need.memoryTypeBits >> i & 1 && (memoryTypes.memoryTypes[i].propertyFlags & want) == want) {
            auto a = info<VkMemoryAllocateInfo>(VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO);
            a.allocationSize = need.size; a.memoryTypeIndex = i;
            if (vk.AllocateMemory(dev, &a, nullptr, &out) == VK_SUCCESS) return true;
        }
    out = VK_NULL_HANDLE;
    return false;
}
void destroy_buffer(Buffer& b) { if (b.buffer) vk.DestroyBuffer(dev, b.buffer, nullptr); if (b.memory) vk.FreeMemory(dev, b.memory, nullptr); b = Buffer(); }
Buffer make_buffer(size_t size) {
    Buffer b;
    b.size = size;
    auto c = info<VkBufferCreateInfo>(VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO);
    c.size = size; c.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    VkMemoryRequirements need;
    if (vk.CreateBuffer(dev, &c, nullptr, &b.buffer) != VK_SUCCESS) return Buffer();
    vk.GetBufferMemoryRequirements(dev, b.buffer, &need);
    if (!memory(need, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, b.memory) || vk.BindBufferMemory(dev, b.buffer, b.memory, 0) != VK_SUCCESS || vk.MapMemory(dev, b.memory, 0, VK_WHOLE_SIZE, 0, (void**)&b.data) != VK_SUCCESS) destroy_buffer(b);
    return b;
}
struct Upload { VkBuffer buffer = VK_NULL_HANDLE; u8* data = nullptr; size_t offset = 0; };
Upload upload(size_t size) {
    Slot& s = slots[current];
    s.at = (s.at + 15) & ~size_t(15);
    if (s.pages.empty() || s.at + size > s.pages.back().size) {
        Buffer b = make_buffer(std::max(size + size / 2, s.pages.empty() ? size_t(1) << 18 : s.pages.back().size * 2));
        if (!b.buffer) return {};
        s.pages.push_back(b);
        s.at = 0;
    }
    Upload u{s.pages.back().buffer, s.pages.back().data + s.at, s.at};
    s.at += size;
    return u;
}
bool make_set(Image& t, VkImageView view, VkSampler sampler) {
    auto a = info<VkDescriptorSetAllocateInfo>(VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO);
    a.descriptorSetCount = 1; a.pSetLayouts = &setLayout;
    for (size_t i = pools.size(); i-- > 0 && !t.set;) {
        a.descriptorPool = t.pool = pools[i];
        if (vk.AllocateDescriptorSets(dev, &a, &t.set) != VK_SUCCESS) t.set = VK_NULL_HANDLE;
    }
    if (!t.set) {
        const VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, SETS};
        auto p = info<VkDescriptorPoolCreateInfo>(VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO);
        p.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT; p.maxSets = SETS; p.poolSizeCount = 1; p.pPoolSizes = &size;
        VkDescriptorPool pool = VK_NULL_HANDLE;
        if (vk.CreateDescriptorPool(dev, &p, nullptr, &pool) != VK_SUCCESS) return false;
        pools.push_back(pool);
        a.descriptorPool = t.pool = pool;
        if (vk.AllocateDescriptorSets(dev, &a, &t.set) != VK_SUCCESS) { t.set = VK_NULL_HANDLE; return false; }
    }
    const VkDescriptorImageInfo i{sampler, view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    auto w = info<VkWriteDescriptorSet>(VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET);
    w.dstSet = t.set; w.descriptorCount = 1; w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &i;
    vk.UpdateDescriptorSets(dev, 1, &w, 0, nullptr);
    return true;
}
void destroy_image(const Image& t) {
    if (t.set) vk.FreeDescriptorSets(dev, t.pool, 1, &t.set);
    if (t.image && t.view) vk.DestroyImageView(dev, t.view, nullptr); // without an image, the view belongs to the host
    if (t.image) vk.DestroyImage(dev, t.image, nullptr);
    if (t.memory) vk.FreeMemory(dev, t.memory, nullptr);
}
bool make_image(Image& t, int w, int h, VkFormat f, VkImageUsageFlags usage, VkSampler sampler) {
    auto c = info<VkImageCreateInfo>(VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO);
    c.imageType = VK_IMAGE_TYPE_2D; c.format = f; c.extent = {(uint32_t)w, (uint32_t)h, 1}; c.mipLevels = c.arrayLayers = 1; c.samples = VK_SAMPLE_COUNT_1_BIT; c.tiling = VK_IMAGE_TILING_OPTIMAL; c.usage = usage | VK_IMAGE_USAGE_SAMPLED_BIT;
    auto v = info<VkImageViewCreateInfo>(VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO);
    v.viewType = VK_IMAGE_VIEW_TYPE_2D; v.format = f; v.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    VkMemoryRequirements need;
    bool ok = vk.CreateImage(dev, &c, nullptr, &t.image) == VK_SUCCESS;
    if (ok) {
        vk.GetImageMemoryRequirements(dev, t.image, &need);
        v.image = t.image;
        ok = memory(need, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, t.memory) && vk.BindImageMemory(dev, t.image, t.memory, 0) == VK_SUCCESS && vk.CreateImageView(dev, &v, nullptr, &t.view) == VK_SUCCESS && make_set(t, t.view, sampler);
    }
    if (!ok) { destroy_image(t); t = Image(); return false; }
    t.w = w; t.h = h; t.layout = VK_IMAGE_LAYOUT_UNDEFINED;
    return true;
}

void barrier(VkImage image, VkImageLayout from, VkImageLayout to) {
    struct Use { VkPipelineStageFlags stage; VkAccessFlags access; };
    auto use = [](VkImageLayout l) -> Use {
        switch (l) {
        case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL: return {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT};
        case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL: return {VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_READ_BIT};
        case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL: return {VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT};
        case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL: return {VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_ACCESS_SHADER_READ_BIT};
        default: return {VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, 0};
        }
    };
    const Use a = use(from), b = use(to);
    auto m = info<VkImageMemoryBarrier>(VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER);
    m.srcAccessMask = a.access; m.dstAccessMask = b.access; m.oldLayout = from; m.newLayout = to; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    m.image = image; m.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    vk.CmdPipelineBarrier(cmd, a.stage, b.stage, 0, 0, nullptr, 0, nullptr, 1, &m);
}
void to(Image& t, VkImageLayout l) { if (t.layout != l) barrier(t.image, t.layout, l); t.layout = l; }
void copy_rows(Image& t, const Upload& u, int y, int rows) {
    VkBufferImageCopy c{};
    c.bufferOffset = u.offset; c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; c.imageOffset = {0, y, 0}; c.imageExtent = {(uint32_t)t.w, (uint32_t)rows, 1};
    to(t, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    vk.CmdCopyBufferToImage(cmd, u.buffer, t.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
    to(t, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}
void send(Texture& t) {
    if (t.pending.empty()) return;
    const Upload u = upload(t.pending.size());
    if (!u.buffer) return;
    memcpy(u.data, t.pending.data(), t.pending.size());
    copy_rows(t, u, 0, t.h);
    std::vector<u8>().swap(t.pending);
}

VkRenderPass pass(VkFormat f, int samples, Load load) {
    for (auto& p : passes) if (p.f == f && p.samples == samples && p.load == load) return p.p;
    VkAttachmentDescription a{};
    a.format = f; a.samples = (VkSampleCountFlagBits)samples; a.storeOp = VK_ATTACHMENT_STORE_OP_STORE; a.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; a.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    a.loadOp = load == KEEP ? VK_ATTACHMENT_LOAD_OP_LOAD : load == CLEAR ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    a.initialLayout = a.finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    const VkAttachmentReference r{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkSubpassDescription s{};
    s.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS; s.colorAttachmentCount = 1; s.pColorAttachments = &r;
    const VkAccessFlags all = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    const VkSubpassDependency d[] = {{VK_SUBPASS_EXTERNAL, 0, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, all, all, 0}, {0, VK_SUBPASS_EXTERNAL, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, all, all, 0}};
    auto c = info<VkRenderPassCreateInfo>(VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO);
    c.attachmentCount = 1; c.pAttachments = &a; c.subpassCount = 1; c.pSubpasses = &s; c.dependencyCount = 2; c.pDependencies = d;
    VkRenderPass p = VK_NULL_HANDLE;
    if (vk.CreateRenderPass(dev, &c, nullptr, &p) != VK_SUCCESS) return VK_NULL_HANDLE;
    passes.push_back({f, samples, load, p});
    return p;
}
VkFramebuffer framebuffer(VkImageView view, VkFormat f, int samples, int w, int h) {
    auto c = info<VkFramebufferCreateInfo>(VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO);
    c.renderPass = pass(f, samples, KEEP); c.attachmentCount = 1; c.pAttachments = &view; c.width = (uint32_t)w; c.height = (uint32_t)h; c.layers = 1;
    VkFramebuffer b = VK_NULL_HANDLE;
    return c.renderPass && vk.CreateFramebuffer(dev, &c, nullptr, &b) == VK_SUCCESS ? b : VK_NULL_HANDLE;
}

void destroy_target(const Target& t) { if (t.frame) vk.DestroyFramebuffer(dev, t.frame, nullptr); destroy_image(t); }
void free_target(Target& t) { if (t.image) { const Target old = t; later([old] { destroy_target(old); }); } t = Target(); }
void use_chain(int w, int h) {
    const int frame = g->frame;
    for (size_t i = chains.size(); i-- > 0;)
        if (chains[i].used < frame - 120 || (chains[i].used < frame - 1 && (chains[i].w != w || chains[i].h != h))) {
            for (auto& t : chains[i].blur) free_target(t);
            for (auto& t : chains[i].bloom) free_target(t);
            chains.erase(chains.begin() + (long)i);
        }
    Chain* c = nullptr;
    for (auto& q : chains) if (q.w == w && q.h == h) c = &q;
    if (!c) { chains.emplace_back(); c = &chains.back(); c->w = w; c->h = h; }
    c->used = frame;
    blur = c->blur; bloom = c->bloom;
}
bool ensure(Target& t, int w, int h, VkFormat f, bool copy = false) {
    if (t.image && t.w == w && t.h == h && t.f == f) return true;
    free_target(t);
    if (!make_image(t, w, h, f, copy ? VK_IMAGE_USAGE_TRANSFER_DST_BIT : VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, smooth)) return false;
    t.f = f;
    if (!copy && !(t.frame = framebuffer(t.view, f, 1, w, h))) { free_target(t); return false; }
    return true;
}
Surface surface(const Target& t) { return {t.image, t.frame, t.f, 1, t.w, t.h}; }

VkPipeline pipeline(int kind, VkFormat f, int samples) {
    for (auto& p : pipes) if (p.kind == kind && p.f == f && p.samples == samples) return p.p;
    const bool shapes = kind >= 0;
    VkPipelineShaderStageCreateInfo st[2] = {info<VkPipelineShaderStageCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO), info<VkPipelineShaderStageCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO)};
    st[0].stage = VK_SHADER_STAGE_VERTEX_BIT; st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    st[0].pName = st[1].pName = "main";
    st[0].module = shapes ? vs : postVs; st[1].module = kind > 0 ? custom[(size_t)kind - 1] : shapes ? ps : postPs;
    const VkFormat f4 = VK_FORMAT_R32G32B32A32_SFLOAT, c4 = VK_FORMAT_R8G8B8A8_UNORM;
    const VkVertexInputBindingDescription bind{0, sizeof(Inst), VK_VERTEX_INPUT_RATE_INSTANCE};
    const VkVertexInputAttributeDescription at[] = {{0, 0, f4, offsetof(Inst, rect)}, {1, 0, f4, offsetof(Inst, uv)}, {2, 0, f4, offsetof(Inst, clip)}, {3, 0, c4, offsetof(Inst, c0)}, {4, 0, c4, offsetof(Inst, c1)}, {5, 0, c4, offsetof(Inst, c2)}, {6, 0, VK_FORMAT_R32_UINT, offsetof(Inst, corners)}, {7, 0, f4, offsetof(Inst, radius)}, {8, 0, f4, offsetof(Inst, mask)}, {9, 0, VK_FORMAT_R32_UINT, offsetof(Inst, how)}};
    auto vi = info<VkPipelineVertexInputStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO);
    if (shapes) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &bind; vi.vertexAttributeDescriptionCount = 10; vi.pVertexAttributeDescriptions = at; }
    auto ia = info<VkPipelineInputAssemblyStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO);
    ia.topology = shapes ? VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP : VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    auto vp = info<VkPipelineViewportStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO);
    vp.viewportCount = vp.scissorCount = 1;
    auto rs = info<VkPipelineRasterizationStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO);
    rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.frontFace = VK_FRONT_FACE_CLOCKWISE; rs.lineWidth = 1;
    auto ms = info<VkPipelineMultisampleStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO);
    ms.rasterizationSamples = (VkSampleCountFlagBits)samples;
    VkPipelineColorBlendAttachmentState b{};
    b.blendEnable = kind != NONE; b.colorBlendOp = b.alphaBlendOp = VK_BLEND_OP_ADD; b.colorWriteMask = 15;
    b.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
    b.dstColorBlendFactor = shapes ? VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA : kind == ADD ? VK_BLEND_FACTOR_ONE : kind == SCREEN ? VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR : VK_BLEND_FACTOR_ZERO;
    b.srcAlphaBlendFactor = kind == SCREEN ? VK_BLEND_FACTOR_ZERO : VK_BLEND_FACTOR_ONE;
    b.dstAlphaBlendFactor = shapes ? VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA : kind == NONE ? VK_BLEND_FACTOR_ZERO : VK_BLEND_FACTOR_ONE;
    auto cb = info<VkPipelineColorBlendStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO);
    cb.attachmentCount = 1; cb.pAttachments = &b;
    const VkDynamicState ds[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    auto dy = info<VkPipelineDynamicStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO);
    dy.dynamicStateCount = 2; dy.pDynamicStates = ds;
    auto c = info<VkGraphicsPipelineCreateInfo>(VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO);
    c.stageCount = 2; c.pStages = st; c.pVertexInputState = &vi; c.pInputAssemblyState = &ia; c.pViewportState = &vp; c.pRasterizationState = &rs; c.pMultisampleState = &ms; c.pColorBlendState = &cb; c.pDynamicState = &dy;
    c.layout = shapes ? mainLayout : postLayout; c.renderPass = pass(f, samples, KEEP);
    VkPipeline p = VK_NULL_HANDLE;
    if (!c.renderPass || vk.CreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &c, nullptr, &p) != VK_SUCCESS) return VK_NULL_HANDLE;
    pipes.push_back({kind, f, samples, p});
    return p;
}

// ---- drawing -----------------------------------------------------------------------------------

bool begin_pass(const Surface& s, Load load, int w, int h) {
    const VkClearValue clear{};
    auto b = info<VkRenderPassBeginInfo>(VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO);
    b.renderPass = pass(s.f, s.samples, load); b.framebuffer = s.frame; b.renderArea = {{0, 0}, {(uint32_t)s.w, (uint32_t)s.h}}; b.clearValueCount = 1; b.pClearValues = &clear;
    if (!b.renderPass) return false;
    vk.CmdBeginRenderPass(cmd, &b, VK_SUBPASS_CONTENTS_INLINE);
    const VkViewport v{0, 0, (float)w, (float)h, 0, 1};
    const VkRect2D r{{0, 0}, {(uint32_t)std::min(w, s.w), (uint32_t)std::min(h, s.h)}};
    vk.CmdSetViewport(cmd, 0, 1, &v);
    vk.CmdSetScissor(cmd, 0, 1, &r);
    return true;
}
void bind(VkPipelineLayout l, uint32_t at, VkDescriptorSet s) { vk.CmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, l, at, 1, &s, 0, nullptr); }
constexpr VkShaderStageFlags STAGES = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

void post(Target& src, Target* lit, const Surface& dst, Blend blend, int w, int h, float mode, float dx, float dy, float gain) {
    VkPipeline p = pipeline(blend, dst.f, dst.samples);
    if (!p) return;
    to(src, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    if (lit) to(*lit, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    if (!begin_pass(dst, blend == NONE ? FORGET : KEEP, w, h)) return;
    const PostData data{{1.f / (float)src.w, 1.f / (float)src.h}, {dx, dy}, mode, gain};
    vk.CmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
    bind(postLayout, 0, src.set);
    bind(postLayout, 1, lit ? lit->set : nothing.set);
    vk.CmdPushConstants(cmd, postLayout, STAGES, 0, sizeof data, &data);
    vk.CmdDraw(cmd, 3, 1, 0, 0);
    vk.CmdEndRenderPass(cmd);
}
void post(Target& src, Target* lit, Target& dst, Blend blend, float mode, float dx, float dy, float gain) {
    to(dst, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    post(src, lit, surface(dst), blend, dst.w, dst.h, mode, dx, dy, gain);
}
void do_blur(const Surface& target, int w, int h) {
    const int qw = std::max(1, w / 4), qh = std::max(1, h / 4);
    if (!ensure(blur[0], target.w, target.h, target.f, true) || !ensure(blur[1], qw, qh, VK_FORMAT_R8G8B8A8_UNORM) || !ensure(blur[2], qw, qh, VK_FORMAT_R8G8B8A8_UNORM)) return;
    const VkImageSubresourceLayers all{VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    const VkExtent3D size{(uint32_t)target.w, (uint32_t)target.h, 1};
    barrier(target.image, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    to(blur[0], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    if (target.samples > 1) {
        const VkImageResolve r{all, {0, 0, 0}, all, {0, 0, 0}, size};
        vk.CmdResolveImage(cmd, target.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, blur[0].image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r);
    } else {
        const VkImageCopy r{all, {0, 0, 0}, all, {0, 0, 0}, size};
        vk.CmdCopyImage(cmd, target.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, blur[0].image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r);
    }
    barrier(target.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    post(blur[0], nullptr, blur[1], NONE, 0, 0, 0, 1);
    post(blur[1], nullptr, blur[2], NONE, 1, 1, 0, 1);
    post(blur[2], nullptr, blur[1], NONE, 1, 0, 1, 1);
    post(blur[1], nullptr, blur[2], NONE, 1, 1.7f, 0, 1);
    post(blur[2], nullptr, blur[1], NONE, 1, 0, 1.7f, 1);
    to(blur[1], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}
void draw_all(const DrawList& dl, const Upload& vb, const Surface& target, int w, int h, float time, float emit) {
    bool open = false;
    VkPipeline last = VK_NULL_HANDLE;
    VkDescriptorSet behind = nothing.set, sharp = nothing.set, bound[3] = {};
    auto look = [&] { if (emit <= 0 && blur[1].image && blur[1].layout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) { behind = blur[1].set; sharp = blur[0].set; } };
    look();
    for (size_t i = 0; i < dl.cmds.size(); i++) {
        const Cmd& c = dl.cmds[i];
        const int end = i + 1 < dl.cmds.size() ? dl.cmds[i + 1].start : (int)dl.v.size();
        if (end <= c.start) continue;
        if (c.blur && emit <= 0) {
            if (open) vk.CmdEndRenderPass(cmd);
            open = false;
            do_blur(target, w, h);
            look();
        }
        VkPipeline p = pipeline(c.fx > 0 && (size_t)c.fx <= custom.size() && custom[(size_t)c.fx - 1] ? c.fx : 0, target.f, target.samples);
        if (!p) continue;
        if (!open) {
            if (!begin_pass(target, KEEP, emit > 0 ? target.w : w, emit > 0 ? target.h : h)) return; // bloom draws the same picture smaller
            open = true;
            const FrameData data{{(float)w, (float)h}, time, emit};
            const VkDeviceSize at = vb.offset;
            vk.CmdBindVertexBuffers(cmd, 0, 1, &vb.buffer, &at);
            vk.CmdPushConstants(cmd, mainLayout, STAGES, 0, sizeof data, &data);
            bind(mainLayout, 0, atlas.set);
            last = VK_NULL_HANDLE;
            bound[0] = bound[1] = bound[2] = VK_NULL_HANDLE;
        }
        if (p != last) vk.CmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, last = p);
        const Texture* t = c.tex && c.tex <= textures.size() ? &textures[c.tex - 1] : nullptr;
        const VkDescriptorSet want[3] = {t && t->set && t->pending.empty() ? t->set : nothing.set, behind, sharp};
        for (uint32_t k = 0; k < 3; k++) if (bound[k] != want[k]) bind(mainLayout, k + 1, bound[k] = want[k]);
        vk.CmdDraw(cmd, 4, (uint32_t)(end - c.start), 0, (uint32_t)c.start);
    }
    if (open) vk.CmdEndRenderPass(cmd);
}
void do_bloom(const DrawList& dl, const Upload& vb, const Surface& target, int w, int h, float time, float strength, float radius) {
    int n = 0, bw = std::max(1, w / 2), bh = std::max(1, h / 2);
    for (; n < BLOOM && std::min(bw, bh) >= 4; n++, bw /= 2, bh /= 2) if (!ensure(bloom[n], bw, bh, VK_FORMAT_R16G16B16A16_SFLOAT)) return;
    if (n < 2) return;
    const Surface first = surface(bloom[0]);
    to(bloom[0], VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    if (!begin_pass(first, CLEAR, first.w, first.h)) return;
    vk.CmdEndRenderPass(cmd);
    draw_all(dl, vb, first, w, h, time, 1);
    for (int i = 1; i < n; i++) post(bloom[i - 1], nullptr, bloom[i], NONE, 2, 0, 0, 1);
    for (int i = n - 1; i > 1; i--) post(bloom[i], nullptr, bloom[i - 1], ADD, 3, 0, 0, radius);
    post(bloom[1], &bloom[0], target, SCREEN, w, h, 4, 0, 0, strength);
}

void render_to(const DrawList& dl, int w, int h, float time) {
    if (w <= 0 || h <= 0 || dl.v.empty() || !cmd || !host.image || !hostView) return;
    if (currentFrame != g->frame) { currentFrame = g->frame; current = (current + 1) % slots.size(); recycle(slots[current]); }
    host.frame = framebuffer(hostView, host.f, host.samples, host.w, host.h);
    if (!host.frame) return;
    { const VkFramebuffer old = host.frame; later([old] { vk.DestroyFramebuffer(dev, old, nullptr); }); }
    use_chain(w, h);
    const size_t bytes = dl.v.size() * sizeof(Inst);
    const Upload vb = upload(bytes);
    if (!vb.buffer) return;
    memcpy(vb.data, dl.v.data(), bytes);
    send(nothing);
    for (auto& t : textures) send(t);
    Atlas& a = g->atlas;
    if (a.dirty1 > a.dirty0) {
        const size_t rows = (size_t)(a.dirty1 - a.dirty0);
        const Upload u = upload(rows * Atlas::SIZE);
        if (u.buffer) {
            memcpy(u.data, a.px.data() + (size_t)a.dirty0 * Atlas::SIZE, rows * Atlas::SIZE);
            copy_rows(atlas, u, a.dirty0, (int)rows);
            a.dirty0 = Atlas::SIZE; a.dirty1 = 0;
        }
    }
    if (atlas.layout != VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL || !nothing.pending.empty()) return; // no memory left
    draw_all(dl, vb, host, w, h, time, 0);
    if (g->bloom > 0 && glows(dl)) do_bloom(dl, vb, host, w, h, time, g->bloom, lerpf(.35f, 1.1f, g->bloomRadius));
}
void vk_render(const DrawList& dl, int w, int h, float time) {
    render_to(dl, w, h, time);
    cmd = VK_NULL_HANDLE; host = Surface(); hostView = VK_NULL_HANDLE;
}

void vk_shutdown() {
    if (dev && vk.DeviceWaitIdle) {
        vk.DeviceWaitIdle(dev);
        for (auto& c : chains) { for (auto& t : c.blur) destroy_target(t); for (auto& t : c.bloom) destroy_target(t); }
        for (auto& s : slots) { for (auto& d : s.dead) d(); for (auto& p : s.pages) destroy_buffer(p); }
        for (auto& t : textures) destroy_image(t);
        destroy_image(atlas); destroy_image(nothing);
        for (auto& p : pipes) vk.DestroyPipeline(dev, p.p, nullptr);
        for (auto& p : passes) vk.DestroyRenderPass(dev, p.p, nullptr);
        for (auto p : pools) vk.DestroyDescriptorPool(dev, p, nullptr);
        for (auto m : custom) if (m) vk.DestroyShaderModule(dev, m, nullptr);
        for (auto m : {vs, ps, postVs, postPs}) if (m) vk.DestroyShaderModule(dev, m, nullptr);
        for (auto l : {mainLayout, postLayout}) if (l) vk.DestroyPipelineLayout(dev, l, nullptr);
        if (setLayout) vk.DestroyDescriptorSetLayout(dev, setLayout, nullptr);
        for (auto s : {nearest, smooth}) if (s) vk.DestroySampler(dev, s, nullptr);
    }
    chains.clear(); slots.clear(); textures.clear(); pipes.clear(); passes.clear(); pools.clear(); custom.clear();
    atlas = nothing = Texture();
    blur = bloom = nullptr;
    vs = ps = postVs = postPs = VK_NULL_HANDLE;
    mainLayout = postLayout = VK_NULL_HANDLE; setLayout = VK_NULL_HANDLE; nearest = smooth = VK_NULL_HANDLE;
    cmd = VK_NULL_HANDLE; host = Surface(); hostView = VK_NULL_HANDLE;
    current = 0; currentFrame = -1;
    dev = VK_NULL_HANDLE; gpu = VK_NULL_HANDLE;
    vk = Functions();
    close_library(loader);
    loader = nullptr;
}
bool vk_read(std::vector<u8>&, int, int) { return false; } // the host owns the image

unsigned add_texture(Texture t) {
    t.used = true;
    for (size_t i = 0; i < textures.size(); i++) if (!textures[i].used) { textures[i] = std::move(t); return (unsigned)i + 1; }
    textures.push_back(std::move(t));
    return (unsigned)textures.size();
}
unsigned vk_texture(const u8* px, int w, int h) {
    if ((uint32_t)w > largest || (uint32_t)h > largest) return 0;
    Texture t;
    if (!make_image(t, w, h, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_TRANSFER_DST_BIT, smooth)) return 0;
    t.pending.assign(px, px + (size_t)w * (size_t)h * 4); // sent with the next frame
    return add_texture(std::move(t));
}
void vk_texture_free(unsigned id) {
    if (!id || id > textures.size() || !textures[id - 1].used) return;
    const Image old = textures[id - 1];
    later([old] { destroy_image(old); });
    textures[id - 1] = Texture();
}
unsigned vk_wrap(void* native) {
    const VkImageView view = (VkImageView)(uintptr_t)native;
    for (size_t i = 0; i < textures.size(); i++) if (textures[i].used && !textures[i].image && textures[i].view == view) return (unsigned)i + 1;
    Texture t;
    if (!view || !make_set(t, view, smooth)) return 0;
    t.view = view;
    return add_texture(std::move(t));
}

VkShaderModule module(const uint32_t* code, size_t bytes) {
    auto c = info<VkShaderModuleCreateInfo>(VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO);
    c.codeSize = bytes; c.pCode = code;
    VkShaderModule m = VK_NULL_HANDLE;
    return vk.CreateShaderModule(dev, &c, nullptr, &m) == VK_SUCCESS ? m : VK_NULL_HANDLE;
}
// Vulkan has no compiler of its own, so custom effects need the one of the Vulkan SDK. Everything else is compiled ahead of time.
bool compile(const std::string& src, std::vector<uint32_t>& out, std::string& err) {
    static void* lib = [] {
        void* l = nullptr;
#if defined(_WIN32)
        for (const char* n : {"shaderc_shared.dll"}) if (!l) l = open_library(n);
        if (const char* sdk = l ? nullptr : getenv("VULKAN_SDK")) l = open_library((std::string(sdk) + "\\Bin\\shaderc_shared.dll").c_str());
#elif defined(__APPLE__)
        for (const char* n : {"libshaderc_shared.dylib", "libshaderc_shared.1.dylib", "/opt/homebrew/lib/libshaderc_shared.dylib", "/usr/local/lib/libshaderc_shared.dylib"}) if (!l) l = open_library(n);
#else
        for (const char* n : {"libshaderc_shared.so.1", "libshaderc_shared.so", "libshaderc.so.1"}) if (!l) l = open_library(n);
#endif
        return l;
    }();
    if (!lib) { err = "Custom effects on Vulkan need the shaderc library (shaderc_shared), which is part of the Vulkan SDK"; return false; }
    auto start = (void* (*)())find_in(lib, "shaderc_compiler_initialize");
    auto stop = (void (*)(void*))find_in(lib, "shaderc_compiler_release");
    auto run = (void* (*)(void*, const char*, size_t, int, const char*, const char*, void*))find_in(lib, "shaderc_compile_into_spv");
    auto length = (size_t(*)(void*))find_in(lib, "shaderc_result_get_length");
    auto bytes = (const char* (*)(void*))find_in(lib, "shaderc_result_get_bytes");
    auto status = (int (*)(void*))find_in(lib, "shaderc_result_get_compilation_status");
    auto message = (const char* (*)(void*))find_in(lib, "shaderc_result_get_error_message");
    auto release = (void (*)(void*))find_in(lib, "shaderc_result_release");
    if (!start || !stop || !run || !length || !bytes || !status || !message || !release) { err = "The shaderc library is not usable"; return false; }
    void* c = start();
    void* r = c ? run(c, src.data(), src.size(), 1, "effect", "main", nullptr) : nullptr;
    const bool ok = r && status(r) == 0;
    if (ok) { out.resize(length(r) / 4); memcpy(out.data(), bytes(r), out.size() * 4); }
    else err = std::string("Shader error: ") + (r ? message(r) : "unknown");
    if (r) release(r);
    if (c) stop(c);
    return ok;
}
bool vk_effect(int index, const char* code, std::string& err) {
    std::vector<uint32_t> spv;
    VkShaderModule m = VK_NULL_HANDLE;
    if (const int pack = index - (FX_PACK - 1); pack >= 0 && pack < MG_PACK_COUNT) m = module(SPV_PACKS[pack].code, SPV_PACKS[pack].bytes); // compiled ahead of time
    else {
        if (!compile(mg_join({MG_VK_PRELUDE, MG_SHADER_HELPERS, code, MG_SHADER_EFFECTS, MG_SHADER_SHADE, MG_GLSL_MAIN}), spv, err)) return false;
        m = module(spv.data(), spv.size() * 4);
    }
    if (!m) { err = "Vulkan did not accept the shader"; return false; }
    if (custom.size() <= (size_t)index) custom.resize((size_t)index + 1);
    if (custom[(size_t)index]) vk.DestroyShaderModule(dev, custom[(size_t)index], nullptr); // pipelines do not need it any more
    custom[(size_t)index] = m;
    for (size_t i = pipes.size(); i-- > 0;) if (pipes[i].kind == index + 1) { const VkPipeline old = pipes[i].p; later([old] { vk.DestroyPipeline(dev, old, nullptr); }); pipes.erase(pipes.begin() + (long)i); }
    return true;
}
const Renderer VULKAN = {vk_render, vk_shutdown, vk_read, vk_texture, vk_texture_free, vk_wrap, vk_effect};

bool load_functions(VkInstance instance, void* get, std::string& err) {
    if (!get) {
#if defined(_WIN32)
        loader = open_library("vulkan-1.dll");
#elif defined(__APPLE__)
        for (const char* n : {"libvulkan.1.dylib", "libvulkan.dylib", "libMoltenVK.dylib", "/opt/homebrew/lib/libvulkan.1.dylib", "/usr/local/lib/libvulkan.1.dylib"}) if (!loader) loader = open_library(n);
#else
        for (const char* n : {"libvulkan.so.1", "libvulkan.so"}) if (!loader) loader = open_library(n);
#endif
        get = loader ? find_in(loader, "vkGetInstanceProcAddr") : nullptr;
        if (!get) { err = "The Vulkan loader was not found"; return false; }
    }
    auto find = (PFN_vkGetInstanceProcAddr)get;
    bool ok = true;
#define X(n) ok = (vk.n = (PFN_vk##n)find(instance, "vk" #n)) != nullptr && ok;
    INSTANCE_FUNCTIONS(X)
#undef X
#define X(n) ok = ok && (vk.n = (PFN_vk##n)vk.GetDeviceProcAddr(dev, "vk" #n)) != nullptr;
    DEVICE_FUNCTIONS(X)
#undef X
    if (!ok) err = "The Vulkan device does not have every function of Vulkan 1.0";
    return ok;
}
bool start(std::string& err) {
    vk.GetPhysicalDeviceMemoryProperties(gpu, &memoryTypes);
    VkPhysicalDeviceProperties about;
    vk.GetPhysicalDeviceProperties(gpu, &about);
    largest = about.limits.maxImageDimension2D;
    auto s = info<VkSamplerCreateInfo>(VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO);
    s.addressModeU = s.addressModeV = s.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; s.maxAnisotropy = 1; s.maxLod = 1000;
    bool ok = vk.CreateSampler(dev, &s, nullptr, &nearest) == VK_SUCCESS;
    s.magFilter = s.minFilter = VK_FILTER_LINEAR; s.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    ok = ok && vk.CreateSampler(dev, &s, nullptr, &smooth) == VK_SUCCESS;
    VkDescriptorSetLayoutBinding b{};
    b.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; b.descriptorCount = 1; b.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    auto l = info<VkDescriptorSetLayoutCreateInfo>(VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO);
    l.bindingCount = 1; l.pBindings = &b;
    ok = ok && vk.CreateDescriptorSetLayout(dev, &l, nullptr, &setLayout) == VK_SUCCESS;
    const VkDescriptorSetLayout four[] = {setLayout, setLayout, setLayout, setLayout};
    VkPushConstantRange push{STAGES, 0, sizeof(FrameData)};
    auto p = info<VkPipelineLayoutCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO);
    p.setLayoutCount = 4; p.pSetLayouts = four; p.pushConstantRangeCount = 1; p.pPushConstantRanges = &push;
    ok = ok && vk.CreatePipelineLayout(dev, &p, nullptr, &mainLayout) == VK_SUCCESS;
    p.setLayoutCount = 2; push.size = sizeof(PostData);
    ok = ok && vk.CreatePipelineLayout(dev, &p, nullptr, &postLayout) == VK_SUCCESS;
    ok = ok && (vs = module(SPV_VERTEX, sizeof SPV_VERTEX)) && (ps = module(SPV_FRAGMENT, sizeof SPV_FRAGMENT)) && (postVs = module(SPV_POST_VERTEX, sizeof SPV_POST_VERTEX)) && (postPs = module(SPV_POST_FRAGMENT, sizeof SPV_POST_FRAGMENT));
    ok = ok && make_image(atlas, Atlas::SIZE, Atlas::SIZE, VK_FORMAT_R8_UNORM, VK_IMAGE_USAGE_TRANSFER_DST_BIT, nearest) && make_image(nothing, 1, 1, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_TRANSFER_DST_BIT, smooth);
    nothing.pending.assign(4, 0);
    g->atlas.dirty0 = 0; g->atlas.dirty1 = Atlas::SIZE; // the first copy fills all of it
    if (!ok) err = "Vulkan could not create MeGUI's resources";
    return ok;
}

} // namespace

unsigned vulkan_shader_hash() { return SPV_HASH; }
bool vulkan_init(void* instance, void* physical, void* device, void* queue, void* get, int frames, std::string& err) {
    if (!instance || !physical || !device || !queue) { err = "A Vulkan instance, physical device, device and queue are required"; return false; }
    gpu = (VkPhysicalDevice)physical; dev = (VkDevice)device;
    slots.assign((size_t)std::max(1, std::min(frames > 0 ? frames : 2, 16)) + 1, Slot());
    if (!load_functions((VkInstance)instance, get, err) || !start(err)) { vk_shutdown(); return false; }
    g->rd = &VULKAN;
    return true;
}
void vulkan_target(void* commands, unsigned long long image, unsigned long long view, int format, int w, int h, int samples) {
    if (!dev || w <= 0 || h <= 0) return;
    cmd = (VkCommandBuffer)commands;
    host = {(VkImage)image, VK_NULL_HANDLE, (VkFormat)format, samples > 1 ? samples : 1, w, h};
    hostView = (VkImageView)view;
}

} // namespace mg
#endif

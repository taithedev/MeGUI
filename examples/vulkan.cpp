// MeGUI inside your own Vulkan program. GLFW opens the window, and its bundled header loads Vulkan, so no SDK is needed.
//   megui_vulkan                    run it
//   megui_vulkan --shot out.bmp     render one frame without a window and report every message of the validation layer
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#define GLAD_VULKAN_IMPLEMENTATION
#include <glad/vulkan.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <megui.hpp>
namespace ui = megui;

constexpr int FRAMES = 2; // the GPU works on one while the program records the other
static VkInstance instance;
static VkPhysicalDevice gpu;
static VkDevice device;
static VkQueue queue;
static uint32_t family;
static VkSurfaceKHR surface;
static VkCommandPool pool;
static VkCommandBuffer commands[FRAMES];
static VkFence done[FRAMES];
static VkSemaphore acquired[FRAMES];
static std::vector<VkSemaphore> drawn; // one for each image of the swapchain
static VkSwapchainKHR swapchain;
static VkFormat format = VK_FORMAT_B8G8R8A8_UNORM;
static std::vector<VkImage> images;
static std::vector<VkImageView> views;
static int width = 960, height = 620, messages;
static GLFWwindow* window;

static void check(VkResult r, const char* what) {
    if (r >= 0) return;
    std::fprintf(stderr, "%s failed: %d\n", what, (int)r);
    std::exit(1);
}
#define CHECK(call) check(call, #call)
template <class T> static T info(VkStructureType t) { T v{}; v.sType = t; return v; }

static VKAPI_ATTR VkBool32 VKAPI_CALL on_message(VkDebugReportFlagsEXT, VkDebugReportObjectTypeEXT, uint64_t, size_t, int32_t, const char*, const char* text, void*) {
    std::fprintf(stderr, "%s\n", text);
    messages++;
    return VK_FALSE;
}
static void load(VkPhysicalDevice d) { gladLoadVulkanUserPtr(d, [](void* i, const char* n) { return (GLADapiproc)glfwGetInstanceProcAddress((VkInstance)i, n); }, instance); }

// Returns false when this computer has no Vulkan.
static bool open_device(bool shot) {
    load(nullptr);
    if (!vkCreateInstance) return false;
    uint32_t n = 0;
    std::vector<const char*> extensions, layers;
    if (!shot) { const char** need = glfwGetRequiredInstanceExtensions(&n); extensions.assign(need, need + n); }
    vkEnumerateInstanceExtensionProperties(nullptr, &n, nullptr);
    std::vector<VkExtensionProperties> have(n);
    vkEnumerateInstanceExtensionProperties(nullptr, &n, have.data());
    auto app = info<VkApplicationInfo>(VK_STRUCTURE_TYPE_APPLICATION_INFO);
    app.pApplicationName = "MeGUI on Vulkan"; app.apiVersion = VK_API_VERSION_1_0;
    auto c = info<VkInstanceCreateInfo>(VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO);
    for (auto& e : have) if (!std::strcmp(e.extensionName, VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME)) { extensions.push_back(e.extensionName); c.flags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR; } // macOS
    if (shot) {
        vkEnumerateInstanceLayerProperties(&n, nullptr);
        std::vector<VkLayerProperties> all(n);
        vkEnumerateInstanceLayerProperties(&n, all.data());
        for (auto& l : all) if (!std::strcmp(l.layerName, "VK_LAYER_KHRONOS_validation")) { layers.push_back("VK_LAYER_KHRONOS_validation"); extensions.push_back(VK_EXT_DEBUG_REPORT_EXTENSION_NAME); }
    }
    c.pApplicationInfo = &app; c.enabledExtensionCount = (uint32_t)extensions.size(); c.ppEnabledExtensionNames = extensions.data(); c.enabledLayerCount = (uint32_t)layers.size(); c.ppEnabledLayerNames = layers.data();
    if (vkCreateInstance(&c, nullptr, &instance) != VK_SUCCESS) return false;
    load(nullptr);
    if (!layers.empty()) {
        auto create = (PFN_vkCreateDebugReportCallbackEXT)glfwGetInstanceProcAddress(instance, "vkCreateDebugReportCallbackEXT");
        auto r = info<VkDebugReportCallbackCreateInfoEXT>(VK_STRUCTURE_TYPE_DEBUG_REPORT_CALLBACK_CREATE_INFO_EXT);
        r.flags = VK_DEBUG_REPORT_ERROR_BIT_EXT | VK_DEBUG_REPORT_WARNING_BIT_EXT; r.pfnCallback = on_message;
        static VkDebugReportCallbackEXT report;
        if (create) create(instance, &r, nullptr, &report);
        std::printf("the validation layer is on\n");
    }
    if (!shot) CHECK(glfwCreateWindowSurface(instance, window, nullptr, &surface));

    vkEnumeratePhysicalDevices(instance, &n, nullptr);
    std::vector<VkPhysicalDevice> gpus(n);
    vkEnumeratePhysicalDevices(instance, &n, gpus.data());
    for (VkPhysicalDevice g : gpus) {
        vkGetPhysicalDeviceQueueFamilyProperties(g, &n, nullptr);
        std::vector<VkQueueFamilyProperties> q(n);
        vkGetPhysicalDeviceQueueFamilyProperties(g, &n, q.data());
        for (uint32_t i = 0; i < n && !gpu; i++) if (q[i].queueFlags & VK_QUEUE_GRAPHICS_BIT && (shot || glfwGetPhysicalDevicePresentationSupport(instance, g, i))) { gpu = g; family = i; }
    }
    if (!gpu) return false;
    load(gpu);
    VkPhysicalDeviceProperties about;
    vkGetPhysicalDeviceProperties(gpu, &about);
    std::printf("%s\n", about.deviceName);
    std::vector<const char*> wanted;
    if (!shot) wanted.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
    vkEnumerateDeviceExtensionProperties(gpu, nullptr, &n, nullptr);
    have.resize(n);
    vkEnumerateDeviceExtensionProperties(gpu, nullptr, &n, have.data());
    for (auto& e : have) if (!std::strcmp(e.extensionName, "VK_KHR_portability_subset")) wanted.push_back("VK_KHR_portability_subset"); // must be on where it exists
    const float one = 1;
    auto q = info<VkDeviceQueueCreateInfo>(VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO);
    q.queueFamilyIndex = family; q.queueCount = 1; q.pQueuePriorities = &one;
    auto d = info<VkDeviceCreateInfo>(VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO);
    d.queueCreateInfoCount = 1; d.pQueueCreateInfos = &q; d.enabledExtensionCount = (uint32_t)wanted.size(); d.ppEnabledExtensionNames = wanted.data();
    CHECK(vkCreateDevice(gpu, &d, nullptr, &device));
    load(gpu);
    vkGetDeviceQueue(device, family, 0, &queue);
    auto p = info<VkCommandPoolCreateInfo>(VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO);
    p.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; p.queueFamilyIndex = family;
    CHECK(vkCreateCommandPool(device, &p, nullptr, &pool));
    auto a = info<VkCommandBufferAllocateInfo>(VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO);
    a.commandPool = pool; a.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; a.commandBufferCount = FRAMES;
    CHECK(vkAllocateCommandBuffers(device, &a, commands));
    auto f = info<VkFenceCreateInfo>(VK_STRUCTURE_TYPE_FENCE_CREATE_INFO);
    f.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    const auto s = info<VkSemaphoreCreateInfo>(VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO);
    for (int i = 0; i < FRAMES; i++) { CHECK(vkCreateFence(device, &f, nullptr, &done[i])); CHECK(vkCreateSemaphore(device, &s, nullptr, &acquired[i])); }
    return true;
}

static void add_view(VkImage image) {
    auto v = info<VkImageViewCreateInfo>(VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO);
    v.image = image; v.viewType = VK_IMAGE_VIEW_TYPE_2D; v.format = format; v.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    views.emplace_back();
    CHECK(vkCreateImageView(device, &v, nullptr, &views.back()));
}
static void close_swapchain() {
    vkDeviceWaitIdle(device);
    for (auto v : views) vkDestroyImageView(device, v, nullptr);
    for (auto s : drawn) vkDestroySemaphore(device, s, nullptr);
    views.clear(); drawn.clear();
}
// Returns false while the window has no size, such as when it is minimized.
static bool open_swapchain() {
    close_swapchain();
    VkSurfaceCapabilitiesKHR can;
    CHECK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(gpu, surface, &can));
    glfwGetFramebufferSize(window, &width, &height);
    if (can.currentExtent.width != 0xFFFFFFFF) { width = (int)can.currentExtent.width; height = (int)can.currentExtent.height; }
    if (width <= 0 || height <= 0) return false;
    uint32_t n = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(gpu, surface, &n, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(n);
    vkGetPhysicalDeviceSurfaceFormatsKHR(gpu, surface, &n, formats.data());
    VkSurfaceFormatKHR pick = formats[0];
    for (auto& f : formats) if (f.format == VK_FORMAT_B8G8R8A8_UNORM || f.format == VK_FORMAT_R8G8B8A8_UNORM) { pick = f; break; }
    format = pick.format;
    const VkSwapchainKHR old = swapchain;
    auto c = info<VkSwapchainCreateInfoKHR>(VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR);
    c.surface = surface; c.minImageCount = can.maxImageCount ? std::min(can.minImageCount + 1, can.maxImageCount) : can.minImageCount + 1; c.imageFormat = format; c.imageColorSpace = pick.colorSpace;
    c.imageExtent = {(uint32_t)width, (uint32_t)height}; c.imageArrayLayers = 1; c.preTransform = can.currentTransform; c.presentMode = VK_PRESENT_MODE_FIFO_KHR; c.clipped = VK_TRUE; c.oldSwapchain = old;
    c.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT; // MeGUI copies from it for blur and glass
    c.compositeAlpha = can.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR ? VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR : VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
    CHECK(vkCreateSwapchainKHR(device, &c, nullptr, &swapchain));
    if (old) vkDestroySwapchainKHR(device, old, nullptr);
    vkGetSwapchainImagesKHR(device, swapchain, &n, nullptr);
    images.resize(n);
    vkGetSwapchainImagesKHR(device, swapchain, &n, images.data());
    const auto s = info<VkSemaphoreCreateInfo>(VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO);
    for (auto i : images) { add_view(i); drawn.emplace_back(); CHECK(vkCreateSemaphore(device, &s, nullptr, &drawn.back())); }
    return true;
}

static void change(VkCommandBuffer cmd, VkImage image, VkImageLayout from, VkImageLayout to, VkAccessFlags before, VkAccessFlags after, VkPipelineStageFlags s0, VkPipelineStageFlags s1) {
    auto b = info<VkImageMemoryBarrier>(VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER);
    b.srcAccessMask = before; b.dstAccessMask = after; b.oldLayout = from; b.newLayout = to; b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.image = image; b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    vkCmdPipelineBarrier(cmd, s0, s1, 0, 0, nullptr, 0, nullptr, 1, &b);
}
// Your own rendering would be here. This one only clears the image.
static void draw_scene(VkCommandBuffer cmd, VkImage image) {
    const VkClearColorValue black{{0, 0, 0, 1}};
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    change(cmd, image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
    vkCmdClearColorImage(cmd, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &black, 1, &all);
    change(cmd, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
}

static void frame() {
    static bool vsync = true, hdr = false;
    static float scale = .8f, tint[4] = {.4f, .6f, 1, 1};
    static int quality = 2;
    ui::bloom(.6f);
    ui::background("aurora");
    ui::window("Vulkan", 560, 400, [] {
        ui::header([] { ui::title("Vulkan", "The same UI on another renderer"); });
        ui::content([] {
            ui::columns(2, [] {
                ui::card("Display", "monitor", vsync, [] {
                    ui::slider("Render scale", scale, .5f, 1);
                    ui::toggle("High dynamic range", hdr);
                    ui::combo("Quality", quality, {"Low", "Medium", "High"});
                });
                ui::next_column();
                ui::card("Look", "palette", [] {
                    ui::color("Tint", tint);
                    ui::progress("Shader cache", .72f);
                    if (ui::button("Celebrate", ui::Button::Accent, "sparkles")) ui::burst("confetti");
                    ui::effect("shine");
                });
            });
        });
    });
}

// ---- without a window ---------------------------------------------------------------------------
static VkImage picture;
static VkBuffer readback;
static VkDeviceMemory pictureMemory, readbackMemory;
static VkDeviceMemory memory_for(VkMemoryRequirements need, VkMemoryPropertyFlags want) {
    VkPhysicalDeviceMemoryProperties types;
    vkGetPhysicalDeviceMemoryProperties(gpu, &types);
    auto a = info<VkMemoryAllocateInfo>(VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO);
    a.allocationSize = need.size;
    while (a.memoryTypeIndex < types.memoryTypeCount && !(need.memoryTypeBits >> a.memoryTypeIndex & 1 && (types.memoryTypes[a.memoryTypeIndex].propertyFlags & want) == want)) a.memoryTypeIndex++;
    VkDeviceMemory m;
    CHECK(vkAllocateMemory(device, &a, nullptr, &m));
    return m;
}
static void open_picture() {
    auto c = info<VkImageCreateInfo>(VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO);
    c.imageType = VK_IMAGE_TYPE_2D; c.format = format; c.extent = {(uint32_t)width, (uint32_t)height, 1}; c.mipLevels = c.arrayLayers = 1; c.samples = VK_SAMPLE_COUNT_1_BIT;
    c.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    CHECK(vkCreateImage(device, &c, nullptr, &picture));
    VkMemoryRequirements need;
    vkGetImageMemoryRequirements(device, picture, &need);
    CHECK(vkBindImageMemory(device, picture, pictureMemory = memory_for(need, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT), 0));
    auto b = info<VkBufferCreateInfo>(VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO);
    b.size = (VkDeviceSize)width * (VkDeviceSize)height * 4; b.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    CHECK(vkCreateBuffer(device, &b, nullptr, &readback));
    vkGetBufferMemoryRequirements(device, readback, &need);
    CHECK(vkBindBufferMemory(device, readback, readbackMemory = memory_for(need, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT), 0));
    images = {picture};
    add_view(picture);
}
static void copy_picture(VkCommandBuffer cmd) {
    change(cmd, picture, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
    VkBufferImageCopy c{};
    c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; c.imageExtent = {(uint32_t)width, (uint32_t)height, 1};
    vkCmdCopyImageToBuffer(cmd, picture, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback, 1, &c);
    auto b = info<VkMemoryBarrier>(VK_STRUCTURE_TYPE_MEMORY_BARRIER);
    b.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; b.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &b, 0, nullptr, 0, nullptr);
}
static bool save_picture(const char* path) {
    void* data = nullptr;
    CHECK(vkMapMemory(device, readbackMemory, 0, VK_WHOLE_SIZE, 0, &data));
    FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    const uint32_t size = (uint32_t)(width * height * 4), h[] = {54 + size, 0, 54, 40, (uint32_t)width, (uint32_t)-height, 1 | 32 << 16, 0, 0, 0, 0, 0, 0};
    std::fwrite("BM", 1, 2, f); std::fwrite(h, 1, sizeof h, f); std::fwrite(data, 1, size, f);
    std::fclose(f);
    vkUnmapMemory(device, readbackMemory);
    size_t lit = 0;
    for (uint32_t i = 0; i < size; i++) lit += ((unsigned char*)data)[i] > 40 && i % 4 != 3;
    return lit > size / 50;
}

int main(int argc, char** argv) {
    const char* shot = argc > 2 && !std::strcmp(argv[1], "--shot") ? argv[2] : nullptr;
    if (shot) glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_NULL); // works without a screen
    if (!glfwInit()) return 1;
    if (!shot) {
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        window = glfwCreateWindow(width, height, "MeGUI on Vulkan", nullptr, nullptr);
        if (!window) return 1;
    }
    if (!glfwVulkanSupported() || !open_device(shot != nullptr)) { std::fprintf(stderr, "Vulkan is not available\n"); return 77; }
    if (!mg_embed_init_vulkan(instance, gpu, device, queue, (void*)glfwGetInstanceProcAddress(instance, "vkGetInstanceProcAddr"), FRAMES)) { std::fprintf(stderr, "MeGUI: %s\n", mg_error()); return 1; }
    ui::theme("liquid");
    bool ready = false;
    if (shot) open_picture();
    else {
        ready = open_swapchain();
        // MeGUI uses the key codes of GLFW.
        glfwSetCursorPosCallback(window, [](GLFWwindow*, double x, double y) { mg_input_mouse((float)x, (float)y); });
        glfwSetMouseButtonCallback(window, [](GLFWwindow*, int b, int a, int) { mg_input_button(b, a == GLFW_PRESS); });
        glfwSetScrollCallback(window, [](GLFWwindow*, double x, double y) { mg_input_scroll((float)x, (float)y); });
        glfwSetKeyCallback(window, [](GLFWwindow*, int k, int, int a, int m) { mg_input_key(k, a != GLFW_RELEASE, m); });
        glfwSetCharCallback(window, [](GLFWwindow*, unsigned c) { mg_input_char(c); });
    }
    double last = glfwGetTime();
    for (int n = 0; shot ? n <= 60 : !glfwWindowShouldClose(window); n++) {
        glfwPollEvents();
        if (!shot && !ready && !(ready = open_swapchain())) { glfwWaitEventsTimeout(.1); continue; }
        const int k = n % FRAMES;
        CHECK(vkWaitForFences(device, 1, &done[k], VK_TRUE, UINT64_MAX));
        uint32_t i = 0;
        if (!shot) {
            const VkResult r = vkAcquireNextImageKHR(device, swapchain, UINT64_MAX, acquired[k], VK_NULL_HANDLE, &i);
            if (r == VK_ERROR_OUT_OF_DATE_KHR) { ready = false; n--; continue; }
            check(r, "vkAcquireNextImageKHR");
        }
        vkResetFences(device, 1, &done[k]);
        const double now = glfwGetTime();
        const float dt = shot ? 1.f / 60 : (float)(now - last);
        last = now;

        VkCommandBuffer cmd = commands[k];
        auto b = info<VkCommandBufferBeginInfo>(VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO);
        b.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        CHECK(vkBeginCommandBuffer(cmd, &b));
        draw_scene(cmd, images[i]);
        int ww = width, wh = height;
        if (!shot) glfwGetWindowSize(window, &ww, &wh);
        mg_frame_begin((float)width, (float)height, ww > 0 ? (float)width / (float)ww : 1, dt);
        frame();
        mg_vulkan_target(cmd, (unsigned long long)images[i], (unsigned long long)views[i], format, width, height, 1);
        mg_frame_end();
        if (shot) { if (n == 60) copy_picture(cmd); }
        else change(cmd, images[i], VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, 0, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);
        CHECK(vkEndCommandBuffer(cmd));
        const VkPipelineStageFlags at = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT;
        auto s = info<VkSubmitInfo>(VK_STRUCTURE_TYPE_SUBMIT_INFO);
        s.commandBufferCount = 1; s.pCommandBuffers = &cmd;
        if (!shot) { s.waitSemaphoreCount = s.signalSemaphoreCount = 1; s.pWaitSemaphores = &acquired[k]; s.pWaitDstStageMask = &at; s.pSignalSemaphores = &drawn[i]; }
        CHECK(vkQueueSubmit(queue, 1, &s, done[k]));
        if (shot) continue;
        auto p = info<VkPresentInfoKHR>(VK_STRUCTURE_TYPE_PRESENT_INFO_KHR);
        p.waitSemaphoreCount = 1; p.pWaitSemaphores = &drawn[i]; p.swapchainCount = 1; p.pSwapchains = &swapchain; p.pImageIndices = &i;
        const VkResult r = vkQueuePresentKHR(queue, &p);
        if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) ready = false; else check(r, "vkQueuePresentKHR");
    }
    mg_embed_shutdown();
    bool ok = !shot || save_picture(shot);
    close_swapchain();
    if (swapchain) vkDestroySwapchainKHR(device, swapchain, nullptr);
    if (picture) { vkDestroyImage(device, picture, nullptr); vkDestroyBuffer(device, readback, nullptr); vkFreeMemory(device, pictureMemory, nullptr); vkFreeMemory(device, readbackMemory, nullptr); }
    for (int i = 0; i < FRAMES; i++) { vkDestroyFence(device, done[i], nullptr); vkDestroySemaphore(device, acquired[i], nullptr); }
    vkDestroyCommandPool(device, pool, nullptr);
    vkDestroyDevice(device, nullptr); // the validation layer names everything that was not destroyed
    if (surface) vkDestroySurfaceKHR(instance, surface, nullptr);
    glfwTerminate();
    return ok && !messages ? 0 : 1;
}

// Thin Vulkan 1.3 layer: bindless textures, buffer device addresses, dynamic rendering. No legacy paths.
#pragma once
#include <vulkan/vulkan.h>

#include <functional>
#include <string>
#include <vector>

#include "core/util.h"

namespace gfx {

constexpr uint32_t FRAMES = 2;
void check(VkResult r, const char* what);
#define VK(x) ::gfx::check((x), #x)

struct Buffer {
    VkBuffer h = VK_NULL_HANDLE;
    VkDeviceMemory mem = VK_NULL_HANDLE;
    VkDeviceSize size = 0;
    void* map = nullptr;
    VkDeviceAddress addr = 0;
};
struct Image {
    VkImage h = VK_NULL_HANDLE;
    VkDeviceMemory mem = VK_NULL_HANDLE;
    VkImageView view = VK_NULL_HANDLE;
    VkFormat fmt = VK_FORMAT_UNDEFINED;
    uint32_t w = 0, hgt = 0, mips = 1, layers = 1;
    VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT;
    VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED;
    uint32_t id = ~0u;  // slot in the bindless array (2D or cube, by type)
    bool cube = false;
};
struct ImageDesc {
    uint32_t w, h;
    VkFormat fmt;
    VkImageUsageFlags usage;
    uint32_t mips = 1, layers = 1;
    VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT;
    bool cube = false, transient = false;
};
enum class Blend { Off, Alpha, Premul, Add, Mul, MaxA };
struct PipeDesc {
    const uint32_t* vs = nullptr;
    size_t vsBytes = 0;
    const uint32_t* fs = nullptr;
    size_t fsBytes = 0;
    std::vector<VkFormat> color;
    std::vector<Blend> blend;  // one per colour target, Off when shorter
    VkFormat depth = VK_FORMAT_UNDEFINED;
    VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT;
    VkCullModeFlags cull = VK_CULL_MODE_NONE;
    bool depthTest = false, depthWrite = false, alphaToCoverage = false, colorWrite = true;
    VkPrimitiveTopology topo = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    int specCount = 0;
    int32_t spec[4] = {};
    VkPipelineCreateFlags flags = 0;
};

struct Frame {
    VkCommandPool pool = VK_NULL_HANDLE;
    VkCommandBuffer cmd = VK_NULL_HANDLE, other = VK_NULL_HANDLE;    // recording now; the other half of the frame
    VkFence fence = VK_NULL_HANDLE;
    VkSemaphore acquired = VK_NULL_HANDLE;
    Buffer ring;  // per-frame dynamic data, host visible, addressed by device address
    VkDeviceSize ringPos = 0;
    std::vector<std::function<void()>> trash;
    VkQueryPool queries = VK_NULL_HANDLE;
    uint32_t tag = 0;
    uint32_t queryCount = 0;
    std::vector<std::string> queryNames;
};

struct Device {
    VkInstance inst = VK_NULL_HANDLE;
    VkPhysicalDevice phys = VK_NULL_HANDLE;
    VkDevice dev = VK_NULL_HANDLE;
    VkQueue queue = VK_NULL_HANDLE;
    uint32_t family = 0;
    VkPhysicalDeviceProperties props{};
    VkPhysicalDeviceMemoryProperties memProps{};
    VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
    VkDescriptorPool descPool = VK_NULL_HANDLE;
    VkDescriptorSet set = VK_NULL_HANDLE;
    VkPipelineLayout layout = VK_NULL_HANDLE;
    VkPipelineCache cache = VK_NULL_HANDLE;
    VkSampler samplers[4]{};
    VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
    uint32_t next2D = 0, nextCube = 0;
    std::vector<uint32_t> free2D;
    Frame frames[FRAMES];
    uint32_t frameIndex = 0;
    int validationErrors = 0;
    // Presentation (absent when headless).
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkSwapchainKHR swap = VK_NULL_HANDLE;
    VkFormat swapFmt = VK_FORMAT_UNDEFINED;
    VkExtent2D swapExtent{};
    VkSurfaceTransformFlagBitsKHR swapTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
    std::vector<VkImage> swapImages;
    std::vector<VkImageView> swapViews;
    std::vector<VkSemaphore> swapDone;
    uint32_t swapIndex = 0;
    double gpuMs = 0, lastMs = 1;
    uint32_t tag = 0, gpuTag = 0;          // a note to this picture; that of the picture whose time gpuMs is
    std::vector<std::pair<std::string, double>> gpuTimes;

    void init(bool headless, bool validate);
    void destroy();
    void createSurface(void* window);
    void destroySurface();
    bool createSwapchain();
    void destroySwapchain();

    Buffer buffer(VkDeviceSize size, VkBufferUsageFlags usage, bool host);
    void destroyBuffer(Buffer& b);
    Image image(const ImageDesc& d);
    void destroyImage(Image& i);
    VkImageView mipView(const Image& i, uint32_t mip);
    VkPipeline graphics(const PipeDesc& d);    // null when the driver refuses
    VkPipeline compute(const uint32_t* cs, size_t bytes);
    void immediate(const std::function<void(VkCommandBuffer)>& f);
    void uploadImage(Image& i, const void* data, VkDeviceSize size, const std::vector<VkBufferImageCopy>& regions);
    void uploadBuffer(Buffer& b, const void* data, VkDeviceSize size);
    Bytes readImage(Image& i, uint32_t bytesPerPixel);
    uint32_t memoryType(uint32_t bits, VkMemoryPropertyFlags want, VkMemoryPropertyFlags avoid = 0);

    Frame& cur() { return frames[frameIndex]; }
    // Returns false when the swapchain has to be rebuilt first.
    bool begin();
    bool end();
    // Copies transient data into this frame's ring and returns its GPU address.
    VkDeviceAddress push(const void* data, size_t bytes, size_t align = 16);
    void* alloc(size_t bytes, VkDeviceAddress& addr, size_t align = 16);
    void timestamp(const char* name);
    // Hands over what is recorded so far. Only what follows has to wait until the display gives back an image.
    void split();
    void record();
    void waitIdle() { vkDeviceWaitIdle(dev); }
    void saveCache();
};

void barrier(VkCommandBuffer c, Image& i, VkImageLayout to, VkPipelineStageFlags2 srcS, VkAccessFlags2 srcA, VkPipelineStageFlags2 dstS, VkAccessFlags2 dstA,
             bool discard = false);
// Common transitions.
void toColor(VkCommandBuffer c, Image& i, bool discard = true);
void toDepth(VkCommandBuffer c, Image& i, bool discard = true);
void toRead(VkCommandBuffer c, Image& i);

struct Pass {
    VkCommandBuffer c;
    ~Pass() { vkCmdEndRendering(c); }
};
struct Target {
    const Image* img = nullptr;
    VkAttachmentLoadOp load = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    VkAttachmentStoreOp store = VK_ATTACHMENT_STORE_OP_STORE;
    VkClearValue clear{};
    const Image* resolve = nullptr;
    VkImageView view = VK_NULL_HANDLE;
};
Pass beginPass(VkCommandBuffer c, uint32_t w, uint32_t h, std::vector<Target> color, Target depth = {});

struct Texture {
    Image img;
};
Image loadKtex(Device& d, const Bytes& b);

}  // namespace gfx

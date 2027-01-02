#include "gfx/vk.h"

#include <algorithm>
#include <cstring>

#include "core/math.h"
#ifdef __ANDROID__
#include <android/native_window.h>
#include <vulkan/vulkan_android.h>
#endif

namespace gfx {

void check(VkResult r, const char* what) {
    if (r != VK_SUCCESS) fatal("vulkan %d: %s", int(r), what);
}
static Device* s_dev;
static VKAPI_ATTR VkBool32 VKAPI_CALL onMessage(VkDebugUtilsMessageSeverityFlagBitsEXT sev, VkDebugUtilsMessageTypeFlagsEXT,
                                                const VkDebugUtilsMessengerCallbackDataEXT* d, void*) {
    if (sev >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
        if (sev >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT && s_dev) s_dev->validationErrors++;
        static int n = 0;
        if (n++ < 40) logf("[vk] %s", d->pMessage);
    }
    return VK_FALSE;
}

uint32_t Device::memoryType(uint32_t bits, VkMemoryPropertyFlags want, VkMemoryPropertyFlags avoid) {
    for (int pass = 0; pass < 2; pass++)
        for (uint32_t i = 0; i < memProps.memoryTypeCount; i++) {
            auto f = memProps.memoryTypes[i].propertyFlags;
            if ((bits >> i & 1) && (f & want) == want && (pass || !(f & avoid))) return i;
        }
    fatal("no memory type for %x/%x", bits, want);
}

void Device::init(bool headless, bool validate) {
    s_dev = this;
    VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    ai.pApplicationName = "KESHII";
    ai.apiVersion = VK_API_VERSION_1_3;
    std::vector<const char*> ext, layers;
    if (!headless) {
        ext.push_back("VK_KHR_surface");
#ifdef __ANDROID__
        ext.push_back("VK_KHR_android_surface");
#endif
    }
    if (validate) {
        ext.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
        layers.push_back("VK_LAYER_KHRONOS_validation");
    }
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &ai;
    ici.enabledExtensionCount = uint32_t(ext.size());
    ici.ppEnabledExtensionNames = ext.data();
    ici.enabledLayerCount = uint32_t(layers.size());
    ici.ppEnabledLayerNames = layers.data();
    VK(vkCreateInstance(&ici, nullptr, &inst));
    if (validate) {
        VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        mi.pfnUserCallback = onMessage;
        auto fn = PFN_vkCreateDebugUtilsMessengerEXT(vkGetInstanceProcAddr(inst, "vkCreateDebugUtilsMessengerEXT"));
        if (fn) fn(inst, &mi, nullptr, &messenger);
    }
    uint32_t n = 0;
    vkEnumeratePhysicalDevices(inst, &n, nullptr);
    std::vector<VkPhysicalDevice> pd(n);
    vkEnumeratePhysicalDevices(inst, &n, pd.data());
    if (!n) fatal("no Vulkan device");
    phys = pd[0];
    vkGetPhysicalDeviceProperties(phys, &props);
    vkGetPhysicalDeviceMemoryProperties(phys, &memProps);
    logf("gpu: %s, vulkan %u.%u.%u", props.deviceName, VK_VERSION_MAJOR(props.apiVersion), VK_VERSION_MINOR(props.apiVersion), VK_VERSION_PATCH(props.apiVersion));
    vkGetPhysicalDeviceQueueFamilyProperties(phys, &n, nullptr);
    std::vector<VkQueueFamilyProperties> qf(n);
    vkGetPhysicalDeviceQueueFamilyProperties(phys, &n, qf.data());
    for (family = 0; family < n; family++)
        if ((qf[family].queueFlags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) == (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) break;
    float prio = 1;
    VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    qi.queueFamilyIndex = family;
    qi.queueCount = 1;
    qi.pQueuePriorities = &prio;
    VkPhysicalDeviceVulkan13Features f13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    f13.dynamicRendering = f13.synchronization2 = f13.maintenance4 = VK_TRUE;
    VkPhysicalDeviceVulkan12Features f12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
    f12.pNext = &f13;
    f12.bufferDeviceAddress = f12.descriptorIndexing = f12.runtimeDescriptorArray = f12.descriptorBindingPartiallyBound = VK_TRUE;
    f12.descriptorBindingSampledImageUpdateAfterBind = f12.shaderSampledImageArrayNonUniformIndexing = f12.scalarBlockLayout = f12.hostQueryReset = VK_TRUE;
    f12.descriptorBindingUpdateUnusedWhilePending = VK_TRUE;
    VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    f2.pNext = &f12;
    f2.features.textureCompressionBC = f2.features.samplerAnisotropy = f2.features.independentBlend = VK_TRUE;
    std::vector<const char*> dx;
    if (!headless) dx.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
    VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    di.pNext = &f2;
    di.queueCreateInfoCount = 1;
    di.pQueueCreateInfos = &qi;
    di.enabledExtensionCount = uint32_t(dx.size());
    di.ppEnabledExtensionNames = dx.data();
    VK(vkCreateDevice(phys, &di, nullptr, &dev));
    vkGetDeviceQueue(dev, family, 0, &queue);

    // Samplers: 0 linear clamp, 1 linear repeat aniso, 2 point clamp, 3 linear mirrored.
    for (int i = 0; i < 4; i++) {
        VkSamplerCreateInfo si{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        si.magFilter = si.minFilter = i == 2 ? VK_FILTER_NEAREST : VK_FILTER_LINEAR;
        si.mipmapMode = i == 2 ? VK_SAMPLER_MIPMAP_MODE_NEAREST : VK_SAMPLER_MIPMAP_MODE_LINEAR;
        si.addressModeU = si.addressModeV = si.addressModeW = i == 1 ? VK_SAMPLER_ADDRESS_MODE_REPEAT
                                                             : i == 3 ? VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT
                                                                      : VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        si.maxLod = VK_LOD_CLAMP_NONE;
        si.anisotropyEnable = i == 1;
        si.maxAnisotropy = 16;
        VK(vkCreateSampler(dev, &si, nullptr, &samplers[i]));
    }
    VkDescriptorSetLayoutBinding b[3] = {
        {0, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 3072, VK_SHADER_STAGE_ALL, nullptr},
        {1, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 160, VK_SHADER_STAGE_ALL, nullptr},
        {2, VK_DESCRIPTOR_TYPE_SAMPLER, 4, VK_SHADER_STAGE_ALL, samplers},
    };
    VkDescriptorBindingFlags bf[3] = {
        VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT,
        VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT, 0};
    VkDescriptorSetLayoutBindingFlagsCreateInfo bfi{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO};
    bfi.bindingCount = 3;
    bfi.pBindingFlags = bf;
    VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    li.pNext = &bfi;
    li.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT;
    li.bindingCount = 3;
    li.pBindings = b;
    VK(vkCreateDescriptorSetLayout(dev, &li, nullptr, &setLayout));
    VkDescriptorPoolSize ps[2] = {{VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 3232}, {VK_DESCRIPTOR_TYPE_SAMPLER, 4}};
    VkDescriptorPoolCreateInfo pi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    pi.flags = VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT;
    pi.maxSets = 1;
    pi.poolSizeCount = 2;
    pi.pPoolSizes = ps;
    VK(vkCreateDescriptorPool(dev, &pi, nullptr, &descPool));
    VkDescriptorSetAllocateInfo sa{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    sa.descriptorPool = descPool;
    sa.descriptorSetCount = 1;
    sa.pSetLayouts = &setLayout;
    VK(vkAllocateDescriptorSets(dev, &sa, &set));
    VkPushConstantRange pr{VK_SHADER_STAGE_ALL, 0, 128};
    VkPipelineLayoutCreateInfo pl{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pl.setLayoutCount = 1;
    pl.pSetLayouts = &setLayout;
    pl.pushConstantRangeCount = 1;
    pl.pPushConstantRanges = &pr;
    VK(vkCreatePipelineLayout(dev, &pl, nullptr, &layout));

    Bytes old;
    readFile(g_dataDir + "/pipelines.bin", old);
    VkPipelineCacheCreateInfo pc{VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO};
    // Only reuse a cache written by this exact driver.
    if (old.size() > 32 && !memcmp(old.data() + 8, &props.vendorID, 4) && !memcmp(old.data() + 12, &props.deviceID, 4) &&
        !memcmp(old.data() + 16, props.pipelineCacheUUID, VK_UUID_SIZE)) {
        pc.initialDataSize = old.size();
        pc.pInitialData = old.data();
    }
    VK(vkCreatePipelineCache(dev, &pc, nullptr, &cache));

    for (auto& f : frames) {
        VkCommandPoolCreateInfo cp{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        cp.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
        cp.queueFamilyIndex = family;
        VK(vkCreateCommandPool(dev, &cp, nullptr, &f.pool));
        VkCommandBufferAllocateInfo ca{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        ca.commandPool = f.pool;
        ca.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        ca.commandBufferCount = 2;
        VkCommandBuffer two[2];
        VK(vkAllocateCommandBuffers(dev, &ca, two));
        f.cmd = two[0], f.other = two[1];
        VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, nullptr, VK_FENCE_CREATE_SIGNALED_BIT};
        VK(vkCreateFence(dev, &fi, nullptr, &f.fence));
        VkSemaphoreCreateInfo se{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        VK(vkCreateSemaphore(dev, &se, nullptr, &f.acquired));
        f.ring = buffer(8 << 20, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT, true);
        VkQueryPoolCreateInfo qp{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        qp.queryType = VK_QUERY_TYPE_TIMESTAMP;
        qp.queryCount = 32;
        VK(vkCreateQueryPool(dev, &qp, nullptr, &f.queries));
        vkResetQueryPool(dev, f.queries, 0, 32);
    }
}

void Device::saveCache() {
    size_t n = 0;
    vkGetPipelineCacheData(dev, cache, &n, nullptr);
    Bytes b(n);
    if (n && vkGetPipelineCacheData(dev, cache, &n, b.data()) == VK_SUCCESS) writeFileAtomic(g_dataDir + "/pipelines.bin", b.data(), n);
}

void Device::createSurface(void* window) {
#ifdef __ANDROID__
    VkAndroidSurfaceCreateInfoKHR si{VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR};
    si.window = static_cast<ANativeWindow*>(window);
    VK(vkCreateAndroidSurfaceKHR(inst, &si, nullptr, &surface));
#else
    (void)window;
#endif
}
void Device::destroySwapchain() {
    waitIdle();
    for (auto v : swapViews) vkDestroyImageView(dev, v, nullptr);
    for (auto s : swapDone) vkDestroySemaphore(dev, s, nullptr);
    swapViews.clear(), swapDone.clear(), swapImages.clear();
    if (swap) vkDestroySwapchainKHR(dev, swap, nullptr);
    swap = VK_NULL_HANDLE;
}
void Device::destroySurface() {
    destroySwapchain();
    if (surface) vkDestroySurfaceKHR(inst, surface, nullptr);
    surface = VK_NULL_HANDLE;
}
bool Device::createSwapchain() {
    VkSurfaceCapabilitiesKHR c;
    if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(phys, surface, &c) != VK_SUCCESS) return false;
    if (c.currentExtent.width == 0 || c.currentExtent.height == 0) return false;
    uint32_t n = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(phys, surface, &n, nullptr);
    std::vector<VkSurfaceFormatKHR> f(n);
    vkGetPhysicalDeviceSurfaceFormatsKHR(phys, surface, &n, f.data());
    VkSurfaceFormatKHR pick = f[0];
    for (auto& s : f)
        if (s.format == VK_FORMAT_R8G8B8A8_UNORM && s.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) pick = s;
    destroySwapchain();
    VkSwapchainCreateInfoKHR si{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    si.surface = surface;
    si.minImageCount = std::max(c.minImageCount, 3u);
    if (c.maxImageCount) si.minImageCount = std::min(si.minImageCount, c.maxImageCount);
    si.imageFormat = pick.format;
    si.imageColorSpace = pick.colorSpace;
    // Native panel orientation; the final pass rotates, so the display controller has nothing left to do.
    si.imageExtent = c.currentExtent;
    if (c.currentTransform & (VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR | VK_SURFACE_TRANSFORM_ROTATE_270_BIT_KHR))
        std::swap(si.imageExtent.width, si.imageExtent.height);
    si.imageArrayLayers = 1;
    si.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    si.preTransform = c.currentTransform;
    si.compositeAlpha = (c.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR) ? VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR : VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    si.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    si.clipped = VK_TRUE;
    VkResult r = vkCreateSwapchainKHR(dev, &si, nullptr, &swap);
    if (r != VK_SUCCESS) {
        logf("swapchain: %d", int(r));
        swap = VK_NULL_HANDLE;
        return false;
    }
    swapFmt = pick.format;
    swapExtent = si.imageExtent;
    swapTransform = c.currentTransform;
    vkGetSwapchainImagesKHR(dev, swap, &n, nullptr);
    swapImages.resize(n), swapViews.resize(n), swapDone.resize(n);
    vkGetSwapchainImagesKHR(dev, swap, &n, swapImages.data());
    for (uint32_t i = 0; i < n; i++) {
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image = swapImages[i];
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = swapFmt;
        vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        VK(vkCreateImageView(dev, &vi, nullptr, &swapViews[i]));
        VkSemaphoreCreateInfo se{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        VK(vkCreateSemaphore(dev, &se, nullptr, &swapDone[i]));
    }
    logf("swapchain %ux%u images=%u transform=%x", swapExtent.width, swapExtent.height, n, unsigned(swapTransform));
    return true;
}

Buffer Device::buffer(VkDeviceSize size, VkBufferUsageFlags usage, bool host) {
    Buffer b;
    b.size = size;
    VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bi.size = size;
    bi.usage = usage | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    VK(vkCreateBuffer(dev, &bi, nullptr, &b.h));
    VkMemoryRequirements mr;
    vkGetBufferMemoryRequirements(dev, b.h, &mr);
    VkMemoryAllocateFlagsInfo fi{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO};
    fi.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.pNext = &fi;
    ai.allocationSize = mr.size;
    ai.memoryTypeIndex = memoryType(mr.memoryTypeBits, host ? VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT : VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    VK(vkAllocateMemory(dev, &ai, nullptr, &b.mem));
    VK(vkBindBufferMemory(dev, b.h, b.mem, 0));
    if (host) VK(vkMapMemory(dev, b.mem, 0, VK_WHOLE_SIZE, 0, &b.map));
    VkBufferDeviceAddressInfo da{VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};
    da.buffer = b.h;
    b.addr = vkGetBufferDeviceAddress(dev, &da);
    return b;
}
void Device::destroyBuffer(Buffer& b) {
    if (b.h) vkDestroyBuffer(dev, b.h, nullptr);
    if (b.mem) vkFreeMemory(dev, b.mem, nullptr);
    b = {};
}
static VkImageAspectFlags aspect(VkFormat f) { return f == VK_FORMAT_D32_SFLOAT || f == VK_FORMAT_D16_UNORM ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT; }

Image Device::image(const ImageDesc& d) {
    Image i;
    i.w = d.w, i.hgt = d.h, i.fmt = d.fmt, i.mips = d.mips, i.layers = d.layers, i.samples = d.samples, i.cube = d.cube;
    VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ii.flags = d.cube ? VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT : 0;
    ii.imageType = VK_IMAGE_TYPE_2D;
    ii.format = d.fmt;
    ii.extent = {d.w, d.h, 1};
    ii.mipLevels = d.mips;
    ii.arrayLayers = d.layers;
    ii.samples = d.samples;
    ii.usage = d.usage | (d.transient ? VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT : 0);
    VK(vkCreateImage(dev, &ii, nullptr, &i.h));
    VkMemoryRequirements mr;
    vkGetImageMemoryRequirements(dev, i.h, &mr);
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = mr.size;
    uint32_t mt = ~0u;
    if (d.transient)
        for (uint32_t k = 0; k < memProps.memoryTypeCount; k++)
            if ((mr.memoryTypeBits >> k & 1) && (memProps.memoryTypes[k].propertyFlags & VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT)) mt = k;
    ai.memoryTypeIndex = mt != ~0u ? mt : memoryType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT);
    VK(vkAllocateMemory(dev, &ai, nullptr, &i.mem));
    VK(vkBindImageMemory(dev, i.h, i.mem, 0));
    VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = i.h;
    vi.viewType = d.cube ? VK_IMAGE_VIEW_TYPE_CUBE : VK_IMAGE_VIEW_TYPE_2D;
    vi.format = d.fmt;
    vi.subresourceRange = {aspect(d.fmt), 0, d.mips, 0, d.cube ? d.layers : 1};
    VK(vkCreateImageView(dev, &vi, nullptr, &i.view));
    if ((d.usage & VK_IMAGE_USAGE_SAMPLED_BIT) && d.samples == VK_SAMPLE_COUNT_1_BIT) {
        if (d.cube)
            i.id = nextCube++;
        else if (!free2D.empty())
            i.id = free2D.back(), free2D.pop_back();
        else
            i.id = next2D++;
        VkDescriptorImageInfo di{VK_NULL_HANDLE, i.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w.dstSet = set;
        w.dstBinding = d.cube ? 1 : 0;
        w.dstArrayElement = i.id;
        w.descriptorCount = 1;
        w.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
        w.pImageInfo = &di;
        vkUpdateDescriptorSets(dev, 1, &w, 0, nullptr);
    }
    return i;
}
void Device::destroyImage(Image& i) {
    if (i.id != ~0u && !i.cube) free2D.push_back(i.id);
    if (i.view) vkDestroyImageView(dev, i.view, nullptr);
    if (i.h) vkDestroyImage(dev, i.h, nullptr);
    if (i.mem) vkFreeMemory(dev, i.mem, nullptr);
    i = {};
}
VkImageView Device::mipView(const Image& i, uint32_t mip) {
    VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = i.h;
    vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.format = i.fmt;
    vi.subresourceRange = {aspect(i.fmt), mip, 1, 0, 1};
    VkImageView v;
    VK(vkCreateImageView(dev, &vi, nullptr, &v));
    return v;
}

static VkShaderModule module(VkDevice dev, const uint32_t* code, size_t bytes) {
    VkShaderModuleCreateInfo mi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    mi.codeSize = bytes;
    mi.pCode = code;
    VkShaderModule m;
    VK(vkCreateShaderModule(dev, &mi, nullptr, &m));
    return m;
}
VkPipeline Device::compute(const uint32_t* cs, size_t bytes) {
    VkComputePipelineCreateInfo ci{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    ci.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    ci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    ci.stage.module = module(dev, cs, bytes);
    ci.stage.pName = "main";
    ci.layout = layout;
    VkPipeline p;
    VK(vkCreateComputePipelines(dev, cache, 1, &ci, nullptr, &p));
    vkDestroyShaderModule(dev, ci.stage.module, nullptr);
    return p;
}
VkPipeline Device::graphics(const PipeDesc& d) {
    VkPipelineShaderStageCreateInfo st[2]{};
    VkSpecializationMapEntry me[4];
    for (uint32_t i = 0; i < 4; i++) me[i] = {i, i * 4, 4};
    VkSpecializationInfo sp{uint32_t(d.specCount), me, size_t(d.specCount) * 4, d.spec};
    uint32_t ns = 0;
    st[ns] = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, module(dev, d.vs, d.vsBytes), "main", d.specCount ? &sp : nullptr};
    ns++;
    if (d.fs) {
        st[ns] = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_FRAGMENT_BIT, module(dev, d.fs, d.fsBytes), "main", d.specCount ? &sp : nullptr};
        ns++;
    }
    VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    ia.topology = d.topo;
    VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    vp.viewportCount = vp.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.cullMode = d.cull;
    rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rs.lineWidth = 1;
    VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = d.samples;
    ms.alphaToCoverageEnable = d.alphaToCoverage;
    VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    ds.depthTestEnable = d.depthTest;
    ds.depthWriteEnable = d.depthWrite;
    ds.depthCompareOp = VK_COMPARE_OP_GREATER_OR_EQUAL;
    std::vector<VkPipelineColorBlendAttachmentState> at(d.color.size());
    for (size_t i = 0; i < at.size(); i++) {
        auto& a = at[i];
        a.colorWriteMask = d.colorWrite ? 0xf : 0;
        Blend m = i < d.blend.size() ? d.blend[i] : Blend::Off;
        a.blendEnable = m != Blend::Off;
        a.colorBlendOp = a.alphaBlendOp = VK_BLEND_OP_ADD;
        a.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        a.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        switch (m) {
            case Blend::Alpha: a.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA, a.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; break;
            case Blend::Premul: a.srcColorBlendFactor = VK_BLEND_FACTOR_ONE, a.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; break;
            case Blend::Add:
                a.srcColorBlendFactor = a.dstColorBlendFactor = VK_BLEND_FACTOR_ONE;
                a.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
                break;
            case Blend::Mul:
                a.srcColorBlendFactor = VK_BLEND_FACTOR_DST_COLOR, a.dstColorBlendFactor = VK_BLEND_FACTOR_ZERO;
                a.srcAlphaBlendFactor = VK_BLEND_FACTOR_DST_ALPHA, a.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
                break;
            case Blend::MaxA:
                a.srcColorBlendFactor = a.dstColorBlendFactor = VK_BLEND_FACTOR_ONE;
                a.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
                a.colorBlendOp = a.alphaBlendOp = VK_BLEND_OP_MAX;
                break;
            default: break;
        }
    }
    VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    cb.attachmentCount = uint32_t(at.size());
    cb.pAttachments = at.data();
    VkDynamicState dyn[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dy{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dy.dynamicStateCount = 2;
    dy.pDynamicStates = dyn;
    VkPipelineRenderingCreateInfo ri{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    ri.colorAttachmentCount = uint32_t(d.color.size());
    ri.pColorAttachmentFormats = d.color.data();
    ri.depthAttachmentFormat = d.depth;
    VkGraphicsPipelineCreateInfo gi{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    gi.pNext = &ri;
    gi.flags = d.flags;
    gi.stageCount = ns;
    gi.pStages = st;
    gi.pVertexInputState = &vi;
    gi.pInputAssemblyState = &ia;
    gi.pViewportState = &vp;
    gi.pRasterizationState = &rs;
    gi.pMultisampleState = &ms;
    gi.pDepthStencilState = &ds;
    gi.pColorBlendState = &cb;
    gi.pDynamicState = &dy;
    gi.layout = layout;
    VkPipeline p = VK_NULL_HANDLE;
    VkResult r = vkCreateGraphicsPipelines(dev, cache, 1, &gi, nullptr, &p);
    for (uint32_t i = 0; i < ns; i++) vkDestroyShaderModule(dev, st[i].module, nullptr);
    if (r == VK_ERROR_DEVICE_LOST) check(r, "vkCreateGraphicsPipelines");
    if (r != VK_SUCCESS) logf("the driver refuses a pipeline: %d", int(r));
    return r == VK_SUCCESS ? p : VK_NULL_HANDLE;
}

void Device::immediate(const std::function<void(VkCommandBuffer)>& f) {
    VkCommandPoolCreateInfo cp{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, nullptr, VK_COMMAND_POOL_CREATE_TRANSIENT_BIT, family};
    VkCommandPool pool;
    VK(vkCreateCommandPool(dev, &cp, nullptr, &pool));
    VkCommandBufferAllocateInfo ca{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, nullptr, pool, VK_COMMAND_BUFFER_LEVEL_PRIMARY, 1};
    VkCommandBuffer c;
    VK(vkAllocateCommandBuffers(dev, &ca, &c));
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, nullptr, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT, nullptr};
    VK(vkBeginCommandBuffer(c, &bi));
    f(c);
    VK(vkEndCommandBuffer(c));
    VkCommandBufferSubmitInfo cs{VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO};
    cs.commandBuffer = c;
    VkSubmitInfo2 si{VK_STRUCTURE_TYPE_SUBMIT_INFO_2};
    si.commandBufferInfoCount = 1;
    si.pCommandBufferInfos = &cs;
    VK(vkQueueSubmit2(queue, 1, &si, VK_NULL_HANDLE));
    VK(vkQueueWaitIdle(queue));
    vkDestroyCommandPool(dev, pool, nullptr);
}
void Device::uploadBuffer(Buffer& b, const void* data, VkDeviceSize size) {
    Buffer s = buffer(size, 0, true);
    memcpy(s.map, data, size);
    immediate([&](VkCommandBuffer c) {
        VkBufferCopy r{0, 0, size};
        vkCmdCopyBuffer(c, s.h, b.h, 1, &r);
    });
    destroyBuffer(s);
}
void Device::uploadImage(Image& i, const void* data, VkDeviceSize size, const std::vector<VkBufferImageCopy>& regions) {
    Buffer s = buffer(size, 0, true);
    memcpy(s.map, data, size);
    immediate([&](VkCommandBuffer c) {
        barrier(c, i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_NONE, 0, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, true);
        vkCmdCopyBufferToImage(c, s.h, i.h, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, uint32_t(regions.size()), regions.data());
        barrier(c, i, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
                VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    });
    destroyBuffer(s);
}
Bytes Device::readImage(Image& i, uint32_t bpp) {
    VkDeviceSize size = VkDeviceSize(i.w) * i.hgt * bpp;
    Buffer s = buffer(size, 0, true);
    VkImageLayout old = i.layout;
    immediate([&](VkCommandBuffer c) {
        barrier(c, i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_WRITE_BIT, VK_PIPELINE_STAGE_2_COPY_BIT,
                VK_ACCESS_2_TRANSFER_READ_BIT);
        VkBufferImageCopy r{};
        r.imageSubresource = {aspect(i.fmt), 0, 0, 1};
        r.imageExtent = {i.w, i.hgt, 1};
        vkCmdCopyImageToBuffer(c, i.h, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, s.h, 1, &r);
        barrier(c, i, old == VK_IMAGE_LAYOUT_UNDEFINED ? VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL : old, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT,
                VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_READ_BIT);
        VkMemoryBarrier2 mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2, nullptr, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_HOST_BIT,
                            VK_ACCESS_2_HOST_READ_BIT};
        VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        d.memoryBarrierCount = 1;
        d.pMemoryBarriers = &mb;
        vkCmdPipelineBarrier2(c, &d);
    });
    Bytes out(size);
    memcpy(out.data(), s.map, size);
    destroyBuffer(s);
    return out;
}

bool Device::begin() {
    Frame& f = cur();
    VK(vkWaitForFences(dev, 1, &f.fence, VK_TRUE, UINT64_MAX));
    for (auto& t : f.trash) t();
    f.trash.clear();
    if (f.queryCount > 1) {
        uint64_t t[32];
        if (vkGetQueryPoolResults(dev, f.queries, 0, f.queryCount, sizeof t, t, 8, VK_QUERY_RESULT_64_BIT) == VK_SUCCESS) {
            double k = props.limits.timestampPeriod * 1e-6;
            gpuTimes.clear();
            for (uint32_t i = 1; i < f.queryCount; i++) gpuTimes.push_back({f.queryNames[i], double(t[i] - t[i - 1]) * k});
            gpuMs = 0, gpuTag = f.tag;
            for (auto& [name, ms] : gpuTimes)
                if (name == "end" && swap) lastMs = std::min(lastMs * 1.02 + 0.002, ms), gpuMs += lastMs;       // may contain a wait for the display
                else if (name != "late") gpuMs += ms;
        }
    }
    if (surface) {
        if (!swap && !createSwapchain()) return false;
        VkResult r = vkAcquireNextImageKHR(dev, swap, UINT64_MAX, f.acquired, VK_NULL_HANDLE, &swapIndex);
        if (r == VK_ERROR_OUT_OF_DATE_KHR) {
            createSwapchain();
            return false;
        }
        if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) {
            logf("acquire: %d", int(r));
            return false;
        }
    }
    VK(vkResetFences(dev, 1, &f.fence));
    VK(vkResetCommandPool(dev, f.pool, 0));
    vkResetQueryPool(dev, f.queries, 0, 32);
    f.queryCount = 0;
    f.queryNames.clear();
    f.ringPos = 0;
    record();
    timestamp("begin");
    return true;
}
void Device::record() {
    Frame& f = cur();
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, nullptr, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT, nullptr};
    VK(vkBeginCommandBuffer(f.cmd, &bi));
    vkCmdBindDescriptorSets(f.cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0, 1, &set, 0, nullptr);
    vkCmdBindDescriptorSets(f.cmd, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0, 1, &set, 0, nullptr);
}
void Device::timestamp(const char* name) {
    Frame& f = cur();
    if (f.queryCount >= 32) return;
    vkCmdWriteTimestamp2(f.cmd, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, f.queries, f.queryCount++);
    f.queryNames.push_back(name);
}
void Device::split() {
    if (!swap) return;
    Frame& f = cur();
    timestamp("scene");
    VK(vkEndCommandBuffer(f.cmd));
    VkCommandBufferSubmitInfo cs{VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO};
    cs.commandBuffer = f.cmd;
    VkSubmitInfo2 si{VK_STRUCTURE_TYPE_SUBMIT_INFO_2};
    si.commandBufferInfoCount = 1;
    si.pCommandBufferInfos = &cs;
    VK(vkQueueSubmit2(queue, 1, &si, VK_NULL_HANDLE));
    std::swap(f.cmd, f.other);
    record();
    timestamp("late");
}
bool Device::end() {
    Frame& f = cur();
    f.tag = tag;
    timestamp("end");
    VK(vkEndCommandBuffer(f.cmd));
    VkCommandBufferSubmitInfo cs{VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO};
    cs.commandBuffer = f.cmd;
    VkSubmitInfo2 si{VK_STRUCTURE_TYPE_SUBMIT_INFO_2};
    si.commandBufferInfoCount = 1;
    si.pCommandBufferInfos = &cs;
    VkSemaphoreSubmitInfo wi{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO}, sg{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO};
    if (swap) {
        wi.semaphore = f.acquired;
        wi.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        sg.semaphore = swapDone[swapIndex];
        sg.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
        si.waitSemaphoreInfoCount = si.signalSemaphoreInfoCount = 1;
        si.pWaitSemaphoreInfos = &wi;
        si.pSignalSemaphoreInfos = &sg;
    }
    VK(vkQueueSubmit2(queue, 1, &si, f.fence));
    frameIndex = (frameIndex + 1) % FRAMES;
    if (swap) {
        VkPresentInfoKHR pi{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
        pi.waitSemaphoreCount = 1;
        pi.pWaitSemaphores = &swapDone[swapIndex];
        pi.swapchainCount = 1;
        pi.pSwapchains = &swap;
        pi.pImageIndices = &swapIndex;
        VkResult r = vkQueuePresentKHR(queue, &pi);
        if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) return createSwapchain();
        if (r != VK_SUCCESS) {
            logf("present: %d", int(r));
            return false;
        }
    }
    return true;
}
void* Device::alloc(size_t bytes, VkDeviceAddress& addr, size_t align) {
    Frame& f = cur();
    f.ringPos = (f.ringPos + align - 1) & ~VkDeviceSize(align - 1);
    if (f.ringPos + bytes > f.ring.size) fatal("frame ring exhausted: %zu bytes wanted", bytes);
    addr = f.ring.addr + f.ringPos;
    void* p = static_cast<char*>(f.ring.map) + f.ringPos;
    f.ringPos += bytes;
    return p;
}
VkDeviceAddress Device::push(const void* data, size_t bytes, size_t align) {
    VkDeviceAddress a;
    memcpy(alloc(std::max<size_t>(bytes, 16), a, align), data, bytes);
    return a;
}

void barrier(VkCommandBuffer c, Image& i, VkImageLayout to, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da, bool discard) {
    VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    b.srcStageMask = ss, b.srcAccessMask = sa, b.dstStageMask = ds, b.dstAccessMask = da;
    b.oldLayout = discard ? VK_IMAGE_LAYOUT_UNDEFINED : i.layout;
    b.newLayout = to;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = i.h;
    b.subresourceRange = {aspect(i.fmt), 0, VK_REMAINING_MIP_LEVELS, 0, VK_REMAINING_ARRAY_LAYERS};
    VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    d.imageMemoryBarrierCount = 1;
    d.pImageMemoryBarriers = &b;
    vkCmdPipelineBarrier2(c, &d);
    i.layout = to;
}
void toColor(VkCommandBuffer c, Image& i, bool discard) {
    barrier(c, i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT, discard);
}
void toDepth(VkCommandBuffer c, Image& i, bool discard) {
    barrier(c, i, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
            VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
            VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, discard);
}
void toRead(VkCommandBuffer c, Image& i) {
    bool dep = aspect(i.fmt) == VK_IMAGE_ASPECT_DEPTH_BIT;
    barrier(c, i, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            dep ? VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT : VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            dep ? VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT : VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
            VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
}

Pass beginPass(VkCommandBuffer c, uint32_t w, uint32_t h, std::vector<Target> color, Target depth) {
    VkRenderingAttachmentInfo ca[4], da{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    for (size_t i = 0; i < color.size(); i++) {
        auto& t = color[i];
        ca[i] = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        ca[i].imageView = t.view ? t.view : t.img->view;
        ca[i].imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca[i].loadOp = t.load, ca[i].storeOp = t.store, ca[i].clearValue = t.clear;
        if (t.resolve) {
            ca[i].resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT;
            ca[i].resolveImageView = t.resolve->view;
            ca[i].resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        }
    }
    if (depth.img) {
        da.imageView = depth.img->view;
        da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        da.loadOp = depth.load, da.storeOp = depth.store, da.clearValue = depth.clear;
        if (depth.resolve) {
            da.resolveMode = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT;
            da.resolveImageView = depth.resolve->view;
            da.resolveImageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        }
    }
    VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
    ri.renderArea = {{0, 0}, {w, h}};
    ri.layerCount = 1;
    ri.colorAttachmentCount = uint32_t(color.size());
    ri.pColorAttachments = ca;
    ri.pDepthAttachment = depth.img ? &da : nullptr;
    vkCmdBeginRendering(c, &ri);
    VkViewport v{0, 0, float(w), float(h), 0, 1};
    VkRect2D s{{0, 0}, {w, h}};
    vkCmdSetViewport(c, 0, 1, &v);
    vkCmdSetScissor(c, 0, 1, &s);
    return Pass{c};
}

Image loadKtex(Device& d, const Bytes& b) {
    uint32_t h[8];
    if (b.size() < sizeof h || memcmp(b.data(), "KTEX", 4)) fatal("bad texture");
    memcpy(h, b.data(), sizeof h);
    static const VkFormat F[] = {VK_FORMAT_UNDEFINED, VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R8G8B8A8_SRGB, VK_FORMAT_BC7_UNORM_BLOCK, VK_FORMAT_BC7_SRGB_BLOCK,
                                 VK_FORMAT_BC6H_UFLOAT_BLOCK, VK_FORMAT_BC5_UNORM_BLOCK, VK_FORMAT_BC4_UNORM_BLOCK, VK_FORMAT_R16G16B16A16_SFLOAT, VK_FORMAT_R8_UNORM, VK_FORMAT_R8G8_UNORM};
    uint32_t fmt = h[2], w = h[3], hgt = h[4], mips = h[5], layers = h[6], body = h[7];
    bool bc = fmt >= 3 && fmt <= 7;
    if (bc) w = (w + 3) & ~3u, hgt = (hgt + 3) & ~3u;
    // Block formats stop at the 4x4 mip.
    uint32_t use = mips;
    if (bc)
        while (use > 1 && (std::min(w, hgt) >> (use - 1)) < 4) use--;
    ImageDesc id{w, hgt, F[fmt], VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, use, layers};
    id.cube = layers == 6;
    Image img = d.image(id);
    const uint8_t* tab = b.data() + sizeof h;
    std::vector<VkBufferImageCopy> r;
    for (uint32_t m = 0; m < use; m++) {
        uint32_t o[2];
        memcpy(o, tab + m * 8, 8);
        VkBufferImageCopy c{};
        c.bufferOffset = o[0];
        c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, m, 0, layers};
        c.imageExtent = {std::max(1u, w >> m), std::max(1u, hgt >> m), 1};
        r.push_back(c);
    }
    d.uploadImage(img, tab + mips * 8, body, r);
    return img;
}

void Device::destroy() {
    waitIdle();
    saveCache();
    for (auto& f : frames) {
        for (auto& t : f.trash) t();
        destroyBuffer(f.ring);
        vkDestroyQueryPool(dev, f.queries, nullptr);
        vkDestroySemaphore(dev, f.acquired, nullptr);
        vkDestroyFence(dev, f.fence, nullptr);
        vkDestroyCommandPool(dev, f.pool, nullptr);
    }
    vkDestroyPipelineCache(dev, cache, nullptr);
    vkDestroyPipelineLayout(dev, layout, nullptr);
    vkDestroyDescriptorPool(dev, descPool, nullptr);
    vkDestroyDescriptorSetLayout(dev, setLayout, nullptr);
    for (auto s : samplers) vkDestroySampler(dev, s, nullptr);
    if (surface) destroySurface();
    vkDestroyDevice(dev, nullptr);
    if (messenger) {
        auto fn = PFN_vkDestroyDebugUtilsMessengerEXT(vkGetInstanceProcAddr(inst, "vkDestroyDebugUtilsMessengerEXT"));
        if (fn) fn(inst, messenger, nullptr);
    }
    vkDestroyInstance(inst, nullptr);
    s_dev = nullptr;
}

}  // namespace gfx

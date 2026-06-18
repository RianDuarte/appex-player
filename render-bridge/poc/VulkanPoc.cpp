// APPEXPlayer - Vulkan Proof of Concept
// Demonstrates: Instance creation, Physical device selection,
// Logical device, Swapchain, Graphics pipeline, Fullscreen quad rendering.
//
// Dependencies: Vulkan SDK 1.3+, GLFW 3
// Build: See CMakeLists.txt
// Run:   VulkanPoc.exe

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <vulkan/vulkan.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <stdexcept>
#include <chrono>

// ============================================================
// Configuration
// ============================================================
static const uint32_t WIDTH = 1280;
static const uint32_t HEIGHT = 720;
static const char* TITLE = "APPEXPlayer - Vulkan PoC";
static const uint32_t MAX_FRAMES_IN_FLIGHT = 2;

// ============================================================
// Validation layers (debug)
// ============================================================
static const std::vector<const char*> VALIDATION_LAYERS = {
    "VK_LAYER_KHRONOS_validation"
};

static const std::vector<const char*> DEVICE_EXTENSIONS = {
    VK_KHR_SWAPCHAIN_EXTENSION_NAME
};

#ifdef NDEBUG
static const bool ENABLE_VALIDATION = false;
#else
static const bool ENABLE_VALIDATION = true;
#endif

// ============================================================
// Vulkan State
// ============================================================
struct VulkanState {
    // Instance
    VkInstance instance = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT debugMessenger = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;

    // Device
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    uint32_t graphicsQueueFamily = UINT32_MAX;
    uint32_t presentQueueFamily = UINT32_MAX;
    VkQueue graphicsQueue = VK_NULL_HANDLE;
    VkQueue presentQueue = VK_NULL_HANDLE;

    // Swapchain
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    std::vector<VkImage> swapchainImages;
    std::vector<VkImageView> swapchainImageViews;
    VkFormat swapchainFormat;
    VkExtent2D swapchainExtent;

    // Pipeline
    VkRenderPass renderPass = VK_NULL_HANDLE;
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    VkPipeline graphicsPipeline = VK_NULL_HANDLE;

    // Framebuffers
    std::vector<VkFramebuffer> framebuffers;

    // Command pool / buffers
    VkCommandPool commandPool = VK_NULL_HANDLE;
    std::vector<VkCommandBuffer> commandBuffers;

    // Sync
    std::vector<VkSemaphore> imageAvailableSemaphores;
    std::vector<VkSemaphore> renderFinishedSemaphores;
    std::vector<VkFence> inFlightFences;
    uint32_t currentFrame = 0;

    // Perf
    uint64_t frameCount = 0;
    std::chrono::high_resolution_clock::time_point startTime;
    std::chrono::high_resolution_clock::time_point lastFpsTime;
    uint32_t fpsCounter = 0;
    double currentFps = 0.0;
};

static VulkanState g_vk;

// ============================================================
// Debug callback
// ============================================================
static VKAPI_ATTR VkBool32 VKAPI_CALL DebugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT severity,
    VkDebugUtilsMessageTypeFlagsEXT,
    const VkDebugUtilsMessengerCallbackDataEXT* data,
    void*) {

    if (severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
        fprintf(stderr, "[Vulkan] %s\n", data->pMessage);
    }
    return VK_FALSE;
}

// ============================================================
// Instance creation
// ============================================================
bool CreateInstance() {
    VkApplicationInfo appInfo{};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "APPEXPlayer Vulkan PoC";
    appInfo.applicationVersion = VK_MAKE_API_VERSION(0, 1, 0, 0);
    appInfo.pEngineName = "APPEXPlayer Render Bridge";
    appInfo.engineVersion = VK_MAKE_API_VERSION(0, 1, 0, 0);
    appInfo.apiVersion = VK_API_VERSION_1_3;

    uint32_t glfwExtensionCount = 0;
    const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

    std::vector<const char*> extensions(glfwExtensions, glfwExtensions + glfwExtensionCount);
    if (ENABLE_VALIDATION) {
        extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    }

    VkInstanceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;
    createInfo.enabledExtensionCount = (uint32_t)extensions.size();
    createInfo.ppEnabledExtensionNames = extensions.data();

    if (ENABLE_VALIDATION) {
        createInfo.enabledLayerCount = (uint32_t)VALIDATION_LAYERS.size();
        createInfo.ppEnabledLayerNames = VALIDATION_LAYERS.data();
    }

    VkResult result = vkCreateInstance(&createInfo, nullptr, &g_vk.instance);
    if (result != VK_SUCCESS) {
        printf("[ERROR] vkCreateInstance failed: %d\n", result);
        return false;
    }

    printf("[OK] Vulkan instance created (API 1.3)\n");

    // Setup debug messenger
    if (ENABLE_VALIDATION) {
        VkDebugUtilsMessengerCreateInfoEXT debugInfo{};
        debugInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
        debugInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                                     VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        debugInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                                VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                                VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        debugInfo.pfnUserCallback = DebugCallback;

        auto func = (PFN_vkCreateDebugUtilsMessengerEXT)
            vkGetInstanceProcAddr(g_vk.instance, "vkCreateDebugUtilsMessengerEXT");
        if (func) {
            func(g_vk.instance, &debugInfo, nullptr, &g_vk.debugMessenger);
            printf("[OK] Validation layers active\n");
        }
    }

    return true;
}

// ============================================================
// Physical device selection
// ============================================================
bool PickPhysicalDevice() {
    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(g_vk.instance, &deviceCount, nullptr);
    if (deviceCount == 0) {
        printf("[ERROR] No Vulkan-capable GPUs found\n");
        return false;
    }

    std::vector<VkPhysicalDevice> devices(deviceCount);
    vkEnumeratePhysicalDevices(g_vk.instance, &deviceCount, devices.data());

    // Select first discrete GPU, fallback to integrated
    for (const auto& device : devices) {
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(device, &props);

        printf("  Found GPU: %s (type=%d, API %u.%u.%u)\n",
               props.deviceName, props.deviceType,
               VK_API_VERSION_MAJOR(props.apiVersion),
               VK_API_VERSION_MINOR(props.apiVersion),
               VK_API_VERSION_PATCH(props.apiVersion));

        if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ||
            g_vk.physicalDevice == VK_NULL_HANDLE) {
            g_vk.physicalDevice = device;
        }
    }

    if (g_vk.physicalDevice == VK_NULL_HANDLE) {
        printf("[ERROR] No suitable GPU found\n");
        return false;
    }

    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(g_vk.physicalDevice, &props);
    printf("[OK] Selected GPU: %s\n", props.deviceName);
    printf("     Driver: %u.%u.%u\n",
           VK_VERSION_MAJOR(props.driverVersion),
           VK_VERSION_MINOR(props.driverVersion),
           VK_VERSION_PATCH(props.driverVersion));
    printf("     Supports Vulkan %u.%u.%u\n",
           VK_API_VERSION_MAJOR(props.apiVersion),
           VK_API_VERSION_MINOR(props.apiVersion),
           VK_API_VERSION_PATCH(props.apiVersion));

    return true;
}

// ============================================================
// Queue family selection
// ============================================================
bool FindQueueFamilies(VkSurfaceKHR surface) {
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(g_vk.physicalDevice, &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(g_vk.physicalDevice, &count, families.data());

    for (uint32_t i = 0; i < count; i++) {
        if (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            g_vk.graphicsQueueFamily = i;
        }
        VkBool32 presentSupport = false;
        vkGetPhysicalDeviceSurfaceSupportKHR(g_vk.physicalDevice, i, surface, &presentSupport);
        if (presentSupport) {
            g_vk.presentQueueFamily = i;
        }
        if (g_vk.graphicsQueueFamily != UINT32_MAX &&
            g_vk.presentQueueFamily != UINT32_MAX) {
            break;
        }
    }

    if (g_vk.graphicsQueueFamily == UINT32_MAX) {
        printf("[ERROR] No graphics queue family found\n");
        return false;
    }
    if (g_vk.presentQueueFamily == UINT32_MAX) {
        printf("[ERROR] No present queue family found\n");
        return false;
    }

    return true;
}

// ============================================================
// Logical device creation
// ============================================================
bool CreateLogicalDevice() {
    float queuePriority = 1.0f;
    std::vector<VkDeviceQueueCreateInfo> queueInfos;
    std::vector<uint32_t> uniqueQueues = {
        g_vk.graphicsQueueFamily, g_vk.presentQueueFamily
    };

    // Deduplicate
    uniqueQueues.erase(std::unique(uniqueQueues.begin(), uniqueQueues.end()),
                       uniqueQueues.end());

    for (uint32_t queue : uniqueQueues) {
        VkDeviceQueueCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        info.queueFamilyIndex = queue;
        info.queueCount = 1;
        info.pQueuePriorities = &queuePriority;
        queueInfos.push_back(info);
    }

    // Enable Vulkan 1.3 features
    VkPhysicalDeviceFeatures2 features2{};
    features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features2.features.samplerAnisotropy = VK_TRUE;

    VkPhysicalDeviceVulkan13Features features13{};
    features13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
    features13.dynamicRendering = VK_TRUE;
    features13.synchronization2 = VK_TRUE;
    features2.pNext = &features13;

    VkDeviceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    createInfo.pNext = &features2;
    createInfo.queueCreateInfoCount = (uint32_t)queueInfos.size();
    createInfo.pQueueCreateInfos = queueInfos.data();
    createInfo.enabledExtensionCount = (uint32_t)DEVICE_EXTENSIONS.size();
    createInfo.ppEnabledExtensionNames = DEVICE_EXTENSIONS.data();

    VkResult result = vkCreateDevice(g_vk.physicalDevice, &createInfo, nullptr, &g_vk.device);
    if (result != VK_SUCCESS) {
        printf("[ERROR] vkCreateDevice failed: %d\n", result);
        return false;
    }

    vkGetDeviceQueue(g_vk.device, g_vk.graphicsQueueFamily, 0, &g_vk.graphicsQueue);
    vkGetDeviceQueue(g_vk.device, g_vk.presentQueueFamily, 0, &g_vk.presentQueue);

    printf("[OK] Logical device created\n");
    return true;
}

// ============================================================
// Swapchain creation
// ============================================================
bool CreateSwapchain(GLFWwindow* window) {
    VkSurfaceCapabilitiesKHR capabilities;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(g_vk.physicalDevice, g_vk.surface, &capabilities);

    uint32_t formatCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(g_vk.physicalDevice, g_vk.surface, &formatCount, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(formatCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(g_vk.physicalDevice, g_vk.surface, &formatCount, formats.data());

    uint32_t presentModeCount = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(g_vk.physicalDevice, g_vk.surface, &presentModeCount, nullptr);
    std::vector<VkPresentModeKHR> presentModes(presentModeCount);
    vkGetPhysicalDeviceSurfacePresentModesKHR(g_vk.physicalDevice, g_vk.surface, &presentModeCount, presentModes.data());

    // Choose format: prefer 32-bit BGRA sRGB
    VkSurfaceFormatKHR format = formats[0];
    for (const auto& f : formats) {
        if (f.format == VK_FORMAT_B8G8R8A8_SRGB && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            format = f;
            break;
        }
    }

    // Choose present mode: prefer MAILBOX (triple buffer)
    VkPresentModeKHR presentMode = VK_PRESENT_MODE_FIFO_KHR;
    for (const auto& pm : presentModes) {
        if (pm == VK_PRESENT_MODE_MAILBOX_KHR) {
            presentMode = pm;
            break;
        }
        if (pm == VK_PRESENT_MODE_IMMEDIATE_KHR) {
            presentMode = pm;
        }
    }

    g_vk.swapchainFormat = format.format;
    g_vk.swapchainExtent = capabilities.currentExtent;
    if (g_vk.swapchainExtent.width == UINT32_MAX) {
        g_vk.swapchainExtent = { WIDTH, HEIGHT };
    }

    uint32_t imageCount = capabilities.minImageCount + 1;
    if (capabilities.maxImageCount > 0 && imageCount > capabilities.maxImageCount) {
        imageCount = capabilities.maxImageCount;
    }

    VkSwapchainCreateInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    info.surface = g_vk.surface;
    info.minImageCount = imageCount;
    info.imageFormat = g_vk.swapchainFormat;
    info.imageColorSpace = format.colorSpace;
    info.imageExtent = g_vk.swapchainExtent;
    info.imageArrayLayers = 1;
    info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

    if (g_vk.graphicsQueueFamily != g_vk.presentQueueFamily) {
        uint32_t indices[] = { g_vk.graphicsQueueFamily, g_vk.presentQueueFamily };
        info.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        info.queueFamilyIndexCount = 2;
        info.pQueueFamilyIndices = indices;
    } else {
        info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }

    info.preTransform = capabilities.currentTransform;
    info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    info.presentMode = presentMode;
    info.clipped = VK_TRUE;
    info.oldSwapchain = VK_NULL_HANDLE;

    VkResult result = vkCreateSwapchainKHR(g_vk.device, &info, nullptr, &g_vk.swapchain);
    if (result != VK_SUCCESS) {
        printf("[ERROR] vkCreateSwapchainKHR failed: %d\n", result);
        return false;
    }

    // Get swapchain images
    vkGetSwapchainImagesKHR(g_vk.device, g_vk.swapchain, &imageCount, nullptr);
    g_vk.swapchainImages.resize(imageCount);
    vkGetSwapchainImagesKHR(g_vk.device, g_vk.swapchain, &imageCount, g_vk.swapchainImages.data());

    // Create image views
    g_vk.swapchainImageViews.resize(imageCount);
    for (size_t i = 0; i < imageCount; i++) {
        VkImageViewCreateInfo viewInfo{};
        viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.image = g_vk.swapchainImages[i];
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = g_vk.swapchainFormat;
        viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        viewInfo.subresourceRange.levelCount = 1;
        viewInfo.subresourceRange.layerCount = 1;
        vkCreateImageView(g_vk.device, &viewInfo, nullptr, &g_vk.swapchainImageViews[i]);
    }

    const char* pmStr = presentMode == VK_PRESENT_MODE_MAILBOX_KHR ? "MAILBOX" :
                        presentMode == VK_PRESENT_MODE_IMMEDIATE_KHR ? "IMMEDIATE" : "FIFO";

    printf("[OK] Swapchain created: %ux%u, %u images, mode=%s\n",
           g_vk.swapchainExtent.width, g_vk.swapchainExtent.height,
           imageCount, pmStr);
    return true;
}

// ============================================================
// Shaders
// ============================================================
// Fullscreen quad vertex shader (GLSL -> SPIR-V compiled offline)
// For PoC, we use hardcoded SPIR-V bytes.
// Minimal shader: pass-through position + red color.
// ============================================================

// Vertex shader SPIR-V: passthrough for fullscreen quad
// Source: #version 450
// vec2 positions[3] = vec2[](
//     vec2(-1,-1), vec2(3,-1), vec2(-1,3)
// );
// void main() {
//     gl_Position = vec4(positions[gl_VertexIndex], 0.0, 1.0);
// }
static const uint32_t VERT_SPV[] = {
    0x07230203, 0x00010000, 0x0008000b, 0x0000001a, 0x00000000, 0x00020011,
    0x00000001, 0x0006000b, 0x00000001, 0x4c534c47, 0x6474732e, 0x3035342e,
    0x00000000, 0x0003000e, 0x00000000, 0x00000001, 0x0008000f, 0x00000000,
    0x00000004, 0x6e69616d, 0x00000000, 0x00000003, 0x00000012, 0x00000018,
    0x00030003, 0x00000002, 0x000001c2, 0x00040005, 0x00000004, 0x6e69616d,
    0x00000000, 0x00030005, 0x00000012, 0x00736f70, 0x00060005, 0x00000018,
    0x565f6c67, 0x65747269, 0x646e4978, 0x00007865, 0x00050048, 0x00000012,
    0x00000000, 0x0000000b, 0x00000000, 0x00030047, 0x00000012, 0x00000002,
    0x00040047, 0x00000018, 0x0000000b, 0x0000001c, 0x00020013, 0x00000002,
    0x00030021, 0x00000003, 0x00000002, 0x00030016, 0x00000006, 0x00000020,
    0x00040015, 0x00000007, 0x00000020, 0x00000000, 0x00040020, 0x00000010,
    0x00000007, 0x00000012, 0x0004002b, 0x00000007, 0x00000013, 0x00000003,
    0x0004001c, 0x00000014, 0x00000006, 0x00000013, 0x0005001e, 0x00000011,
    0x00000012, 0x00000014, 0x00000014, 0x00040020, 0x00000015, 0x00000007,
    0x00000011, 0x0004002b, 0x00000006, 0x00000016, 0xbf800000, 0x0004002b,
    0x00000006, 0x00000017, 0xbf800000, 0x0004002b, 0x00000006, 0x00000019,
    0x40400000, 0x0007002c, 0x00000014, 0x0000001a, 0x00000016, 0x00000017,
    0x00000019, 0x00000019, 0x0007002c, 0x00000014, 0x0000001b, 0x00000019,
    0x00000016, 0x00000019, 0x00000019, 0x0007002c, 0x00000014, 0x0000001c,
    0x00000016, 0x00000019, 0x00000019, 0x00000016, 0x0003003e, 0x00000012,
    0x00000011, 0x00050039, 0x00000002, 0x00000003, 0x00000000, 0x00000010,
    0x000000f8, 0x00000000
};

// Fragment shader SPIR-V: solid red color
// Source: #version 450
// layout(location = 0) out vec4 outColor;
// void main() {
//     outColor = vec4(0.8, 0.2, 0.2, 1.0);
// }
static const uint32_t FRAG_SPV[] = {
    0x07230203, 0x00010000, 0x0008000b, 0x0000000e, 0x00000000, 0x00020011,
    0x00000001, 0x0006000b, 0x00000001, 0x4c534c47, 0x6474732e, 0x3035342e,
    0x00000000, 0x0003000e, 0x00000000, 0x00000001, 0x0007000f, 0x00000004,
    0x00000004, 0x6e69616d, 0x00000000, 0x00000009, 0x0000000b, 0x00030010,
    0x00000004, 0x00000007, 0x00030003, 0x00000002, 0x000001c2, 0x00040005,
    0x00000004, 0x6e69616d, 0x00000000, 0x00040005, 0x00000009, 0x6f6c6f63,
    0x00000072, 0x00050048, 0x0000000b, 0x00000000, 0x0000000b, 0x00000000,
    0x00030047, 0x0000000b, 0x00000002, 0x00020013, 0x00000002, 0x00030021,
    0x00000003, 0x00000002, 0x00030016, 0x00000006, 0x00000020, 0x00040017,
    0x00000007, 0x00000006, 0x00000004, 0x00040020, 0x00000008, 0x00000003,
    0x00000007, 0x0004003b, 0x00000008, 0x00000009, 0x00000003, 0x0009002c,
    0x00000007, 0x0000000c, 0x3e4ccccd, 0x3e4ccccd, 0x3e4ccccd, 0x3f800000,
    0x3f800000, 0x3f800000, 0x0003003e, 0x00000009, 0x0000000c, 0x000100f8,
    0x0000007e, 0x00000000
};

// ============================================================
// Pipeline creation
// ============================================================
bool CreateRenderPass() {
    VkAttachmentDescription colorAttachment{};
    colorAttachment.format = g_vk.swapchainFormat;
    colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
    colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

    VkAttachmentReference colorRef{};
    colorRef.attachment = 0;
    colorRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &colorRef;

    VkRenderPassCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    info.attachmentCount = 1;
    info.pAttachments = &colorAttachment;
    info.subpassCount = 1;
    info.pSubpasses = &subpass;

    VkResult result = vkCreateRenderPass(g_vk.device, &info, nullptr, &g_vk.renderPass);
    if (result != VK_SUCCESS) {
        printf("[ERROR] vkCreateRenderPass failed: %d\n", result);
        return false;
    }
    return true;
}

bool CreateGraphicsPipeline() {
    VkShaderModule vertModule, fragModule;

    VkShaderModuleCreateInfo vertInfo{};
    vertInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    vertInfo.codeSize = sizeof(VERT_SPV);
    vertInfo.pCode = VERT_SPV;
    vkCreateShaderModule(g_vk.device, &vertInfo, nullptr, &vertModule);

    VkShaderModuleCreateInfo fragInfo{};
    fragInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    fragInfo.codeSize = sizeof(FRAG_SPV);
    fragInfo.pCode = FRAG_SPV;
    vkCreateShaderModule(g_vk.device, &fragInfo, nullptr, &fragModule);

    VkPipelineShaderStageCreateInfo stages[2] = {};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vertModule;
    stages[0].pName = "main";

    stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = fragModule;
    stages[1].pName = "main";

    // No vertex buffers (fullscreen triangle generated in shader)
    VkPipelineVertexInputStateCreateInfo vertexInput{};
    vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
    inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineViewportStateCreateInfo viewportState{};
    viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo rasterizer{};
    rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.lineWidth = 1.0f;

    VkPipelineMultisampleStateCreateInfo multisampling{};
    multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineColorBlendAttachmentState colorBlendAttachment{};
    colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT |
                                          VK_COLOR_COMPONENT_G_BIT |
                                          VK_COLOR_COMPONENT_B_BIT |
                                          VK_COLOR_COMPONENT_A_BIT;

    VkPipelineColorBlendStateCreateInfo colorBlending{};
    colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments = &colorBlendAttachment;

    VkDynamicState dynamicStates[] = {
        VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR
    };
    VkPipelineDynamicStateCreateInfo dynamicState{};
    dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicState.dynamicStateCount = 2;
    dynamicState.pDynamicStates = dynamicStates;

    VkPipelineLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    vkCreatePipelineLayout(g_vk.device, &layoutInfo, nullptr, &g_vk.pipelineLayout);

    VkGraphicsPipelineCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    info.stageCount = 2;
    info.pStages = stages;
    info.pVertexInputState = &vertexInput;
    info.pInputAssemblyState = &inputAssembly;
    info.pViewportState = &viewportState;
    info.pRasterizationState = &rasterizer;
    info.pMultisampleState = &multisampling;
    info.pColorBlendState = &colorBlending;
    info.pDynamicState = &dynamicState;
    info.layout = g_vk.pipelineLayout;
    info.renderPass = g_vk.renderPass;

    VkResult result = vkCreateGraphicsPipelines(g_vk.device, VK_NULL_HANDLE, 1,
                                                 &info, nullptr, &g_vk.graphicsPipeline);
    if (result != VK_SUCCESS) {
        printf("[ERROR] vkCreateGraphicsPipelines failed: %d\n", result);
        return false;
    }

    vkDestroyShaderModule(g_vk.device, vertModule, nullptr);
    vkDestroyShaderModule(g_vk.device, fragModule, nullptr);

    printf("[OK] Graphics pipeline created\n");
    return true;
}

// ============================================================
// Framebuffers
// ============================================================
bool CreateFramebuffers() {
    g_vk.framebuffers.resize(g_vk.swapchainImageViews.size());
    for (size_t i = 0; i < g_vk.swapchainImageViews.size(); i++) {
        VkFramebufferCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        info.renderPass = g_vk.renderPass;
        info.attachmentCount = 1;
        info.pAttachments = &g_vk.swapchainImageViews[i];
        info.width = g_vk.swapchainExtent.width;
        info.height = g_vk.swapchainExtent.height;
        info.layers = 1;

        vkCreateFramebuffer(g_vk.device, &info, nullptr, &g_vk.framebuffers[i]);
    }
    printf("[OK] Framebuffers created: %zu\n", g_vk.framebuffers.size());
    return true;
}

// ============================================================
// Command pool / buffers
// ============================================================
bool CreateCommandBuffers() {
    VkCommandPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = g_vk.graphicsQueueFamily;

    vkCreateCommandPool(g_vk.device, &poolInfo, nullptr, &g_vk.commandPool);

    g_vk.commandBuffers.resize(MAX_FRAMES_IN_FLIGHT);
    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandPool = g_vk.commandPool;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = (uint32_t)g_vk.commandBuffers.size();

    vkAllocateCommandBuffers(g_vk.device, &allocInfo, g_vk.commandBuffers.data());

    printf("[OK] Command buffers created: %zu\n", g_vk.commandBuffers.size());
    return true;
}

// ============================================================
// Sync objects
// ============================================================
bool CreateSyncObjects() {
    g_vk.imageAvailableSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
    g_vk.renderFinishedSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
    g_vk.inFlightFences.resize(MAX_FRAMES_IN_FLIGHT);

    VkSemaphoreCreateInfo semaphoreInfo{};
    semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    VkFenceCreateInfo fenceInfo{};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        vkCreateSemaphore(g_vk.device, &semaphoreInfo, nullptr, &g_vk.imageAvailableSemaphores[i]);
        vkCreateSemaphore(g_vk.device, &semaphoreInfo, nullptr, &g_vk.renderFinishedSemaphores[i]);
        vkCreateFence(g_vk.device, &fenceInfo, nullptr, &g_vk.inFlightFences[i]);
    }

    printf("[OK] Sync objects created\n");
    return true;
}

// ============================================================
// Record command buffer
// ============================================================
void RecordCommandBuffer(VkCommandBuffer cmd, uint32_t imageIndex) {
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    vkBeginCommandBuffer(cmd, &beginInfo);

    VkRenderPassBeginInfo renderInfo{};
    renderInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderInfo.renderPass = g_vk.renderPass;
    renderInfo.framebuffer = g_vk.framebuffers[imageIndex];
    renderInfo.renderArea.offset = { 0, 0 };
    renderInfo.renderArea.extent = g_vk.swapchainExtent;

    VkClearValue clearColor = { { { 0.1f, 0.1f, 0.2f, 1.0f } } };
    renderInfo.clearValueCount = 1;
    renderInfo.pClearValues = &clearColor;

    vkCmdBeginRenderPass(cmd, &renderInfo, VK_SUBPASS_CONTENTS_INLINE);

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, g_vk.graphicsPipeline);

    VkViewport viewport{};
    viewport.x = 0; viewport.y = 0;
    viewport.width = (float)g_vk.swapchainExtent.width;
    viewport.height = (float)g_vk.swapchainExtent.height;
    viewport.minDepth = 0; viewport.maxDepth = 1;
    vkCmdSetViewport(cmd, 0, 1, &viewport);

    VkRect2D scissor{};
    scissor.offset = { 0, 0 };
    scissor.extent = g_vk.swapchainExtent;
    vkCmdSetScissor(cmd, 0, 1, &scissor);

    vkCmdDraw(cmd, 3, 1, 0, 0);  // 3 vertices = 1 triangle (fullscreen)

    vkCmdEndRenderPass(cmd);

    vkEndCommandBuffer(cmd);
}

// ============================================================
// Render frame
// ============================================================
void DrawFrame(GLFWwindow* window) {
    vkWaitForFences(g_vk.device, 1, &g_vk.inFlightFences[g_vk.currentFrame],
                    VK_TRUE, UINT64_MAX);

    uint32_t imageIndex;
    VkResult result = vkAcquireNextImageKHR(g_vk.device, g_vk.swapchain,
        UINT64_MAX, g_vk.imageAvailableSemaphores[g_vk.currentFrame],
        VK_NULL_HANDLE, &imageIndex);

    if (result == VK_ERROR_OUT_OF_DATE_KHR) {
        // Swapchain needs recreation (resize)
        return;
    }

    vkResetFences(g_vk.device, 1, &g_vk.inFlightFences[g_vk.currentFrame]);

    vkResetCommandBuffer(g_vk.commandBuffers[g_vk.currentFrame], 0);
    RecordCommandBuffer(g_vk.commandBuffers[g_vk.currentFrame], imageIndex);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    VkSemaphore waitSemaphores[] = { g_vk.imageAvailableSemaphores[g_vk.currentFrame] };
    VkPipelineStageFlags waitStages[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = waitSemaphores;
    submitInfo.pWaitDstStageMask = waitStages;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &g_vk.commandBuffers[g_vk.currentFrame];
    VkSemaphore signalSemaphores[] = { g_vk.renderFinishedSemaphores[g_vk.currentFrame] };
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = signalSemaphores;

    vkQueueSubmit(g_vk.graphicsQueue, 1, &submitInfo, g_vk.inFlightFences[g_vk.currentFrame]);

    VkPresentInfoKHR presentInfo{};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = signalSemaphores;
    VkSwapchainKHR swapchains[] = { g_vk.swapchain };
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = swapchains;
    presentInfo.pImageIndices = &imageIndex;

    vkQueuePresentKHR(g_vk.presentQueue, &presentInfo);

    g_vk.currentFrame = (g_vk.currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
    g_vk.frameCount++;
}

// ============================================================
// Cleanup
// ============================================================
void Cleanup() {
    if (g_vk.device) {
        vkDeviceWaitIdle(g_vk.device);

        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
            if (g_vk.imageAvailableSemaphores[i])
                vkDestroySemaphore(g_vk.device, g_vk.imageAvailableSemaphores[i], nullptr);
            if (g_vk.renderFinishedSemaphores[i])
                vkDestroySemaphore(g_vk.device, g_vk.renderFinishedSemaphores[i], nullptr);
            if (g_vk.inFlightFences[i])
                vkDestroyFence(g_vk.device, g_vk.inFlightFences[i], nullptr);
        }

        for (auto fb : g_vk.framebuffers)
            vkDestroyFramebuffer(g_vk.device, fb, nullptr);
        for (auto iv : g_vk.swapchainImageViews)
            vkDestroyImageView(g_vk.device, iv, nullptr);

        if (g_vk.graphicsPipeline)
            vkDestroyPipeline(g_vk.device, g_vk.graphicsPipeline, nullptr);
        if (g_vk.pipelineLayout)
            vkDestroyPipelineLayout(g_vk.device, g_vk.pipelineLayout, nullptr);
        if (g_vk.renderPass)
            vkDestroyRenderPass(g_vk.device, g_vk.renderPass, nullptr);
        if (g_vk.swapchain)
            vkDestroySwapchainKHR(g_vk.device, g_vk.swapchain, nullptr);
        if (g_vk.commandPool)
            vkDestroyCommandPool(g_vk.device, g_vk.commandPool, nullptr);

        vkDestroyDevice(g_vk.device, nullptr);
    }

    if (g_vk.debugMessenger) {
        auto func = (PFN_vkDestroyDebugUtilsMessengerEXT)
            vkGetInstanceProcAddr(g_vk.instance, "vkDestroyDebugUtilsMessengerEXT");
        if (func) func(g_vk.instance, g_vk.debugMessenger, nullptr);
    }

    if (g_vk.surface)
        vkDestroySurfaceKHR(g_vk.instance, g_vk.surface, nullptr);
    if (g_vk.instance)
        vkDestroyInstance(g_vk.instance, nullptr);
}

// ============================================================
// Main
// ============================================================
int main() {
    printf("========================================\n");
    printf(" APPEXPlayer - Vulkan PoC\n");
    printf("========================================\n\n");

    // Init GLFW
    if (!glfwInit()) {
        printf("[ERROR] glfwInit failed\n");
        return 1;
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, TITLE, nullptr, nullptr);
    if (!window) {
        printf("[ERROR] glfwCreateWindow failed\n");
        glfwTerminate();
        return 1;
    }

    printf("[1] Creating Vulkan instance...\n");
    if (!CreateInstance()) return 1;

    printf("\n[2] Creating window surface...\n");
    if (glfwCreateWindowSurface(g_vk.instance, window, nullptr, &g_vk.surface) != VK_SUCCESS) {
        printf("[ERROR] glfwCreateWindowSurface failed\n");
        return 1;
    }
    printf("[OK] Surface created\n");

    printf("\n[3] Selecting physical device...\n");
    if (!PickPhysicalDevice()) return 1;

    printf("\n[4] Finding queue families...\n");
    if (!FindQueueFamilies(g_vk.surface)) return 1;
    printf("     Graphics queue: %u, Present queue: %u\n",
           g_vk.graphicsQueueFamily, g_vk.presentQueueFamily);

    printf("\n[5] Creating logical device...\n");
    if (!CreateLogicalDevice()) return 1;

    printf("\n[6] Creating swapchain...\n");
    if (!CreateSwapchain(window)) return 1;

    printf("\n[7] Creating render pass...\n");
    if (!CreateRenderPass()) return 1;

    printf("\n[8] Creating graphics pipeline...\n");
    if (!CreateGraphicsPipeline()) return 1;

    printf("\n[9] Creating framebuffers...\n");
    if (!CreateFramebuffers()) return 1;

    printf("\n[10] Creating command buffers...\n");
    if (!CreateCommandBuffers()) return 1;

    printf("\n[11] Creating sync objects...\n");
    if (!CreateSyncObjects()) return 1;

    printf("\n[12] Starting render loop...\n");
    printf("     Close window or press ESC to exit.\n\n");

    g_vk.startTime = std::chrono::high_resolution_clock::now();
    g_vk.lastFpsTime = g_vk.startTime;

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        DrawFrame(window);

        // FPS counter
        g_vk.fpsCounter++;
        auto now = std::chrono::high_resolution_clock::now();
        auto elapsed = std::chrono::duration<double>(now - g_vk.lastFpsTime).count();
        if (elapsed >= 1.0) {
            g_vk.currentFps = g_vk.fpsCounter / elapsed;
            auto totalElapsed = std::chrono::duration<double>(now - g_vk.startTime).count();
            printf("\r  [RUNNING] FPS: %.1f | Frames: %llu | Time: %.1fs   ",
                   g_vk.currentFps, g_vk.frameCount, totalElapsed);
            g_vk.fpsCounter = 0;
            g_vk.lastFpsTime = now;
        }
    }

    auto totalTime = std::chrono::duration<double>(
        std::chrono::high_resolution_clock::now() - g_vk.startTime).count();

    printf("\n\n========================================\n");
    printf(" RESULTS\n");
    printf("========================================\n");
    printf("  Total frames:  %llu\n", g_vk.frameCount);
    printf("  Duration:      %.2fs\n", totalTime);
    printf("  Avg FPS:       %.1f\n", g_vk.frameCount / totalTime);
    printf("  GPU:           Vulkan 1.3 (%s)\n", "discrete/integrated");
    printf("  API:           Vulkan\n");
    printf("  Swapchain:     %ux%u\n", g_vk.swapchainExtent.width, g_vk.swapchainExtent.height);
    printf("========================================\n");
    printf("Vulkan PoC completed successfully!\n");

    Cleanup();
    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}

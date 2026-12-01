#include "AndroidVulkanSurface.h"

namespace RHI::Android {

VkResult createAndroidSurface(PFN_vkGetInstanceProcAddr getInstanceProcAddr,
                              VkInstance instance,
                              ANativeWindow* window,
                              const VkAllocationCallbacks* allocator,
                              VkSurfaceKHR* outSurface) {
    if (outSurface) *outSurface = VK_NULL_HANDLE;
    if (getInstanceProcAddr == nullptr || instance == VK_NULL_HANDLE ||
        window == nullptr || outSurface == nullptr) {
        return VK_ERROR_INITIALIZATION_FAILED;
    }

    const auto createSurface =
        reinterpret_cast<PFN_vkCreateAndroidSurfaceKHR>(
            getInstanceProcAddr(instance, "vkCreateAndroidSurfaceKHR"));

    if (createSurface == nullptr) {
        return VK_ERROR_EXTENSION_NOT_PRESENT;
    }

    VkAndroidSurfaceCreateInfoKHR createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR;
    createInfo.pNext = nullptr;
    createInfo.flags = 0;
    createInfo.window = window;

    return createSurface(instance, &createInfo, allocator, outSurface);
}

VkResult createAndroidSurface(VkInstance instance,
                              ANativeWindow* window,
                              const VkAllocationCallbacks* allocator,
                              VkSurfaceKHR* outSurface) {
    return createAndroidSurface(vkGetInstanceProcAddr, instance, window,
                                allocator, outSurface);
}

} // namespace RHI::Android

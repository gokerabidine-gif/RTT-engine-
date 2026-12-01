#pragma once

// Android-only Vulkan WSI helper. Compile this translation unit only in the
// Android NDK target; desktop GLFW builds must not include this header.
#ifndef VK_USE_PLATFORM_ANDROID_KHR
#define VK_USE_PLATFORM_ANDROID_KHR
#endif

#include <vulkan/vulkan.h>
#include <android/native_window.h>

namespace RHI::Android {

// Creates a VkSurfaceKHR for the supplied Android native window.
// The caller must have enabled VK_KHR_android_surface when creating instance
// and remains responsible for destroying the returned surface before the
// VkInstance is destroyed.
VkResult createAndroidSurface(PFN_vkGetInstanceProcAddr getInstanceProcAddr,
                              VkInstance instance,
                              ANativeWindow* window,
                              const VkAllocationCallbacks* allocator,
                              VkSurfaceKHR* outSurface);

// Convenience overload for Android translation units that use Vulkan's
// linked global loader entry point.
VkResult createAndroidSurface(VkInstance instance,
                              ANativeWindow* window,
                              const VkAllocationCallbacks* allocator,
                              VkSurfaceKHR* outSurface);

} // namespace RHI::Android

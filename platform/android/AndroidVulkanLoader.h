#pragma once

// Android-only Vulkan loader bootstrap. Compile this translation unit only
// for the Android NDK target; desktop builds continue to use GLFW's loader.
#include <vulkan/vulkan.h>

namespace RHI::Android {

// Loads libvulkan.so once and returns its exported vkGetInstanceProcAddr.
// The library handle intentionally remains loaded for the process lifetime:
// all Vulkan function pointers obtained through this loader depend on it.
PFN_vkGetInstanceProcAddr loadVulkanGetInstanceProcAddr();

// Checks a global instance extension before VkInstance creation. This is
// used to fail early when VK_KHR_android_surface is unavailable.
bool hasVulkanInstanceExtension(const char* extensionName);

} // namespace RHI::Android

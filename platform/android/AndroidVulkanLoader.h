#pragma once

// Android-only Vulkan loader bootstrap. Compile this translation unit only
// for the Android NDK target; desktop builds continue to use GLFW's loader.
#include <vulkan/vulkan.h>

namespace RHI::Android {

// Loads libvulkan.so once and returns its exported vkGetInstanceProcAddr.
// The library handle intentionally remains loaded for the process lifetime:
// all Vulkan function pointers obtained through this loader depend on it.
PFN_vkGetInstanceProcAddr loadVulkanGetInstanceProcAddr();

} // namespace RHI::Android

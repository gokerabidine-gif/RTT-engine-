#include "AndroidVulkanLoader.h"

#include <dlfcn.h>
#include <mutex>
#include <vector>
#include <cstring>

namespace RHI::Android {
namespace {

PFN_vkGetInstanceProcAddr getLoader() {
    static std::once_flag once;
    static void* library = nullptr;
    static PFN_vkGetInstanceProcAddr getInstanceProcAddr = nullptr;

    std::call_once(once, [] {
        library = dlopen("libvulkan.so", RTLD_NOW | RTLD_LOCAL);
        if (!library) return;
        getInstanceProcAddr = reinterpret_cast<PFN_vkGetInstanceProcAddr>(
            dlsym(library, "vkGetInstanceProcAddr"));
    });

    return getInstanceProcAddr;
}

} // namespace

PFN_vkGetInstanceProcAddr loadVulkanGetInstanceProcAddr() {
    return getLoader();
}

bool hasVulkanInstanceExtension(const char* extensionName) {
    if (extensionName == nullptr || extensionName[0] == '\0') return false;

    const PFN_vkGetInstanceProcAddr gpa = getLoader();
    if (gpa == nullptr) return false;

    const auto enumerateExtensions =
        reinterpret_cast<PFN_vkEnumerateInstanceExtensionProperties>(
            gpa(VK_NULL_HANDLE, "vkEnumerateInstanceExtensionProperties"));
    if (enumerateExtensions == nullptr) return false;

    uint32_t count = 0;
    VkResult result = enumerateExtensions(nullptr, &count, nullptr);
    if (result != VK_SUCCESS || count == 0) return false;

    std::vector<VkExtensionProperties> extensions(count);
    result = enumerateExtensions(nullptr, &count, extensions.data());
    if (result != VK_SUCCESS) return false;

    for (uint32_t i = 0; i < count; ++i) {
        if (std::strcmp(extensions[i].extensionName, extensionName) == 0)
            return true;
    }
    return false;
}

} // namespace RHI::Android

#include "AndroidVulkanLoader.h"

#include <dlfcn.h>
#include <mutex>

namespace RHI::Android {

PFN_vkGetInstanceProcAddr loadVulkanGetInstanceProcAddr() {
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

} // namespace RHI::Android

#include "stdafx.h"

// The Vulkan loader is loaded at runtime (see LoadVulkanLibrary()), so the functions are called through pointers
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR

#include "VulkanPlatformNVRHIWin.h"
#include "utils/Debug.h"
using namespace Synesthesia3D;

#if ENABLE_NVRHI_VULKAN

#include <algorithm>
#include <string>

std::unique_ptr<VulkanPlatformNVRHI> VulkanPlatformNVRHI::Create(void* windowHandle)
{
    return std::unique_ptr<VulkanPlatformNVRHI>(new VulkanPlatformNVRHIWin((HWND)windowHandle));
}

VulkanPlatformNVRHIWin::VulkanPlatformNVRHIWin(const HWND hWnd)
    : m_hWnd(hWnd)
{
}

VulkanPlatformNVRHIWin::~VulkanPlatformNVRHIWin()
{
    if (m_hVulkanLibrary)
        FreeLibrary(m_hVulkanLibrary);
}

PFN_vkGetInstanceProcAddr VulkanPlatformNVRHIWin::LoadVulkanLibrary()
{
    if (!m_hVulkanLibrary)
        m_hVulkanLibrary = LoadLibraryW(L"vulkan-1.dll");
    if (!m_hVulkanLibrary)
    {
        S3D_DBGPRINT("Error: could not load vulkan-1.dll (no Vulkan driver installed?)\n");
        return nullptr;
    }

    return (PFN_vkGetInstanceProcAddr)GetProcAddress(m_hVulkanLibrary, "vkGetInstanceProcAddr");
}

const char* const VulkanPlatformNVRHIWin::GetSurfaceExtensionName() const
{
    return VK_KHR_WIN32_SURFACE_EXTENSION_NAME;
}

const VkResult VulkanPlatformNVRHIWin::CreateSurface(VkInstance instance, PFN_vkGetInstanceProcAddr getInstanceProcAddr, VkSurfaceKHR& surface) const
{
    const PFN_vkCreateWin32SurfaceKHR vkCreateWin32SurfaceKHR =
        (PFN_vkCreateWin32SurfaceKHR)getInstanceProcAddr(instance, "vkCreateWin32SurfaceKHR");
    if (!vkCreateWin32SurfaceKHR)
        return VK_ERROR_EXTENSION_NOT_PRESENT;

    VkWin32SurfaceCreateInfoKHR surfaceInfo = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR };
    surfaceInfo.hinstance = GetModuleHandleW(nullptr);
    surfaceInfo.hwnd = m_hWnd;
    return vkCreateWin32SurfaceKHR(instance, &surfaceInfo, nullptr, &surface);
}

const VulkanPlatformNVRHI::SwapChainOption VulkanPlatformNVRHIWin::GetSwapChainOption() const
{
    // Without this, the driver may take over the display when the window covers it, and screenshots are black
    static const VkSurfaceFullScreenExclusiveInfoEXT info =
        { VK_STRUCTURE_TYPE_SURFACE_FULL_SCREEN_EXCLUSIVE_INFO_EXT, nullptr, VK_FULL_SCREEN_EXCLUSIVE_DISALLOWED_EXT };
    return { VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME, VK_EXT_FULL_SCREEN_EXCLUSIVE_EXTENSION_NAME, &info };
}

void VulkanPlatformNVRHIWin::GetWindowSize(unsigned int& width, unsigned int& height) const
{
    RECT clientRect = {};
    GetClientRect(m_hWnd, &clientRect);
    width = clientRect.right - clientRect.left;
    height = clientRect.bottom - clientRect.top;
}

void VulkanPlatformNVRHIWin::GetDisplayModes(std::vector<DisplayMode>& modes) const
{
    // The primary display's modes (like the DXGI backends and D3D9's D3DADAPTER_DEFAULT)
    DEVMODEW devMode = {};
    devMode.dmSize = sizeof(devMode);
    for (DWORD i = 0; EnumDisplaySettingsW(nullptr, i, &devMode); i++)
    {
        if (devMode.dmBitsPerPel != 32)
            continue;

        const DisplayMode mode = { devMode.dmPelsWidth, devMode.dmPelsHeight, devMode.dmDisplayFrequency };
        const bool known = std::any_of(modes.begin(), modes.end(), [&mode](const DisplayMode& m)
            { return m.nWidth == mode.nWidth && m.nHeight == mode.nHeight && m.nRefreshRate == mode.nRefreshRate; });
        if (!known)
            modes.push_back(mode);
    }

    if (modes.empty())
    {
        const DisplayMode mode = { (unsigned int)GetSystemMetrics(SM_CXSCREEN), (unsigned int)GetSystemMetrics(SM_CYSCREEN), 60u };
        modes.push_back(mode);
    }
}

#endif // ENABLE_NVRHI_VULKAN

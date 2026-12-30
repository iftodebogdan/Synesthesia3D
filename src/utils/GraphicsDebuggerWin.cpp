#include "stdafx.h"

#include <filesystem>
#include <string>

#include "GraphicsDebugger.h"

#pragma comment(lib, "advapi32.lib")

const bool Synesthesia3D::LoadRenderDoc()
{
    // Its installer only registers the icon of the capture files, which is in the same folder
    wchar_t szPath[MAX_PATH];
    DWORD size = sizeof(szPath);
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Classes\\RenderDoc.RDCCapture.1\\DefaultIcon", nullptr, RRF_RT_REG_SZ, nullptr, szPath, &size) != ERROR_SUCCESS)
        return false;

    const std::wstring path = szPath;
    return LoadLibraryW((path.substr(0, path.find_last_of(L'\\') + 1) + L"renderdoc.dll").c_str()) != nullptr;
}

const bool Synesthesia3D::LoadPIX()
{
    // It is already there if PIX started this process
    if (GetModuleHandleW(L"WinPixGpuCapturer.dll"))
        return true;

    wchar_t szProgramFiles[MAX_PATH];
    if (!GetEnvironmentVariableW(L"ProgramFiles", szProgramFiles, MAX_PATH))
        return false;

    // Every version has a folder of its own, such as "2603.25"
    std::filesystem::path newest;
    std::error_code error;
    for (const auto& folder : std::filesystem::directory_iterator(std::filesystem::path(szProgramFiles) / "Microsoft PIX", error))
        if (folder.path() > newest)
            newest = folder.path();

    return !newest.empty() && LoadLibraryW((newest / "WinPixGpuCapturer.dll").c_str()) != nullptr;
}

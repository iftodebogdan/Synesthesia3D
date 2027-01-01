#include "stdafx.h"

#include <Synesthesia3D/Renderer.h>
#include <Synesthesia3D/ResourceManager.h>
#include <Synesthesia3D/RenderState.h>
#include <Synesthesia3D/SamplerState.h>
#include <Synesthesia3D/Profiler.h>
#include "utils/GraphicsDebugger.h"
using namespace Synesthesia3D;

#if ENABLE_D3D9
#include "backends/d3d9/RendererD3D9.h"
#include "backends/d3d9/RendererD3D9On12.h"
#endif

#if ENABLE_NVRHI_D3D11
#include "backends/nvrhi/RendererNVRHID3D11.h"
#endif
#if ENABLE_NVRHI_D3D12
#include "backends/nvrhi/RendererNVRHID3D12.h"
#endif
#if ENABLE_NVRHI_VULKAN
#include "backends/nvrhi/RendererNVRHIVulkan.h"
#endif

#include "backends/null/RendererNULL.h"

using namespace Synesthesia3D;

#ifdef _DEBUG
#pragma comment(linker, "/include:S3D_MemoryLeakDetector")
#endif

Renderer* Renderer::ms_pInstance = nullptr;
API Renderer::ms_eAPI = API_NONE;

Renderer::Renderer()
    : m_vBackBufferOffset(0, 0)
    , m_pResourceManager(nullptr)
    , m_pRenderStateManager(nullptr)
    , m_pSamplerStateManager(nullptr)
    , m_pProfiler(nullptr)
    , m_eDeviceState(DS_NOT_READY)
{

}

Renderer::~Renderer()
{
    if (m_pResourceManager)
        delete m_pResourceManager;

    if (m_pRenderStateManager)
        delete m_pRenderStateManager;

    if (m_pSamplerStateManager)
        delete m_pSamplerStateManager;

    if (m_pProfiler)
        delete m_pProfiler;
}

const Result Renderer::CreateInstance(API api, void* hWnd, const RendererSettings& settings)
{
    if (ms_pInstance)
        return Result::ALREADY_EXISTS;

    // Given WARP's device, Direct3D 9On12 is replaced by Direct3D 9 on the graphics card without an error
    if (settings.bSoftwareRenderer && (api == API_D3D9 || api == API_D3D9On12))
        return Result::API_NOT_SUPPORTED;

    if (settings.bRenderDoc && !LoadRenderDoc())
        return Result::RENDERDOC_NOT_FOUND;
    if (settings.bPIX && !LoadPIX())
        return Result::PIX_NOT_FOUND;

    switch (api)
    {
#if ENABLE_D3D9
        case API_D3D9:
            ms_pInstance = new RendererD3D9;
            break;
#endif
#if ENABLE_D3D9_ON_12
        case API_D3D9On12:
            ms_pInstance = new RendererD3D9On12;
            break;
#endif
#if ENABLE_NVRHI_D3D11
        case API_NVRHI_D3D11:
            ms_pInstance = new RendererNVRHID3D11;
            break;
#endif
#if ENABLE_NVRHI_D3D12
        case API_NVRHI_D3D12:
            ms_pInstance = new RendererNVRHID3D12;
            break;
#endif
#if ENABLE_NVRHI_VULKAN
        case API_NVRHI_VULKAN:
            ms_pInstance = new RendererNVRHIVulkan;
            break;
#endif
        case API_NULL:
            ms_pInstance = new RendererNULL;
            break;
        default:
            return Result::API_NOT_SUPPORTED;
    }

    ms_eAPI = api;
    ms_pInstance->m_tSettings = settings;

    const Result result = ms_pInstance->Initialize(hWnd);
    if (result != Result::OK)
        DestroyInstance();

    return result;
}

void Renderer::DestroyInstance()
{
    if (ms_pInstance)
    {
        if (ms_pInstance->GetResourceManager())
            ms_pInstance->GetResourceManager()->ReleaseAll();
        Renderer* tmp = ms_pInstance;
        ms_pInstance = nullptr;
        delete tmp;
    }
}

Renderer* const Renderer::GetInstance()
{
    return ms_pInstance;
}

const API Renderer::GetAPI()
{
    return ms_eAPI;
}

const char* const Renderer::GetAPIName()
{
    switch (ms_eAPI)
    {
    case API_NULL:
        return "Null";
    case API_D3D9:
        return "Direct3D 9";
    case API_D3D9On12:
        return "Direct3D 9On12";
    case API_NVRHI_D3D11:
        return "NVRHI Direct3D 11";
    case API_NVRHI_D3D12:
        return "NVRHI Direct3D 12";
    case API_NVRHI_VULKAN:
        return "NVRHI Vulkan";
    default:
        assert(false);
        return "";
    }
}

const glm::ivec2 Renderer::GetDisplayOffset() const
{
    return m_vBackBufferOffset;
}

void Renderer::ValidateDisplayResolution(glm::ivec2& size, unsigned int& refreshRate) const
{
    if (GetAPI() == API_NULL)
        return;

    if (refreshRate == 0)
        refreshRate = UINT_MAX;

    glm::ivec2 bestMatch(0, 0);
    unsigned int bestRRMatch = 0;
    for (unsigned int i = 0; i < m_tDeviceCaps.arrSupportedScreenFormats.size(); i++)
    {
        if (GetBackBufferFormat() == m_tDeviceCaps.arrSupportedScreenFormats[i].ePixelFormat)
        {
            if ((int)m_tDeviceCaps.arrSupportedScreenFormats[i].nWidth == size[0] &&
                (int)m_tDeviceCaps.arrSupportedScreenFormats[i].nHeight == size[1] &&
                m_tDeviceCaps.arrSupportedScreenFormats[i].nRefreshRate == refreshRate)
            {
                return;
            }
            else if (((int)m_tDeviceCaps.arrSupportedScreenFormats[i].nWidth >= bestMatch[0] &&
                (int)m_tDeviceCaps.arrSupportedScreenFormats[i].nWidth <= size[0]) ||
                
                ((int)m_tDeviceCaps.arrSupportedScreenFormats[i].nHeight >= bestMatch[1] &&
                (int)m_tDeviceCaps.arrSupportedScreenFormats[i].nHeight <= size[1]))
            {
                bestMatch[0] = m_tDeviceCaps.arrSupportedScreenFormats[i].nWidth;
                bestMatch[1] = m_tDeviceCaps.arrSupportedScreenFormats[i].nHeight;
                
                if ((m_tDeviceCaps.arrSupportedScreenFormats[i].nRefreshRate > bestRRMatch &&
                    m_tDeviceCaps.arrSupportedScreenFormats[i].nRefreshRate <= refreshRate) ||
                    (bestRRMatch > refreshRate && m_tDeviceCaps.arrSupportedScreenFormats[i].nRefreshRate < bestRRMatch) ||
                    bestRRMatch == 0)
                {
                    bestRRMatch = m_tDeviceCaps.arrSupportedScreenFormats[i].nRefreshRate;
                }
            }
        }
    }

    size = bestMatch;
    refreshRate = bestRRMatch;
}

ResourceManager* const Renderer::GetResourceManager() const
{
    return m_pResourceManager;
}

RenderState* const Renderer::GetRenderStateManager() const
{
    return m_pRenderStateManager;
}

SamplerState* const Renderer::GetSamplerStateManager() const
{
    return m_pSamplerStateManager;
}

Profiler* const Renderer::GetProfiler() const
{
    return m_pProfiler;
}

const DeviceCaps& Renderer::GetDeviceCaps() const
{
    return m_tDeviceCaps;
}

void Renderer::DrawVertexBuffer(VertexBuffer* const vb, const unsigned int vtxOffset, const unsigned int primCount, const unsigned int vtxCount, const unsigned int idxOffset)
{
    GetSamplerStateManager()->Flush();
    GetRenderStateManager()->Flush();
}

const bool Renderer::BeginFrame()
{
    SetDeviceState(DS_RENDERING);
    return true;
}

void Renderer::EndFrame()
{
    SetDeviceState(DS_PRESENTING);
}

void Renderer::SwapBuffers()
{
    SetDeviceState(DS_READY);
}

const DeviceState Renderer::GetDeviceState() const
{
    return m_eDeviceState;
}

void Renderer::SetDeviceState(const DeviceState deviceState)
{
    m_eDeviceState = deviceState;
}

const char* Renderer::GetEnumString(PixelFormat val)
{
    switch (val)
    {
    case PF_NONE:
        return "NULL";
    case PF_R5G6B5:
        return "R5G6B5";
    case PF_A1R5G5B5:
        return "A1R5G5B5";
    case PF_A4R4G4B4:
        return "A4R4G4B4";
    case PF_A8:
        return "A8";
    case PF_L8:
        return "L8";
    case PF_A8L8:
        return "A8L8";
    case PF_R8G8B8:
        return "R8G8B8";
    case PF_X8R8G8B8:
        return "X8R8G8B8";
    case PF_A8R8G8B8:
        return "A8R8G8B8";
    case PF_A8B8G8R8:
        return "A8B8G8R8";
    case PF_L16:
        return "L16";
    case PF_G16R16:
        return "G16R16";
    case PF_A16B16G16R16:
        return "A16B16G16R16";
    case PF_R16F:
        return "R16F";
    case PF_G16R16F:
        return "G16R16F";
    case PF_A16B16G16R16F:
        return "A16B16G16R16F";
    case PF_R32F:
        return "R32F";
    case PF_G32R32F:
        return "G32R32F";
    case PF_A32B32G32R32F:
        return "A32B32G32R32F";
    case PF_DXT1:
        return "DXT1";
    case PF_DXT3:
        return "DXT3";
    case PF_DXT5:
        return "DXT5";
    case PF_D24S8:
        return "D24S8";
    case PF_INTZ:
        return "INTZ";
    default:
        assert(false);
        return "";
    }
}

const char* Renderer::GetEnumString(TextureType val)
{
    switch (val)
    {
    case TT_1D:
        return "1D";
    case TT_2D:
        return "2D";
    case TT_3D:
        return "3D";
    case TT_CUBE:
        return "Cubemap";
    default:
        assert(false);
        return "";
    }
}

const char* Renderer::GetEnumString(SamplerFilter val)
{
    switch (val)
    {
    case SF_MIN_MAG_POINT_MIP_NONE:
        return "MIN_MAG_POINT_MIP_NONE";
    case SF_MIN_MAG_LINEAR_MIP_NONE:
        return "MIN_MAG_LINEAR_MIP_NONE";
    case SF_MIN_MAG_POINT_MIP_POINT:
        return "MIN_MAG_POINT_MIP_POINT";
    case SF_MIN_MAG_POINT_MIP_LINEAR:
        return "MIN_MAG_POINT_MIP_LINEAR";
    case SF_MIN_MAG_LINEAR_MIP_POINT:
        return "MIN_MAG_LINEAR_MIP_POINT";
    case SF_MIN_MAG_LINEAR_MIP_LINEAR:
        return "MIN_MAG_LINEAR_MIP_LINEAR";
    default:
        assert(false);
        return "";
    }
}

const char* Renderer::GetEnumString(SamplerAddressingMode val)
{
    switch (val)
    {
    case SAM_CLAMP:
        return "clamp";
    case SAM_WRAP:
        return "wrap";
    case SAM_MIRROR:
        return "mirror";
    case SAM_BORDER:
        return "border";
    default:
        assert(false);
        return "";
    }
}

const char* Renderer::GetEnumString(CubeFace val)
{
    switch (val)
    {
    case FACE_XNEG:
        return "X-";
    case FACE_YPOS:
        return "Y+";
    case FACE_YNEG:
        return "Y-";
    case FACE_ZPOS:
        return "Z+";
    case FACE_XPOS:
        return "X+";
    case FACE_ZNEG:
        return "Z-";
    default:
        assert(false);
        return "";
    }
}

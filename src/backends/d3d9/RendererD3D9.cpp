#include "stdafx.h"

#include "RendererD3D9.h"

#include "VertexFormatD3D9.h"
#include "VertexBufferD3D9.h"
#include "IndexBufferD3D9.h"
#include "TextureD3D9.h"
#include "ResourceManagerD3D9.h"
#include "RenderStateD3D9.h"
#include "SamplerStateD3D9.h"
#include "ProfilerD3D9.h"
#include "HalfPixelCorrectionD3D9.h"
#include "utils/Debug.h"
using namespace Synesthesia3D;

#include <d3dx9.h>

#pragma comment(lib, "d3d9.lib")
#pragma comment(lib, "d3dx9.lib")
#pragma comment(lib, "delayimp.lib") // for loading D3DX on demand

#if _DEBUG
#pragma comment(lib, "DxErr.lib")
#endif

D3DFORMAT BBFormats[] = { D3DFMT_A2R10G10B10, D3DFMT_A8R8G8B8, D3DFMT_X8R8G8B8, D3DFMT_A1R5G5B5, D3DFMT_X1R5G5B5, D3DFMT_R5G6B5 };
D3DFORMAT DSFormats[] = { D3DFMT_D24S8, D3DFMT_D24X4S4, D3DFMT_D15S1, D3DFMT_D32, D3DFMT_D24X8, D3DFMT_D16 }; // Prefer with stencil

RendererD3D9::RendererD3D9()
    : m_pD3D(nullptr)
    , m_pd3dDevice(nullptr)
{}

RendererD3D9::~RendererD3D9()
{
    ULONG refCount = 0;

    if (m_pd3dDevice)
        refCount = m_pd3dDevice->Release();
    assert(refCount == 0);

    if (m_pD3D)
        refCount = m_pD3D->Release();
    assert(refCount == 0);
}

const bool RendererD3D9::CheckDeviceCaps()
{
    std::vector<D3DFORMAT> arrValidBBFormats;

    m_tDeviceCaps.arrSupportedScreenFormats.clear();
    m_tDeviceCaps.arrSupportedPixelFormats.clear();

    for (unsigned int bbf = 0; bbf < ARRAYSIZE(BBFormats); bbf++)
    {
        const PixelFormat fmt = MatchPixelFormat(BBFormats[bbf]);
        if (fmt == PF_NONE)
            continue;

        // Verify supported backbuffer formats
        unsigned int nMaxAdaptorModes = m_pD3D->GetAdapterModeCount(D3DADAPTER_DEFAULT, BBFormats[bbf]);
        for (unsigned int nMode = 0; nMode < nMaxAdaptorModes; ++nMode)
        {
            for (unsigned int bbf2 = 0; bbf2 < ARRAYSIZE(BBFormats); bbf2++)
            {
                const PixelFormat fmt2 = MatchPixelFormat(BBFormats[bbf2]);
                if (fmt2 == PF_NONE)
                    continue;

                D3DDISPLAYMODE d3ddm;
                if (FAILED(m_pD3D->EnumAdapterModes(D3DADAPTER_DEFAULT, BBFormats[bbf2], nMode, &d3ddm)))
                    continue;

                DeviceCaps::SupportedScreenFormat sf;
                sf.nWidth = d3ddm.Width;
                sf.nHeight = d3ddm.Height;
                sf.nRefreshRate = d3ddm.RefreshRate;
                sf.ePixelFormat = MatchPixelFormat(d3ddm.Format);

                if (sf.ePixelFormat != PF_NONE)
                    m_tDeviceCaps.arrSupportedScreenFormats.push_back(sf);

                // Populate the temporary list of valid backbuffer formats
                bool bNotFound = true;
                for (unsigned int vbbf = 0; vbbf < arrValidBBFormats.size(); vbbf++)
                {
                    if (d3ddm.Format == arrValidBBFormats[vbbf])
                    {
                        bNotFound = false;
                        break;
                    }
                }
                if (bNotFound)
                    arrValidBBFormats.push_back(d3ddm.Format);
            }
        }
    }

    // Verify supported texture formats
    for (unsigned int tt = TT_1D; tt < TT_MAX; tt++)
    {
        for (unsigned int bu = BU_STATIC; bu < BU_MAX; bu++)
        {
            for (unsigned int pf = PF_NONE; pf < PF_MAX; pf++)
            {
                bool bValidPixelFormat = true;
                for (unsigned int vbbf = 0; vbbf < arrValidBBFormats.size(); vbbf++)
                {
                    if (FAILED(m_pD3D->CheckDeviceFormat(
                        D3DADAPTER_DEFAULT,
                        D3DDEVTYPE_HAL,
                        arrValidBBFormats[vbbf],
                        BufferUsageD3D9[bu],
                        TextureTypeD3D9[tt],
                        PixelFormatD3D9[pf])))
                    {
                        bValidPixelFormat = false;
                        break;
                    }
                }

                if (bValidPixelFormat)
                {
                    DeviceCaps::SupportedPixelFormat tf;
                    tf.ePixelFormat = (PixelFormat)pf;
                    tf.eResourceUsage = (BufferUsage)bu;
                    tf.eTextureType = (TextureType)tt;

                    m_tDeviceCaps.arrSupportedPixelFormats.push_back(tf);
                }
            }
        }
    }

    // Query the device for its capabilities.
    D3DCAPS9 deviceCaps;
    HRESULT hr = m_pD3D->GetDeviceCaps(
        D3DADAPTER_DEFAULT,
        D3DDEVTYPE_HAL,
        &deviceCaps);
    if (FAILED(hr))
    {
        S3D_DBGPRINT("Error: GetDeviceCaps() failed with 0x%08X\n", hr);
        return false;
    }

    m_tDeviceCaps.bCanAutoGenMipmaps = true; // See RenderTargetD3D9::GenerateMips()
    m_tDeviceCaps.bDynamicTextures = (deviceCaps.Caps2 & D3DCAPS2_DYNAMICTEXTURES) != 0;
    m_tDeviceCaps.bPresentIntervalImmediate = (deviceCaps.PresentationIntervals & D3DPRESENT_INTERVAL_IMMEDIATE) != 0;
    m_tDeviceCaps.bPresentIntervalOne = (deviceCaps.PresentationIntervals & D3DPRESENT_INTERVAL_ONE) != 0;
    m_tDeviceCaps.bPresentIntervalTwo = (deviceCaps.PresentationIntervals & D3DPRESENT_INTERVAL_TWO) != 0;
    m_tDeviceCaps.bPresentIntervalThree = (deviceCaps.PresentationIntervals & D3DPRESENT_INTERVAL_THREE) != 0;
    m_tDeviceCaps.bPresentIntervalFour = (deviceCaps.PresentationIntervals & D3DPRESENT_INTERVAL_FOUR) != 0;
    m_tDeviceCaps.bMrtIndependentBitDepths = (deviceCaps.PrimitiveMiscCaps & D3DPMISCCAPS_MRTINDEPENDENTBITDEPTHS) != 0;
    m_tDeviceCaps.bMrtPostPixelShaderBlending = (deviceCaps.PrimitiveMiscCaps & D3DPMISCCAPS_MRTPOSTPIXELSHADERBLENDING) != 0;
    m_tDeviceCaps.bAnisotropicFiltering = (deviceCaps.RasterCaps & D3DPRASTERCAPS_ANISOTROPY) != 0;
    m_tDeviceCaps.bDepthBias = (deviceCaps.RasterCaps & D3DPRASTERCAPS_DEPTHBIAS) != 0;
    m_tDeviceCaps.bSlopeScaledDepthBias = (deviceCaps.RasterCaps & D3DPRASTERCAPS_SLOPESCALEDEPTHBIAS) != 0;
    m_tDeviceCaps.bMipmapLodBias = (deviceCaps.RasterCaps & D3DPRASTERCAPS_MIPMAPLODBIAS) != 0;
    m_tDeviceCaps.bWBuffer = (deviceCaps.RasterCaps & D3DPRASTERCAPS_WBUFFER) != 0;
    m_tDeviceCaps.bTextureNPOT =
        (deviceCaps.TextureCaps & D3DPTEXTURECAPS_POW2) == 0 &&
        (deviceCaps.TextureCaps & D3DPTEXTURECAPS_NONPOW2CONDITIONAL) == 0 &&
        (deviceCaps.TextureCaps & D3DPTEXTURECAPS_VOLUMEMAP_POW2) == 0 &&
        (deviceCaps.TextureCaps & D3DPTEXTURECAPS_CUBEMAP_POW2) == 0;
    m_tDeviceCaps.nMaxTextureWidth = deviceCaps.MaxTextureWidth;
    m_tDeviceCaps.nMaxTextureHeight = deviceCaps.MaxTextureHeight;
    m_tDeviceCaps.nMaxTextureDepth = deviceCaps.MaxVolumeExtent;
    m_tDeviceCaps.nVertexShaderVersionMajor = D3DSHADER_VERSION_MAJOR(deviceCaps.VertexShaderVersion);
    m_tDeviceCaps.nVertexShaderVersionMinor = D3DSHADER_VERSION_MINOR(deviceCaps.VertexShaderVersion);
    m_tDeviceCaps.nPixelShaderVersionMajor = D3DSHADER_VERSION_MAJOR(deviceCaps.PixelShaderVersion);
    m_tDeviceCaps.nPixelShaderVersionMinor = D3DSHADER_VERSION_MINOR(deviceCaps.PixelShaderVersion);
    m_tDeviceCaps.nNumSimultaneousRTs = deviceCaps.NumSimultaneousRTs;

    return true;
}

void RendererD3D9::ValidatePresentParameters(D3DPRESENT_PARAMETERS& pp)
{
    // Validate backbuffer format
    D3DFORMAT validBBFmt = pp.BackBufferFormat;
    int i = 0;
    for (; i < ARRAYSIZE(BBFormats) && BBFormats[i] != validBBFmt; i++); // END FOR

    // Can we get the desired back buffer format?
    while (FAILED(m_pD3D->CheckDeviceType(D3DADAPTER_DEFAULT,
        D3DDEVTYPE_HAL,
        validBBFmt,
        validBBFmt,
        pp.Windowed)))
    {
        if (++i > ARRAYSIZE(BBFormats) - 1)
            break;
        validBBFmt = BBFormats[i];
    }
    pp.BackBufferFormat = validBBFmt;

    // Validate backbuffer size
    if (!pp.Windowed)
    {
        glm::ivec2 screenSize(pp.BackBufferWidth, pp.BackBufferHeight);
        ValidateDisplayResolution(screenSize, pp.FullScreen_RefreshRateInHz);
        pp.BackBufferWidth = screenSize[0];
        pp.BackBufferHeight = screenSize[1];
    }
    else
    {
        pp.FullScreen_RefreshRateInHz = 0;
    }

    // Validate backbuffer count
    pp.BackBufferCount = std::clamp(pp.BackBufferCount, 0u, (unsigned int)D3DPRESENT_BACK_BUFFERS_MAX);

    // Validate depth-stencil format
    if (pp.EnableAutoDepthStencil)
    {
        // Can we get the desired depth buffer format?
        D3DFORMAT validDSFmt = pp.AutoDepthStencilFormat;
        int i = 0;
        for (; i < ARRAYSIZE(DSFormats) && DSFormats[i] != validDSFmt; i++); // END FOR

        while (FAILED(m_pD3D->CheckDeviceFormat(D3DADAPTER_DEFAULT,
            D3DDEVTYPE_HAL,
            pp.BackBufferFormat,
            D3DUSAGE_DEPTHSTENCIL,
            D3DRTYPE_SURFACE,
            validDSFmt)))
        {
            if (++i > ARRAYSIZE(DSFormats) - 1)
                break;
            validDSFmt = DSFormats[i];
        }
        pp.AutoDepthStencilFormat = validDSFmt;
    }

    // Validate refresh rate
    if (pp.Windowed)
        pp.FullScreen_RefreshRateInHz = 0;

    // Validate MSAA
    if (pp.MultiSampleType != D3DMULTISAMPLE_NONE)
    {
        DWORD validQuality = 0;
        D3DMULTISAMPLE_TYPE validType = pp.MultiSampleType;
        while (FAILED(m_pD3D->CheckDeviceMultiSampleType(D3DADAPTER_DEFAULT,
            D3DDEVTYPE_HAL,
            pp.BackBufferFormat,
            pp.Windowed,
            validType,
            &validQuality)) ||
            FAILED(m_pD3D->CheckDeviceMultiSampleType(D3DADAPTER_DEFAULT,
                D3DDEVTYPE_HAL,
                pp.AutoDepthStencilFormat,
                pp.Windowed,
                validType,
                &validQuality)))
        {
            validType = (D3DMULTISAMPLE_TYPE)(validType - 1);
        }

        pp.MultiSampleType = validType;
        pp.MultiSampleQuality = std::clamp(pp.MultiSampleQuality, 0ul, validQuality - 1);

        if(pp.MultiSampleType != D3DMULTISAMPLE_NONE)
            pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    }

    // Validate presentation interval
    UINT validPI = pp.PresentationInterval;
    switch (pp.PresentationInterval)
    {
    case D3DPRESENT_INTERVAL_FOUR:
        if (m_tDeviceCaps.bPresentIntervalFour)
        {
            validPI = D3DPRESENT_INTERVAL_FOUR;
            break;
        }
    case D3DPRESENT_INTERVAL_THREE:
        if (m_tDeviceCaps.bPresentIntervalThree)
        {
            validPI = D3DPRESENT_INTERVAL_THREE;
            break;
        }
    case D3DPRESENT_INTERVAL_TWO:
        if (m_tDeviceCaps.bPresentIntervalTwo)
        {
            validPI = D3DPRESENT_INTERVAL_TWO;
            break;
        }
    case D3DPRESENT_INTERVAL_ONE:
        if (m_tDeviceCaps.bPresentIntervalOne)
        {
            validPI = D3DPRESENT_INTERVAL_ONE;
            break;
        }
    case D3DPRESENT_INTERVAL_IMMEDIATE:
        if (m_tDeviceCaps.bPresentIntervalImmediate)
        {
            validPI = D3DPRESENT_INTERVAL_IMMEDIATE;
            break;
        }
    case D3DPRESENT_INTERVAL_DEFAULT:
        validPI = D3DPRESENT_INTERVAL_DEFAULT;
        break;
    default:
        break;
    }
    pp.PresentationInterval = validPI;

    // Validate swap effect
    if (pp.SwapEffect == D3DSWAPEFFECT_COPY)
        pp.BackBufferCount = 1;
}

IDirect3D9* RendererD3D9::CreateDriver()
{
    return Direct3DCreate9(D3D_SDK_VERSION);
}

void RendererD3D9::ValidateDevice()
{
    assert(m_pd3dDevice);
}

IDirect3DDevice9* RendererD3D9::CreateDevice(D3DPRESENT_PARAMETERS& pp) const
{
    // Create the Direct3D device. Here we are using the default adapter (most
    // systems only have one, unless they have multiple graphics hardware cards
    // installed) and requesting the HAL (which is saying we want the hardware
    // device rather than a software one). Software vertex processing is 
    // specified since we know it will work on all cards. On cards that support 
    // hardware vertex processing, though, we would see a big performance gain 
    // by specifying hardware vertex processing.

    DWORD BehaviorFlags = D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_MULTITHREADED;

    IDirect3DDevice9* pDevice = nullptr;
    HRESULT hr = m_pD3D->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, pp.hDeviceWindow,
        BehaviorFlags,
        &pp, &pDevice);
    if (FAILED(hr))
    {
        BehaviorFlags &= ~D3DCREATE_HARDWARE_VERTEXPROCESSING;
        BehaviorFlags |= D3DCREATE_SOFTWARE_VERTEXPROCESSING;
        hr = m_pD3D->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, pp.hDeviceWindow,
            BehaviorFlags,
            &pp, &pDevice);
    }

    if (FAILED(hr))
    {
        S3D_DBGPRINT("Error: CreateDevice() failed with 0x%08X\n", hr);
        return nullptr;
    }

    return pDevice;
}

const Result RendererD3D9::Initialize(void* hWnd)
{
    // Loaded on demand, because no other API needs it
    if (!LoadLibraryA("d3dx9_43.dll"))
    {
        S3D_DBGPRINT("Error: d3dx9_43.dll is missing, which is part of the DirectX End-User Runtimes (June 2010)\n");
        return Result::D3DX_NOT_FOUND;
    }

    // Create the D3D object, which is needed to create the D3DDevice.
    m_pD3D = CreateDriver();
    if (!m_pD3D)
    {
        S3D_DBGPRINT("Error: The Direct3D object could not be created\n");
        return Result::API_NOT_SUPPORTED;
    }

    // Set up the structure used to create the D3DDevice. Most parameters are
    // zeroed out. We set Windowed to TRUE, since we want to do D3D in a
    // window, and then set the SwapEffect to "discard", which is the most
    // efficient method of presenting the back buffer to the display. And 
    // we request a back buffer format that matches the current desktop display 
    // format.
    ZeroMemory(&m_ePresentParameters, sizeof(m_ePresentParameters));
    m_ePresentParameters.Windowed = TRUE;
    m_ePresentParameters.SwapEffect = D3DSWAPEFFECT_DISCARD;
    m_ePresentParameters.BackBufferFormat = BBFormats[0];
    //m_ePresentParameters.BackBufferWidth = 1920;
    //m_ePresentParameters.BackBufferHeight = 1080;
    m_ePresentParameters.BackBufferCount = 1;
    m_ePresentParameters.EnableAutoDepthStencil = TRUE;
    m_ePresentParameters.AutoDepthStencilFormat = D3DFMT_D24S8;
    m_ePresentParameters.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    m_ePresentParameters.hDeviceWindow = (HWND)hWnd;

    // Populate device caps structure
    if (!CheckDeviceCaps())
        return Result::DEVICE_FAILED;

    // Validate the present parameters before sending them off to the device
    ValidatePresentParameters(m_ePresentParameters);

    // Set lowest resolution at first, for safety
    m_ePresentParameters.BackBufferWidth = INT_MAX;
    m_ePresentParameters.BackBufferHeight = INT_MAX;
    for (unsigned int i = 0; i < m_tDeviceCaps.arrSupportedScreenFormats.size(); i++)
    {
        DeviceCaps::SupportedScreenFormat& sf = m_tDeviceCaps.arrSupportedScreenFormats[i];
        if (sf.ePixelFormat == GetBackBufferFormat() && (sf.nWidth < m_ePresentParameters.BackBufferWidth || sf.nHeight < m_ePresentParameters.BackBufferHeight))
        {
            m_ePresentParameters.BackBufferWidth = sf.nWidth;
            m_ePresentParameters.BackBufferHeight = sf.nHeight;
        }
    }

    m_pd3dDevice = CreateDevice(m_ePresentParameters);
    if (!m_pd3dDevice)
        return Result::DEVICE_FAILED;

    ValidateDevice();

    m_pResourceManager = new ResourceManagerD3D9();
    m_pRenderStateManager = new RenderStateD3D9();
    m_pSamplerStateManager = new SamplerStateD3D9();

    m_pProfiler = new ProfilerD3D9();

    SetDeviceState(DS_READY);

    return Result::OK;
}

const bool RendererD3D9::SetDisplayResolution(const glm::ivec2 size, const glm::ivec2 offset, const bool fullscreen, const unsigned int refreshRate, const bool vsync)
{
    glm::ivec2 validOffset(offset);
    if (fullscreen)
        validOffset[0] = validOffset[1] = 0;

    // If already set, skip
    if (size[0] == m_ePresentParameters.BackBufferWidth &&
        size[1] == m_ePresentParameters.BackBufferHeight &&
        validOffset == m_vBackBufferOffset &&
        fullscreen == !m_ePresentParameters.Windowed &&
        refreshRate == m_ePresentParameters.FullScreen_RefreshRateInHz &&
        vsync == GetVSyncStatus())
        return true;

    // Some sanity checks
    if (!m_pd3dDevice || !size[0] || !size[1])
        return false;

    if (FAILED(m_pd3dDevice->TestCooperativeLevel()))
    {
        SetDeviceState(DS_NOT_READY);
        return false;
    }

    HRESULT hr;
    // Get swap chain
    LPDIRECT3DSWAPCHAIN9 sc;
    hr = m_pd3dDevice->GetSwapChain(0, &sc);
    assert(SUCCEEDED(hr));

    // Get present parameters
    D3DPRESENT_PARAMETERS pp;
    hr = sc->GetPresentParameters(&pp);
    assert(SUCCEEDED(hr));

    ULONG refCount = 0;
    refCount = sc->Release();
    assert(refCount == 0);

    // Set back buffer size
    pp.BackBufferWidth = size[0];
    pp.BackBufferHeight = size[1];

    // Windowed or fullscreen?
    pp.Windowed = (BOOL)(!fullscreen);
    pp.FullScreen_RefreshRateInHz = fullscreen ? refreshRate : 0;

    // Set VSync status
    pp.PresentationInterval = vsync ? D3DPRESENT_INTERVAL_ONE : D3DPRESENT_INTERVAL_IMMEDIATE;

    // Validate and correct the present parameters
    ValidatePresentParameters(pp);

    // If, after validation, the resulting present parameters
    // are identical to the ones we set before, skip setting them.
    if (memcmp(&pp, &m_ePresentParameters, sizeof(D3DPRESENT_PARAMETERS)) == 0)
        return true;

    // Unbind resources
    GetResourceManager()->UnbindAll();

    // Reset the device
    const bool bSuccess = ResetDevice(pp);
    if (bSuccess)
    {
        m_ePresentParameters = pp;
        m_vBackBufferOffset = validOffset;
    }
    else if (!ResetDevice(m_ePresentParameters))
    {
        SetDeviceState(DS_NOT_READY);
        return false;
    }

    // Rebind resources
    GetResourceManager()->BindAll();

    // Reset sampler states
    GetSamplerStateManager()->Reset();

    // Reset render states
    GetRenderStateManager()->Reset();

    return bSuccess;
}

void RendererD3D9::SetViewport(const glm::ivec2 size, const glm::ivec2 offset)
{
    D3DVIEWPORT9 vp;
    vp.X = offset[0];
    vp.Y = offset[1];
    vp.Width = size[0];
    vp.Height = size[1];
    vp.MinZ = 0.f;
    vp.MaxZ = 1.f;
    
    HRESULT hr = m_pd3dDevice->SetViewport(&vp);
    assert(SUCCEEDED(hr));

    OnViewportChanged();
}

void RendererD3D9::OnViewportChanged()
{
    if (HasHalfPixelCorrection())
        HalfPixelCorrectionD3D9::Update(m_pd3dDevice);
}

const bool RendererD3D9::BeginFrame()
{
    HRESULT hr = m_pd3dDevice->TestCooperativeLevel();
    if (hr == D3DERR_DEVICELOST)
    {
        SetDeviceState(DS_NOT_READY);

        // Creating a device can fail for several seconds after the session is connected again
        const ULONGLONG time = GetTickCount64();
        const bool bTryAgain = time >= m_nNextRecreateTime;
        if (bTryAgain)
            m_nNextRecreateTime = time + 1000;

        if (bTryAgain && IsAdapterGone() && RecreateDevice())
            SetDeviceState(DS_READY);
        else
            Sleep(1);

        // Not even a new device can draw yet: the application has to set the display mode first
        return false;
    }
    else if (hr == D3DERR_DEVICENOTRESET)
    {
        // We need to recreate all resources, apart from shaders and textures,
        // which are managed. However, we recreate everything for safety.
        GetResourceManager()->UnbindAll();

        // Reset the device
        if (!ResetDevice(m_ePresentParameters))
        {
            SetDeviceState(DS_NOT_READY);
            return false;
        }

        // Rebind resources
        GetResourceManager()->BindAll();

        // Reset sampler states
        GetSamplerStateManager()->Reset();

        // Reset render states
        GetRenderStateManager()->Reset();

        SetDeviceState(DS_READY);
    }

    if (GetDeviceState() == DS_NOT_READY)
    {
        Sleep(1);
        return false;
    }

    assert(GetDeviceState() == DS_READY);
    if (GetDeviceState() != DS_READY)
        return false;

    hr = m_pd3dDevice->BeginScene();
    S3D_VALIDATE_HRESULT(hr);

    // The device may be new or reset
    OnViewportChanged();

    GetProfiler()->IssueDisjointQueryBegin();

    return Renderer::BeginFrame();
}

void RendererD3D9::EndFrame()
{
    assert(GetDeviceState() == DS_RENDERING);
    if (GetDeviceState() != DS_RENDERING)
        return;

    HRESULT hr = m_pd3dDevice->EndScene();
    S3D_VALIDATE_HRESULT(hr);

    GetProfiler()->IssueDisjointQueryEnd();

    Renderer::EndFrame();
}

void RendererD3D9::SwapBuffers()
{
    assert(GetDeviceState() == DS_PRESENTING);
    if (GetDeviceState() != DS_PRESENTING)
        return;

    PUSH_PROFILE_MARKER(__FUNCSIG__);

    // Present the backbuffer contents to the display
    RECT dstRect;
    dstRect.left = m_vBackBufferOffset[0];
    dstRect.top = m_vBackBufferOffset[1];
    dstRect.right = m_ePresentParameters.BackBufferWidth + m_vBackBufferOffset[0];
    dstRect.bottom = m_ePresentParameters.BackBufferHeight + m_vBackBufferOffset[1];

    HRESULT hr = m_pd3dDevice->Present(NULL, IsFullscreen() ? NULL : &dstRect, NULL, NULL);
    assert(SUCCEEDED(hr) || hr == D3DERR_DEVICELOST);

    Renderer::SwapBuffers();

    POP_PROFILE_MARKER();
}

const bool RendererD3D9::CopyBackBuffer(Texture* const texture)
{
    assert(GetDeviceState() == DS_PRESENTING);
    if (GetDeviceState() != DS_PRESENTING)
        return false;

    IDirect3DSurface9* backBuffer = nullptr;
    if (FAILED(m_pd3dDevice->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &backBuffer)))
        return false;

    const bool success = ReadSurface(backBuffer, texture);
    backBuffer->Release();

    return success;
}

const bool RendererD3D9::ReadSurface(IDirect3DSurface9* const source, Texture* const destination)
{
    assert(GetDeviceState() != DS_RENDERING);
    if (GetDeviceState() == DS_RENDERING || !source || FAILED(m_pd3dDevice->TestCooperativeLevel()))
        return false;

    D3DSURFACE_DESC desc;
    HRESULT hr = source->GetDesc(&desc);
    S3D_VALIDATE_HRESULT(hr);

    const bool fits =
        destination->GetTextureType() == TT_2D &&
        destination->GetWidth() == desc.Width &&
        destination->GetHeight() == desc.Height &&
        PixelFormatD3D9[destination->GetPixelFormat()] == desc.Format;
    assert(fits);
    if (!fits)
        return false;

    IDirect3DSurface9* systemMemory = nullptr;
    hr = m_pd3dDevice->CreateOffscreenPlainSurface(desc.Width, desc.Height, desc.Format, D3DPOOL_SYSTEMMEM, &systemMemory, nullptr);
    if (FAILED(hr))
        return false;

    D3DLOCKED_RECT rect;
    hr = m_pd3dDevice->GetRenderTargetData(source, systemMemory);
    if (SUCCEEDED(hr))
        hr = systemMemory->LockRect(&rect, nullptr, D3DLOCK_READONLY);

    if (SUCCEEDED(hr))
    {
        s3dByte* const data = destination->GetMipData(0);
        const unsigned int rowSize = desc.Width * destination->GetElementSize();
        for (unsigned int y = 0; y < desc.Height; y++)
            memcpy(data + y * rowSize, (const s3dByte*)rect.pBits + y * rect.Pitch, rowSize);

        systemMemory->UnlockRect();
    }

    systemMemory->Release();

    return SUCCEEDED(hr);
}

void RendererD3D9::DrawVertexBuffer(VertexBuffer* const vb, const unsigned int vtxOffset, const unsigned int primCount, const unsigned int vtxCount, const unsigned int idxOffset)
{
    PUSH_PROFILE_MARKER(__FUNCSIG__);

    Renderer::DrawVertexBuffer(vb, vtxOffset, primCount, vtxCount, idxOffset);

    assert(vb);
    vb->Enable();

    HRESULT hr = E_FAIL;

    if (vb->GetIndexBuffer())
        hr = m_pd3dDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, vtxOffset, 0, vtxCount > 0 ? vtxCount : vb->GetElementCount(), idxOffset, primCount > 0 ? primCount : vb->GetIndexBuffer()->GetElementCount() / 3);
    else
        hr = m_pd3dDevice->DrawPrimitive(D3DPT_TRIANGLELIST, vtxOffset, primCount > 0 ? primCount : vb->GetElementCount() / 3);

    S3D_VALIDATE_HRESULT(hr);

    vb->Disable();

    POP_PROFILE_MARKER();
}

void RendererD3D9::Clear(const glm::vec4 rgba, const float z, const unsigned int stencil)
{
    PUSH_PROFILE_MARKER(__FUNCSIG__);

    HRESULT hr;
    DWORD flags = D3DCLEAR_TARGET;
    IDirect3DSurface9* depthStencil = nullptr;

    hr = m_pd3dDevice->GetDepthStencilSurface(&depthStencil);
    if (hr != D3DERR_NOTFOUND && depthStencil)
    {
        flags |= D3DCLEAR_ZBUFFER;
        D3DSURFACE_DESC desc;
        memset(&desc, 0, sizeof(desc));
        depthStencil->GetDesc(&desc);
        if (desc.Format == D3DFMT_D24S8)
            flags |= D3DCLEAR_STENCIL;
        depthStencil->Release();
    }

    hr = m_pd3dDevice->Clear(0, NULL, flags, D3DCOLOR_COLORVALUE(rgba[0], rgba[1], rgba[2], rgba[3]), z, stencil);
    S3D_VALIDATE_HRESULT(hr);

    POP_PROFILE_MARKER();
}

const bool RendererD3D9::ResetDevice(D3DPRESENT_PARAMETERS& pp)
{
    HRESULT hr = E_FAIL;
    int attempts = 0;

    do {
        hr = m_pd3dDevice->Reset(&pp);
        attempts++;
    } while (FAILED(hr) && attempts < 3);

    // A display can refuse a fullscreen mode, so this is not an assert
    if (FAILED(hr))
        S3D_DBGPRINT("Error: Reset() failed with 0x%08X\n", hr);

    return SUCCEEDED(hr);
}

const bool RendererD3D9::IsAdapterGone() const
{
    D3DADAPTER_IDENTIFIER9 adapter;
    if (FAILED(m_pD3D->GetAdapterIdentifier(D3DADAPTER_DEFAULT, 0, &adapter)))
        return true;

    DISPLAY_DEVICEA display;
    display.cb = sizeof(display);
    for (DWORD i = 0; EnumDisplayDevicesA(nullptr, i, &display, 0); i++)
        if (strcmp(display.DeviceName, adapter.DeviceName) == 0)
            return (display.StateFlags & DISPLAY_DEVICE_ATTACHED_TO_DESKTOP) == 0;

    return true;
}

IDirect3DDevice9* RendererD3D9::CreateDriverAndDevice(D3DPRESENT_PARAMETERS& pp)
{
    m_pD3D = CreateDriver();
    if (!m_pD3D)
        return nullptr;

    if (m_pD3D->GetAdapterCount() > 0 && CheckDeviceCaps())
    {
        ValidatePresentParameters(pp);
        if (IDirect3DDevice9* const pDevice = CreateDevice(pp))
            return pDevice;
    }

    m_pD3D->Release();
    m_pD3D = nullptr;
    return nullptr;
}

const bool RendererD3D9::RecreateDevice()
{
    // Do not take over the display while the user is in another program
    const HWND hWnd = m_ePresentParameters.hDeviceWindow;
    const bool bWasFullscreen = IsFullscreen();
    if (bWasFullscreen && GetForegroundWindow() != hWnd)
        return false;

    IDirect3D9* const pOldD3D = m_pD3D;
    const DeviceCaps oldDeviceCaps = m_tDeviceCaps;

    // Creating a fullscreen device switches the display mode even if it fails, so the screen would flicker
    D3DPRESENT_PARAMETERS pp = m_ePresentParameters;
    pp.Windowed = TRUE;

    // Keep the lost device until a new one can be created, because resources can still be used while it is lost
    IDirect3DDevice9* const pTestDevice = CreateDriverAndDevice(pp);
    if (!pTestDevice)
    {
        m_pD3D = pOldD3D;
        m_tDeviceCaps = oldDeviceCaps;
        return false;
    }

    // A device that was created while the old one still existed cannot become fullscreen
    ULONG refCount = pTestDevice->Release();
    assert(refCount == 0);
    refCount = m_pD3D->Release();
    assert(refCount == 0);

    GetResourceManager()->UnbindAll();
    GetResourceManager()->UnbindShaderPrograms();

    refCount = m_pd3dDevice->Release();
    assert(refCount == 0);
    refCount = pOldD3D->Release();
    assert(refCount == 0);

    // Fails only if the display disappears again at this very moment
    while ((m_pd3dDevice = CreateDriverAndDevice(pp)) == nullptr)
        Sleep(100);

    m_ePresentParameters = pp;
    ValidateDevice();

    GetResourceManager()->BindShaderPrograms();
    GetResourceManager()->BindAll();
    GetSamplerStateManager()->Reset();
    GetRenderStateManager()->Reset();

    // Direct3D minimizes the window when it loses the display, but does not restore it for a new device
    if (bWasFullscreen && IsIconic(hWnd))
        ShowWindow(hWnd, SW_RESTORE);

    return true;
}

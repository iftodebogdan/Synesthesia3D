#include "stdafx.h"

#include <wrl/client.h>

#include "RenderTargetD3D9.h"
#include "TextureD3D9.h"
#include "RendererD3D9.h"
#include "MappingsD3D9.h"
#include "ProfilerD3D9.h"
using namespace Synesthesia3D;

IDirect3DSurface9* RenderTargetD3D9::ms_pBBColorSurfBkp = nullptr;
IDirect3DSurface9* RenderTargetD3D9::ms_pBBDepthSurfBkp = nullptr;

RenderTargetD3D9::RenderTargetD3D9(const unsigned int targetCount, PixelFormat pixelFormat,
    const unsigned int width, const unsigned int height, bool hasMipmaps, bool hasDepthStencil, PixelFormat depthStencilFormat)
    : RenderTarget(targetCount, pixelFormat, width, height, hasMipmaps, hasDepthStencil, depthStencilFormat)
    , m_pColorSurface(nullptr)
    , m_pDepthSurface(nullptr)
{
    HRESULT hr;

    m_pColorSurface = new IDirect3DSurface9*[m_nTargetCount];

    for (unsigned int i = 0; i < m_nTargetCount; i++)
    {
        IDirect3DTexture9* dxTex = (IDirect3DTexture9*)((TextureD3D9*)m_pColorBuffer[i])->GetTextureD3D9();
        hr = dxTex->GetSurfaceLevel(0, &m_pColorSurface[i]);
        assert(SUCCEEDED(hr));
    }

    if (hasDepthStencil)
    {
        IDirect3DTexture9* dxTex = (IDirect3DTexture9*)((TextureD3D9*)m_pDepthBuffer)->GetTextureD3D9();
        hr = dxTex->GetSurfaceLevel(0, &m_pDepthSurface);
        assert(SUCCEEDED(hr));
    }
}

RenderTargetD3D9::RenderTargetD3D9(const unsigned int targetCount, PixelFormat pixelFormat,
    const float widthRatio, const float heightRatio, bool hasMipmaps, bool hasDepthStencil, PixelFormat depthStencilFormat)
    : RenderTarget(targetCount, pixelFormat, widthRatio, heightRatio, hasMipmaps, hasDepthStencil, depthStencilFormat)
    , m_pColorSurface(nullptr)
    , m_pDepthSurface(nullptr)
{
    RetrieveDirect3DSurfaces();
}

RenderTargetD3D9::RenderTargetD3D9(const unsigned int targetCount,
    PixelFormat pixelFormatRT0, PixelFormat pixelFormatRT1, PixelFormat pixelFormatRT2, PixelFormat pixelFormatRT3,
    const unsigned int width, const unsigned int height, bool hasMipmaps, bool hasDepthStencil, PixelFormat depthStencilFormat)
    : RenderTarget(targetCount, pixelFormatRT0, pixelFormatRT1, pixelFormatRT2, pixelFormatRT3, width, height, hasMipmaps, hasDepthStencil, depthStencilFormat)
    , m_pColorSurface(nullptr)
    , m_pDepthSurface(nullptr)
{
    RetrieveDirect3DSurfaces();
}

RenderTargetD3D9::RenderTargetD3D9(const unsigned int targetCount,
    PixelFormat pixelFormatRT0, PixelFormat pixelFormatRT1, PixelFormat pixelFormatRT2, PixelFormat pixelFormatRT3,
    const float widthRatio, const float heightRatio, bool hasMipmaps, bool hasDepthStencil, PixelFormat depthStencilFormat)
    : RenderTarget(targetCount, pixelFormatRT0, pixelFormatRT1, pixelFormatRT2, pixelFormatRT3, widthRatio, heightRatio, hasMipmaps, hasDepthStencil, depthStencilFormat)
    , m_pColorSurface(nullptr)
    , m_pDepthSurface(nullptr)
{
    RetrieveDirect3DSurfaces();
}

void RenderTargetD3D9::RetrieveDirect3DSurfaces()
{
    HRESULT hr;

    m_pColorSurface = new IDirect3DSurface9 * [m_nTargetCount];

    for (unsigned int i = 0; i < m_nTargetCount; i++)
    {
        IDirect3DTexture9* dxTex = (IDirect3DTexture9*)((TextureD3D9*)m_pColorBuffer[i])->GetTextureD3D9();
        hr = dxTex->GetSurfaceLevel(0, &m_pColorSurface[i]);
        assert(SUCCEEDED(hr));
    }

    if (m_bHasDepthStencil)
    {
        IDirect3DTexture9* dxTex = (IDirect3DTexture9*)((TextureD3D9*)m_pDepthBuffer)->GetTextureD3D9();
        hr = dxTex->GetSurfaceLevel(0, &m_pDepthSurface);
        assert(SUCCEEDED(hr));
    }
}

RenderTargetD3D9::~RenderTargetD3D9()
{
    Unbind();

    if (m_pColorSurface)
    {
        delete[] m_pColorSurface;
        m_pColorSurface = nullptr;
    }
}

void RenderTargetD3D9::Enable()
{
    IDirect3DDevice9* device = RendererD3D9::GetInstance()->GetDevice();
    HRESULT hr;

    // Make a backup copy of the pointers to the
    // backbuffer's color and depth surfaces.
    if (!GetActiveRenderTarget())
    {
        hr = device->GetRenderTarget(0, &ms_pBBColorSurfBkp);
        assert(SUCCEEDED(hr));

        hr = device->GetDepthStencilSurface(&ms_pBBDepthSurfBkp);
        assert(SUCCEEDED(hr));
    }

    for (unsigned int i = 0; i < Renderer::GetInstance()->GetDeviceCaps().nNumSimultaneousRTs; i++)
    {
        if (i < m_nTargetCount)
            hr = device->SetRenderTarget((DWORD)i, m_pColorSurface[i]);
        else
            hr = device->SetRenderTarget((DWORD)i, 0);
        assert(SUCCEEDED(hr));
    }

    // Viewport is automatically set
    hr = device->SetDepthStencilSurface(m_pDepthSurface);
    assert(SUCCEEDED(hr));

    RendererD3D9::GetInstance()->OnViewportChanged();

    RenderTarget::Enable();
}

void RenderTargetD3D9::Disable()
{
    RenderTarget::Disable();

    if (!GetActiveRenderTarget())
    {
        // No more render targets on the stack, set the back buffer
        IDirect3DDevice9* device = RendererD3D9::GetInstance()->GetDevice();
        HRESULT hr;

        // This call restores the viewport automatically
        hr = device->SetRenderTarget(0, ms_pBBColorSurfBkp);
        assert(SUCCEEDED(hr));

        unsigned int refCount = 0;
        if (ms_pBBColorSurfBkp)
            refCount = ms_pBBColorSurfBkp->Release();
        assert(refCount == 0);
        ms_pBBColorSurfBkp = nullptr;

        for (unsigned int i = 1; i < Renderer::GetInstance()->GetDeviceCaps().nNumSimultaneousRTs; i++)
        {
            hr = device->SetRenderTarget((DWORD)i, 0);
            assert(SUCCEEDED(hr));
        }

        hr = device->SetDepthStencilSurface(ms_pBBDepthSurfBkp);
        assert(SUCCEEDED(hr));

        if (ms_pBBDepthSurfBkp)
            refCount = ms_pBBDepthSurfBkp->Release();
        assert(refCount == 0);
        ms_pBBDepthSurfBkp = nullptr;

        RendererD3D9::GetInstance()->OnViewportChanged();
    }

    GenerateMips();
}

// Drivers do not agree on how to do this. A linear filter gives the same mips as the newer APIs.
void RenderTargetD3D9::GenerateMips()
{
    IDirect3DDevice9* const device = RendererD3D9::GetInstance()->GetDevice();

    for (unsigned int i = 0; i < m_nTargetCount; i++)
    {
        const TextureD3D9* const texture = (TextureD3D9*)m_pColorBuffer[i];
        for (unsigned int mip = 1; mip < texture->GetMipCount(); mip++)
        {
            Microsoft::WRL::ComPtr<IDirect3DSurface9> source, target;
            IDirect3DTexture9* const dxTex = (IDirect3DTexture9*)texture->GetTextureD3D9();
            HRESULT hr = dxTex->GetSurfaceLevel(mip - 1, &source);
            assert(SUCCEEDED(hr));
            hr = dxTex->GetSurfaceLevel(mip, &target);
            assert(SUCCEEDED(hr));
            hr = device->StretchRect(source.Get(), nullptr, target.Get(), nullptr, D3DTEXF_LINEAR);
            assert(SUCCEEDED(hr));
        }
    }
}

const bool RenderTargetD3D9::CopyColorBuffer(const unsigned int colorBufferIdx, Texture* const texture)
{
    assert(colorBufferIdx < m_nTargetCount);
    if (colorBufferIdx >= m_nTargetCount)
        return false;

    return RendererD3D9::GetInstance()->ReadSurface(m_pColorSurface[colorBufferIdx], texture);
}

void RenderTargetD3D9::Bind()
{
    HRESULT hr;

    for (unsigned int i = 0; i < m_nTargetCount; i++)
    {
        IDirect3DTexture9* dxTex = (IDirect3DTexture9*)((TextureD3D9*)m_pColorBuffer[i])->GetTextureD3D9();
        if (dxTex)
        {
            hr = dxTex->GetSurfaceLevel(0, &m_pColorSurface[i]);
            assert(SUCCEEDED(hr));
        }
    }

    if (m_bHasDepthStencil)
    {
        IDirect3DTexture9* dxTex = (IDirect3DTexture9*)((TextureD3D9*)m_pDepthBuffer)->GetTextureD3D9();
        if (dxTex)
        {
            hr = dxTex->GetSurfaceLevel(0, &m_pDepthSurface);
            assert(SUCCEEDED(hr));
        }
    }

    ApplyInitialColor();
}

void RenderTargetD3D9::FillColorBuffers(const glm::vec4& color)
{
    IDirect3DDevice9* const device = RendererD3D9::GetInstance()->GetDevice();
    for (unsigned int i = 0; i < m_nTargetCount; i++)
    {
        IDirect3DTexture9* const texture = (IDirect3DTexture9*)((TextureD3D9*)m_pColorBuffer[i])->GetTextureD3D9();
        if (!texture || GetPixelFormat(i) == PF_NONE)
            continue;

        for (unsigned int mip = 0; mip < m_pColorBuffer[i]->GetMipCount(); mip++)
        {
            Microsoft::WRL::ComPtr<IDirect3DSurface9> surface;
            HRESULT hr = texture->GetSurfaceLevel(mip, &surface);
            S3D_VALIDATE_HRESULT(hr);
            hr = device->ColorFill(surface.Get(), nullptr, D3DCOLOR_COLORVALUE(color[0], color[1], color[2], color[3]));
            S3D_VALIDATE_HRESULT(hr);
        }
    }
}

void RenderTargetD3D9::Unbind()
{
    unsigned int refCount = 0;
    for (unsigned int i = 0; i < m_nTargetCount; i++)
    {
        if (m_pColorSurface && m_pColorSurface[i])
        {
            refCount = m_pColorSurface[i]->Release();
            m_pColorSurface[i] = nullptr;
        }
        // Inconsistent between the retail and debug D3D9 runtimes
        //assert(refCount == 1);
    }
    
    if (m_pDepthSurface)
    {
        refCount = m_pDepthSurface->Release();
        m_pDepthSurface = nullptr;
    }
    // Inconsistent between the retail and debug D3D9 runtimes
    //assert(refCount == 1);
}
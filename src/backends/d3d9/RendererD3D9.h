#pragma once

#ifdef _DEBUG
    #ifndef D3D_DEBUG_INFO
        #define D3D_DEBUG_INFO
    #endif
#endif

#include <d3d9.h>

#include <Synesthesia3D/Renderer.h>
#include "MappingsD3D9.h"
#include "utils/Debug.h"

#ifdef _DEBUG
    #include <DxErr.h>
    #define S3D_VALIDATE_HRESULT(hr) \
        { \
            if (FAILED(hr)) { \
                S3D_DBGPRINT("Error %s %s\n", DXGetErrorString(hr), DXGetErrorDescription(hr)); \
            } \
            assert(SUCCEEDED(hr)); \
        }
#else
    #define S3D_VALIDATE_HRESULT(hr) ((void)0)  
#endif

namespace Synesthesia3D
{
    class ProfilerD3D9;

    class RendererD3D9 : public Renderer
    {
    protected:
        RendererD3D9();
        virtual ~RendererD3D9();

        const bool  CheckDeviceCaps();
        void        ValidatePresentParameters(D3DPRESENT_PARAMETERS& pp);
        IDirect3DDevice9* CreateDevice(D3DPRESENT_PARAMETERS& pp) const;
        IDirect3DDevice9* CreateDriverAndDevice(D3DPRESENT_PARAMETERS& pp);
        const bool  ResetDevice(D3DPRESENT_PARAMETERS& pp);

        // After a Remote Desktop session is disconnected, the display adapter that the device was
        // created for never comes back, not even when the session is connected again. Then the
        // device stays lost, and only a new Direct3D object can create one that works.
        const bool  IsAdapterGone() const;
        const bool  RecreateDevice();

        // Used to create the D3DDevice
        IDirect3D9*             m_pD3D;

        // Our rendering device
        IDirect3DDevice9*       m_pd3dDevice;
        D3DPRESENT_PARAMETERS   m_ePresentParameters;

        ULONGLONG               m_nNextRecreateTime = 0;

        const Result            Initialize(void* hWnd) override;
        virtual IDirect3D9*     CreateDriver();
        virtual void            ValidateDevice();

    public:
        static  RendererD3D9* const  GetInstance() { assert(ms_eAPI == API_D3D9 || ms_eAPI == API_D3D9On12); return (RendererD3D9*)ms_pInstance; };

        const bool          SetDisplayResolution(const glm::ivec2 size, const glm::ivec2 offset = glm::ivec2(0, 0), const bool fullscreen = false, const unsigned int refreshRate = 0, const bool vsync = true);
        const glm::ivec2    GetDisplayResolution() const { return glm::ivec2(m_ePresentParameters.BackBufferWidth, m_ePresentParameters.BackBufferHeight); }
        const bool          GetVSyncStatus() const { return m_ePresentParameters.PresentationInterval != D3DPRESENT_INTERVAL_IMMEDIATE; }
        const unsigned int  GetDisplayRefreshRate() const { return m_ePresentParameters.FullScreen_RefreshRateInHz; }
        const PixelFormat   GetBackBufferFormat() const { return MatchPixelFormat(m_ePresentParameters.BackBufferFormat); }

        void        SetViewport(const glm::ivec2 size, const glm::ivec2 offset = glm::ivec2(0, 0));
        const bool  IsFullscreen() const { return !m_ePresentParameters.Windowed; }

        const bool  BeginFrame();
        void        EndFrame();
        void        SwapBuffers();
        const bool  CopyBackBuffer(Texture* const texture);
        void        Clear(const glm::vec4 rgba, const float z, const unsigned int stencil);
        void        DrawVertexBuffer(VertexBuffer* const vb, const unsigned int vtxOffset = 0, const unsigned int primCount = 0, const unsigned int vtxCount = 0, const unsigned int idxOffset = 0);

        IDirect3DDevice9* const GetDevice() const { return m_pd3dDevice; };

        const bool  HasHalfPixelCorrection() const { return m_tSettings.bD3D9HalfPixelCorrection; }
        // Also when a new render target or device has changed the viewport
        void        OnViewportChanged();

        IDirect3D9* const       GetDriver() const { return m_pD3D; }

        // Copies a render target or the back buffer to the texture's shadow copy. Only between two frames.
        const bool  ReadSurface(IDirect3DSurface9* const source, Texture* const destination);

        ProfilerD3D9* const      GetProfiler() const { return (ProfilerD3D9*)m_pProfiler; }

        friend class Renderer;
    };
}

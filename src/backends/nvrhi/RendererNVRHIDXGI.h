#pragma once

#include <Synesthesia3D/ResourceData.h>

#if ENABLE_NVRHI_D3D11 || ENABLE_NVRHI_D3D12

#include <vector>

#include <dxgi1_6.h>

#include "RendererNVRHI.h"

// Errors are expected once the device is lost
#ifdef _DEBUG
#include <DxErr.h>
#define S3D_VALIDATE_DXGI(hr) \
        { \
            if (FAILED(hr)) { \
                S3D_DBGPRINT("Error %s %s\n", DXGetErrorString(hr), DXGetErrorDescription(hr)); \
            } \
            assert(SUCCEEDED(hr) || IsDeviceLost()); \
        }
#else
#define S3D_VALIDATE_DXGI(hr) ((void)0)
#endif

namespace Synesthesia3D
{
    /**
     * @brief   Common base of the NVRHI backends built on DXGI (D3D11 and D3D12).
     *
     * @details Implements everything which only depends on DXGI: adapter selection, the flip model swap chain and its
     *          back buffer framebuffers, presentation, resizing and exclusive fullscreen mode (on the primary display),
     *          the display mode list, device removal detection and device recreation. The graphics API specific
     *          parts (device creation, frame pacing, GPU synchronization, format support queries) are hooks
     *          implemented by the derived classes.
     */
    class RendererNVRHIDXGI : public RendererNVRHI
    {
    protected:
        RendererNVRHIDXGI();
        // NB: derived classes must call ReleaseDeviceObjects() and DestroyDeviceAndSwapchain() in their destructor,
        // since the API specific hooks can't be called from this class' destructor
        virtual ~RendererNVRHIDXGI();

        ////////////////////////////////////////
        // Graphics API specific hooks
        ////////////////////////////////////////

        // Whether a device can be created on this adapter
        virtual const bool IsAdapterSupported(IDXGIAdapter1* const adapter) const PURE_VIRTUAL;

        // Selects the adapter (SelectAdapter(), after enabling any debug layers), creates the native device and the
        // NVRHI device (m_pDevice), and destroys them
        virtual const bool CreateDevice() PURE_VIRTUAL;
        virtual void DestroyDevice() PURE_VIRTUAL;

        // The object the swap chain is created for (D3D12: the graphics queue, D3D11: the device)
        virtual IUnknown* const GetSwapChainDevice() const PURE_VIRTUAL;
        // Additional swap chain creation flags
        virtual const UINT GetAdditionalSwapChainFlags() const { return 0; }
        // Called after the swap chain is created and before it is destroyed (e.g. frame pacing objects)
        virtual void OnSwapChainCreated() {}
        virtual void OnSwapChainDestroying() {}

        // Back buffers which can be accessed by the application (D3D12: all of them, D3D11: only buffer 0, which
        // always is the current back buffer), the one to render to, and the creation of their NVRHI handles
        virtual const UINT GetBackBufferHandleCount() const PURE_VIRTUAL;
        virtual const UINT GetCurrentBackBufferHandleIndex() const PURE_VIRTUAL;
        virtual nvrhi::TextureHandle CreateBackBufferHandle(const UINT index, const nvrhi::TextureDesc& desc) PURE_VIRTUAL;
        // Releases the native back buffer references (after the GPU is idle)
        virtual void ReleaseNativeBackBuffers() {}

        // Waits until the GPU has finished all submitted work, including presentation
        virtual void DrainGPU() PURE_VIRTUAL;

        // Called after presenting the given back buffer
        virtual void OnPresented(const UINT backBufferHandleIndex) {}

        // S_OK if the device hasn't been removed (or doesn't exist)
        virtual const HRESULT GetDeviceRemovedReason() const PURE_VIRTUAL;

        // FormatSupport flags (see RendererNVRHI) of a DXGI format
        virtual const unsigned int QueryFormatSupportDXGI(const DXGI_FORMAT format) const PURE_VIRTUAL;

        virtual const DXGI_FORMAT ConvertFormat(const nvrhi::Format format) const PURE_VIRTUAL;

        ////////////////////////////////////////
        // DXGI implementation
        ////////////////////////////////////////

        const Result Initialize(void* hWnd) override;

        void CheckDeviceCaps() override;
        const unsigned int QueryFormatSupport(const nvrhi::Format format) const override;

        // CreateDevice() at startup, retried for a few seconds if it fails or the new device is already removed (e.g. a
        // GPU reset (TDR) in progress, during which devices can't be created). Fails at once if no graphics card
        // supports the API.
        const bool CreateInitialDevice();

        const bool CreateSwapChain(void* hWnd);
        const bool CreateRenderTargets();
        void ReleaseRenderTargets();
        void DestroyDeviceAndSwapchain();

        nvrhi::IFramebuffer* const GetBackBufferFramebuffer(const bool srgb) const override;
        const glm::ivec2 GetBackBufferSize() const override;
        const bool ApplyDisplayMode(const glm::ivec2 size, const bool fullscreen, const unsigned int refreshRate) override;
        const bool IsDeviceLost() const override;
        const bool UpdateDisplayModes() override;
        const bool RecreateDevice() override;
        const bool IsFullscreenLost() const override;
        const bool CanEnterFullscreen() const override;

        // Whether the swap chain is currently in exclusive fullscreen mode
        const bool IsSwapChainFullscreen() const;

        // Puts the display modes of the primary display into the device caps
        void ReadDisplayModes();

        // The output (monitor) used for exclusive fullscreen mode (nullptr if not found)
        nvrhi::RefCountPtr<IDXGIOutput> GetPrimaryOutput() const;

        // Selects the adapter to create the device on (m_DxgiAdapter)
        void SelectAdapter();

        const bool CreateFactory();

        // The swap chain is created with a UNORM format, and sRGB writes (see RenderState::SetSRGBWriteEnabled())
        // are done through sRGB render target views, which flip model swap chains allow.
        static constexpr nvrhi::Format SwapChainFormat = nvrhi::Format::RGBA8_UNORM;

        HWND m_hWnd = nullptr;
        bool m_bDeviceRecreationPending = false;

        ULONGLONG m_nNextDisplayModeRead = 0; // 0 if the display modes are known

        nvrhi::RefCountPtr<IDXGIFactory2> m_DxgiFactory2;
        nvrhi::RefCountPtr<IDXGIAdapter> m_DxgiAdapter;

        DXGI_SWAP_CHAIN_DESC1 m_SwapChainDesc{};
        DXGI_SWAP_CHAIN_FULLSCREEN_DESC m_FullScreenDesc{};
        nvrhi::RefCountPtr<IDXGISwapChain3> m_SwapChain;
        bool m_TearingSupported = false;

        std::vector<nvrhi::FramebufferHandle> m_SwapChainFramebuffers; // [2 * backBufferHandleIndex + srgb]

    public:
        void SwapBuffers() override;
    };
}

#endif // ENABLE_NVRHI_D3D11 || ENABLE_NVRHI_D3D12

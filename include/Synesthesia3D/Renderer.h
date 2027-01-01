#pragma once

#include <Synesthesia3D/ResourceData.h>

namespace Synesthesia3D
{
    class RenderState;
    class SamplerState;
    class Profiler;

    /**
     * @brief   Settings that the device is created with, see @ref Renderer::CreateInstance(). They cannot be changed later.
     */
    struct RendererSettings
    {
        bool bGPUValidation = false;    /**< @brief Finds more mistakes than the normal debug layers, but is many times slower. Only in Debug builds, on Direct3D 12, Vulkan and Direct3D 9On12. */
        bool bRenderDoc = false;        /**< @brief Loads RenderDoc, if it is installed, so that it can attach to this process later. It does not support Direct3D 9. */
        bool bPIX = false;              /**< @brief Loads PIX, if it is installed, so that it can attach to this process later. It only supports Direct3D 12. */
        bool bSoftwareRenderer = false; /**< @brief Draws on the processor instead of the graphics card. Slow, but the result does not depend on the card or its driver. Direct3D 11 and 12 use WARP, which is part of Windows. Vulkan needs a driver for it, such as Mesa's lavapipe. Not on Direct3D 9 and 9On12. */

        /**
         * @brief   Lets Direct3D 9 draw the same picture as the newer APIs, although the centers of its pixels are elsewhere.
         *
         * @details On, the macro D3D9_HALF_PIXEL_CORRECTION is defined in shaders for Direct3D 9. Off, the rules of Direct3D 9 apply,
         *          and it is up to the application to move its geometry by half a pixel where it matters.
         *
         * @note    On, vertex shaders for Direct3D 9 can use 255 constant and 31 temporary registers, one less than usual.
         */
        bool bD3D9HalfPixelCorrection = true;
    };

    /**
     * @brief   Render context interface.
     *
     * @details This class is the interface to the underlying rendering hardware.
     *          It is from here that rendering commands can be issued and also
     *          where the @ref ResourceManager, @ref RenderState and @ref SamplerState
     *          managers can be accessed from.
     *
     * @see     CreateInstance() to get started.
     */
    class Renderer
    {

    public:

        /**
         * @brief   Creates a rendering context based on API of choice, and its device.
         *
         * @param[in]   api         Underlying rendering API to be used.
         * @param[in]   hWnd        Handle to the window in which to display the backbuffer. @ref API_NULL needs none.
         * @param[in]   settings    Settings that cannot be changed later.
         *
         * @return  Result::OK, or the reason why it failed. After Result::ALREADY_EXISTS, the previous rendering context is
         *          still there. After the other errors there is none, and unless RenderDoc or PIX was missing, another API
         *          can be tried.
         *
         * @note    At the moment, only one rendering context can be created,
         *          allowing a single thread to issue rendering commands.
         *
         * @todo    Add support for multiple rendering contexts for multithreaded rendering.
         */
        static  const Result            CreateInstance(API api, void* hWnd = nullptr, const RendererSettings& settings = RendererSettings());

        /**
         * @brief   Destroys the current rendering context.
         */
        static  void                    DestroyInstance();

        /**
         * @brief   Retrieves the rendering context.
         */
        static  Renderer* const         GetInstance();

        /**
         * @brief   Retrieves the API/platform of the current render context.
         */
        static  const API               GetAPI();
        static  const char* const       GetAPIName();

        /**
         * @brief   Sets backbuffer size, window offset and fullscreen mode.
         *
         * @param[in]   size            The size of the backbuffer, in number of pixels on each axis.
         * @param[in]   offset          An offset with respect to the window in which the backbuffer is being displayed.
         * @param[in]   fullscreen      Switch the application into fullscreen (true) or windowed (false) mode.
         * @param[in]   refreshRate     Set the specified display refresh rate (only affects fullscreen mode).
         * @param[in]   vsync           Switch VSync on or off.
         *
         * @return  Success of operation. After a failure, the previous settings still apply.
         *
         * @note    The window offset parameter is useful when the user wants to display the backbuffer in a part of the window.
         * @note    When in fullscreen mode, the window offset parameter has no effect.
         */
        virtual const bool              SetDisplayResolution(
            const gmtl::Vec2i size,
            const gmtl::Vec2i offset = gmtl::Vec2i(0, 0),
            const bool fullscreen = false,
            const unsigned int refreshRate = 0,
            const bool vsync = true) PURE_VIRTUAL;

        /**
         * @brief   Returns the size of the backbuffer.
         */
        virtual const gmtl::Vec2i       GetDisplayResolution() const PURE_VIRTUAL;

        /**
         * @brief   Returns the window offset.
         */
        virtual const gmtl::Vec2i       GetDisplayOffset() const;
        
        /**
         * @brief   Checks VSync status
         */
        virtual const bool              GetVSyncStatus() const PURE_VIRTUAL;

        /**
         * @brief   Retrieves display refresh rate.
         */
        virtual const unsigned int      GetDisplayRefreshRate() const PURE_VIRTUAL;

        /**
         * @brief   Returns the backbuffer pixel format.
         */
        virtual const PixelFormat       GetBackBufferFormat() const PURE_VIRTUAL;

        /**
         * @brief   Returns whether the application is in fullscreen mode.
         */
        virtual const bool              IsFullscreen() const PURE_VIRTUAL;

        /**
         * @brief   Validates the supplied backbuffer size, searching for the highest resolution lower than it.
         *
         * @param[in,out]   size            The requested size of the backbuffer, in number of pixels on each axis.
         *                                  In case the requested resolution is not valid, the function will set this
         *                                  parameter to the highest valid resolution lower than the requested one.
         * @param[in,out]   refreshRate     The requested display refresh rate. Will be set to the closest possible valid value.
         *
         * @note    When in fullscreen mode, there are restrictions to the size of the backbuffer based on
         *          graphics card and monitor capabilities. This is not the case when in window mode.
         *
         * @see     GetDeviceCaps()
         */
                void                    ValidateDisplayResolution(gmtl::Vec2i& size, unsigned int& refreshRate) const;

        /**
         * @brief   Sets viewport size and offset.
         *
         * @param[in]   size    The size of the viewport.
         * @param[in]   offset  The offset for the viewport.
         *
         * @note    This function differs from @ref SetDisplayResolution() since the viewport transformation is
         *          applied when the geometry in clip space is converted to pixel coordinates (screen space).
         */
        virtual void                    SetViewport(const gmtl::Vec2i size, const gmtl::Vec2i offset = gmtl::Vec2i(0, 0)) PURE_VIRTUAL;

        /**
         * @brief   Begins a new frame.
         *
         * @details An application must call @ref BeginFrame() before performing any rendering and must call
         *          @ref EndFrame() when rendering is complete and before calling @ref BeginFrame() again.
         *
         * @return  Success of operation.
         *
         * @note    Do not attempt to issue rendering commands if @ref BeginFrame() fails.
         *          Instead, periodically call @ref BeginFrame() until it succeeds.
         *          Then call @ref SetDisplayResolution() again, because a new device starts in windowed mode.
         */
        virtual const bool              BeginFrame();

        /**
         * @brief   Ends the current frame.
         *
         * @details An application must call @ref BeginFrame() before performing any rendering and must call
         *          @ref EndFrame() when rendering is complete and before calling @ref BeginFrame() again.
         */
        virtual void                    EndFrame();

        /**
         * @brief   Presents the contents of the backbuffer to the display.
         *
         * @note    @ref SwapBuffers() must be called after @ref EndFrame() and before @ref BeginFrame().
         *          It will also apply the window offset set by @ref SetDisplayResolution() if the application is in windowed mode.
         */
        virtual void                    SwapBuffers();

        /**
         * @brief   Copies the finished picture from the backbuffer to a texture's shadow copy, for example to save it to a file.
         *
         * @details This waits for the graphics card, so it is slow.
         *
         * @param[in,out]   texture     A 2D texture with the size and format of the backbuffer. Only mip 0 of its shadow
         *                              copy changes, see @ref Texture::GetMipData().
         *
         * @return  Success of operation. It fails if the texture does not fit, if the device is lost, and always on @ref API_NULL.
         *
         * @note    Must be called after @ref EndFrame() and before @ref SwapBuffers().
         */
        virtual const bool              CopyBackBuffer(Texture* const texture) PURE_VIRTUAL;

        /**
         * @brief   Clears the currently set render target(s) / stencil buffer / depth buffer.
         *
         * @param[in]   rgba        Red, green, blue, and alpha values (range 0.0 - 1.0 per color channel).
         * @param[in]   z           Value for clearing depth buffer.
         * @param[in]   stencil     Value for clearing stencil buffer.
         */
        virtual void                    Clear(const gmtl::Vec4f rgba, const float z, const unsigned int stencil) PURE_VIRTUAL;

        /**
         * @brief   Renders the specified vertex buffer - index buffer pair.
         *
         * @note    The vertex buffer is not required to reference an index buffer, in which case it will be rendered without indexing.
         *
         * @param[in]   vb          A pointer to the vertex buffer resource.
         * @param[in]   vtxOffset   Offset from the start of the vertex buffer to the first vertex.
         * @param[in]   primCount   Number of primitives to render. The number of vertices used is a function of the primitive count and the primitive type.
         * @param[in]   vtxCount    Number of vertices used during this call. The first vertex is located at vtxOffset
         * @param[in]   idxOffset   Index of the first index to use when accesssing the vertex buffer.
         */
        virtual void                    DrawVertexBuffer(VertexBuffer* const vb, const unsigned int vtxOffset = 0, const unsigned int primCount = 0, const unsigned int vtxCount = 0, const unsigned int idxOffset = 0);

        /**
         * @brief   Retrieves a pointer to the resource manager.
         */
                ResourceManager* const  GetResourceManager() const;

        /**
         * @brief   Retrieves a pointer to the render state manager.
         */
                RenderState* const      GetRenderStateManager() const;

        /**
         * @brief   Retrieves a pointer to the texture sampler state manager.
         */
                SamplerState* const     GetSamplerStateManager() const;

        /**
         * @brief   Retrieves a pointer to the profiler, which allows for managing profile markers.
         */
                Profiler* const         GetProfiler() const;

        /**
         * @brief   Retrieves the device's capabilities.
         */
                const DeviceCaps&       GetDeviceCaps() const;

                const DeviceState       GetDeviceState() const;
                void                    SetDeviceState(const DeviceState deviceState);

        /**
         * @brief   Get text corresponding to enum value
         */
                static const char*      GetEnumString(PixelFormat val);
                static const char*      GetEnumString(TextureType val);
                static const char*      GetEnumString(SamplerFilter val);
                static const char*      GetEnumString(SamplerAddressingMode val);
                static const char*      GetEnumString(CubeFace val);

    protected:

        /**
         * @brief   Constructor.
         *
         * @details Meant to be used only by @ref CreateInstance().
         */
        Renderer();

        /**
         * @brief   Destructor.
         *
         * @details Meant to be used only by @ref DestroyInstance().
         */
        virtual ~Renderer();

        /**
         * @brief   Creates the device and the managers.
         *
         * @details Meant to be used only by @ref CreateInstance().
         */
        virtual const Result Initialize(void* hWnd) PURE_VIRTUAL;

                gmtl::Vec2i     m_vBackBufferOffset;        /**< @brief The backbuffer offset in pixels. */
            ResourceManager*    m_pResourceManager;         /**< @brief Pointer to the resource manage.r */
            RenderState*        m_pRenderStateManager;      /**< @brief Pointer to the render state manager. */
            SamplerState*       m_pSamplerStateManager;     /**< @brief Pointer to the texture sampler state manager. */
            Profiler*           m_pProfiler;                /**< @brief Pointer to the profiler instance. */
            DeviceCaps          m_tDeviceCaps;              /**< @brief Structure describing device capabilities. */
            DeviceState         m_eDeviceState;             /**< @brief Current device state. @see DeviceState */
            RendererSettings    m_tSettings;                /**< @brief The settings that the device is created with. */

        static  Renderer*       ms_pInstance;               /**< @brief Holds the current instance of the rendering class. */
        static  API             ms_eAPI;                    /**< @brief Holds the currently instanced rendering API. */
    };
}

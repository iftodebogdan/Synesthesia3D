#pragma once

#include <Synesthesia3D/Renderer.h>

namespace Synesthesia3D
{
    class RendererNULL : public Renderer
    {
        RendererNULL()
            : Renderer()
            , m_vScreenSize(640, 480) {}
        ~RendererNULL() {}

        const Result Initialize(void* hWnd) override;

        glm::ivec2 m_vScreenSize;

    public:
        static  RendererNULL* const GetInstance() { assert(ms_eAPI == API_NULL); return (RendererNULL*)ms_pInstance; };

        void    SetViewport(const glm::ivec2 /*size*/, const glm::ivec2 /*offset = glm::ivec2(0, 0)*/) {}

        const bool          SetDisplayResolution(const glm::ivec2 size, const glm::ivec2 offset = glm::ivec2(0, 0), const bool fullscreen = false, const unsigned int refreshRate = 0, const bool vsync = true) { m_vScreenSize = size; return true; }
        const glm::ivec2    GetDisplayResolution() const { return m_vScreenSize; }
        const bool          IsFullscreen() const { return true; }
        const bool          GetVSyncStatus() const { return true; };
        const unsigned int  GetDisplayRefreshRate() const { return 0; }
        const PixelFormat   GetBackBufferFormat() const { return PF_NONE; }

        const bool  BeginFrame() { return Renderer::BeginFrame(); }
        void        EndFrame() { Renderer::EndFrame(); }
        void        SwapBuffers() { Renderer::SwapBuffers(); }
        const bool  CopyBackBuffer(Texture* const /*texture*/) { return false; }
        void        Clear(const glm::vec4 /*rgba*/, const float /*z*/, const unsigned int /*stencil*/) {}
        void        DrawVertexBuffer(VertexBuffer* const vb, const unsigned int vtxOffset, const unsigned int primCount, const unsigned int vtxCount, const unsigned int idxOffset) { Renderer::DrawVertexBuffer(vb, vtxOffset, primCount, vtxCount, idxOffset); }

        friend class Renderer;
    };
}

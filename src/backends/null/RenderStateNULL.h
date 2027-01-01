#pragma once

#include <Synesthesia3D/RenderState.h>

namespace Synesthesia3D
{
    class RenderStateNULL : public RenderState
    {
    protected:
        RenderStateNULL() {}
        ~RenderStateNULL() {}

        const bool  SetScissor(const glm::ivec2 /*size*/, const glm::ivec2 /*offset = glm::ivec2(0, 0)*/) { return true; }
        const bool  Flush() { return true; }

        friend class RendererNULL;
    };
}

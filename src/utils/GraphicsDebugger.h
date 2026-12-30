#pragma once

namespace Synesthesia3D
{
    // These load RenderDoc or PIX, if it is installed, so that it can attach to this process later.
    // It has to be there before the graphics device is created.
    const bool LoadRenderDoc();
    const bool LoadPIX();
}

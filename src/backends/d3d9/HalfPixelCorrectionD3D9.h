#pragma once

#include <d3d9.h>

namespace Synesthesia3D
{
    // On Direct3D 9, the centers of the pixels have whole coordinates. On all newer APIs they have half ones, so Direct3D 9 draws
    // everything half a pixel further to the right and down. This moves it back, so that a shader gives the same picture everywhere.
    //
    // Direct3D 9 has no setting for it, and its viewports only take whole numbers. So every vertex shader gets two more instructions,
    // and a constant with the size of half a pixel, which depends on the viewport. The idea is from
    // https://aras-p.info/blog/2016/04/08/solving-dx9-half-pixel-offset/
    namespace HalfPixelCorrectionD3D9
    {
        // The last of the 256 constants of vertex shaders
        const unsigned int CONSTANT_REGISTER = 255;

        // Adds the instructions to a compiled vertex shader (vs_3_0). Fails if the shader has no registers left for them.
        const bool AddTo(std::vector<DWORD>& byteCode);

        // Sets the constant. To be called whenever the viewport may have changed, so also after a change of the render target.
        void Update(IDirect3DDevice9* const device);
    }
}

#include "stdafx.h"

#include "HalfPixelCorrectionD3D9.h"
using namespace Synesthesia3D;

// The format of the byte code is described in d3d9types.h and in "Direct3D Shader Codes" of the Windows driver documentation:
// a version, then instructions, each followed by its parameters. All of them are DWORDs.
namespace
{
    // The compiler takes registers in ascending order, so the last temporary one is free unless a shader needs all 32
    const DWORD TEMPORARY_REGISTER = 31;

    const DWORD REGISTER_MASK = D3DSP_REGTYPE_MASK | D3DSP_REGTYPE_MASK2 | D3DSP_REGNUM_MASK;

    // The bits of a parameter that say which register it is
    const DWORD MakeRegister(const DWORD type, const DWORD index)
    {
        return (type << D3DSP_REGTYPE_SHIFT & D3DSP_REGTYPE_MASK) | (type << D3DSP_REGTYPE_SHIFT2 & D3DSP_REGTYPE_MASK2) | index;
    }

    const DWORD MakeInstruction(const DWORD opcode, const DWORD parameterCount)
    {
        return opcode | parameterCount << D3DSI_INSTLENGTH_SHIFT;
    }

    const DWORD MakeParameter(const DWORD reg, const DWORD writeMaskOrSwizzle)
    {
        return 0x80000000 | reg | writeMaskOrSwizzle;
    }

    // Is this the declaration of the output register for the position?
    const bool DeclaresPosition(const DWORD usage, const DWORD parameter)
    {
        const DWORD outputType = MakeRegister(D3DSPR_OUTPUT, 0);
        return (usage & (D3DSP_DCL_USAGE_MASK | D3DSP_DCL_USAGEINDEX_MASK)) == D3DDECLUSAGE_POSITION
            && (parameter & REGISTER_MASK & ~D3DSP_REGNUM_MASK) == outputType;
    }
}

const bool HalfPixelCorrectionD3D9::AddTo(std::vector<DWORD>& byteCode)
{
    const DWORD temporary = MakeRegister(D3DSPR_TEMP, TEMPORARY_REGISTER);
    const DWORD halfPixel = MakeRegister(D3DSPR_CONST, CONSTANT_REGISTER);
    DWORD position = 0;

    // Let the shader write its position to the temporary register
    for (size_t i = 1; byteCode[i] != D3DSIO_END;)
    {
        const DWORD opcode = byteCode[i] & D3DSI_OPCODE_MASK;
        if (opcode == D3DSIO_COMMENT)
        {
            i += 1 + ((byteCode[i] & D3DSI_COMMENTSIZE_MASK) >> D3DSI_COMMENTSIZE_SHIFT);
            continue;
        }

        const DWORD parameterCount = (byteCode[i] & D3DSI_INSTLENGTH_MASK) >> D3DSI_INSTLENGTH_SHIFT;
        DWORD* const parameters = &byteCode[i + 1];
        i += 1 + parameterCount;

        if (opcode == D3DSIO_DCL)
        {
            if (DeclaresPosition(parameters[0], parameters[1]))
                position = parameters[1] & REGISTER_MASK;
            continue;
        }

        // A definition of a constant has its value after the register
        const bool isDefinition = opcode == D3DSIO_DEF || opcode == D3DSIO_DEFI || opcode == D3DSIO_DEFB;
        for (DWORD p = 0; p < (isDefinition ? 1 : parameterCount); p++)
        {
            const DWORD reg = parameters[p] & REGISTER_MASK;
            if (reg == temporary || reg == halfPixel)
                return false;
            if (position && reg == position)
                parameters[p] = (parameters[p] & ~REGISTER_MASK) | temporary;
        }
    }

    if (!position)
        return false;

    const DWORD correction[] =
    {
        // mad position.xy, temporary.w, halfPixel, temporary
        MakeInstruction(D3DSIO_MAD, 4),
        MakeParameter(position, D3DSP_WRITEMASK_0 | D3DSP_WRITEMASK_1),
        MakeParameter(temporary, D3DSP_REPLICATEALPHA),
        MakeParameter(halfPixel, D3DSP_NOSWIZZLE),
        MakeParameter(temporary, D3DSP_NOSWIZZLE),
        // mov position.zw, temporary
        MakeInstruction(D3DSIO_MOV, 2),
        MakeParameter(position, D3DSP_WRITEMASK_2 | D3DSP_WRITEMASK_3),
        MakeParameter(temporary, D3DSP_NOSWIZZLE)
    };
    byteCode.insert(byteCode.end() - 1, std::begin(correction), std::end(correction));
    return true;
}

void HalfPixelCorrectionD3D9::Update(IDirect3DDevice9* const device)
{
    D3DVIEWPORT9 viewport;
    HRESULT hr = device->GetViewport(&viewport);
    assert(SUCCEEDED(hr));

    // To the left and up. The viewport is 2 units wide and high in clip space.
    const float halfPixel[] = { -1.f / viewport.Width, 1.f / viewport.Height, 0.f, 0.f };
    hr = device->SetVertexShaderConstantF(CONSTANT_REGISTER, halfPixel, 1);
    assert(SUCCEEDED(hr));
}

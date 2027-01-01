#include "stdafx.h"

#include "RenderStateNVRHI.h"
#include "utils/Debug.h"
using namespace Synesthesia3D;

#include "RendererNVRHI.h"
#include "MappingsNVRHI.h"

RenderStateNVRHI::RenderStateNVRHI()
    : m_tRenderStateKey()
    , m_nStencilRef(0)
    , m_bScissorRectSet(false)
{
    Reset();
}

RenderStateNVRHI::~RenderStateNVRHI()
{
}

const bool RenderStateNVRHI::SetScissor(const glm::ivec2 size, const glm::ivec2 offset)
{
    m_tScissorRect = nvrhi::Rect(offset[0], offset[0] + size[0], offset[1], offset[1] + size[1]);
    m_bScissorRectSet = true;
    return true;
}

const nvrhi::Rect RenderStateNVRHI::GetScissorRect(const nvrhi::Viewport& viewport) const
{
    const nvrhi::Rect viewportRect(viewport);

    if (!m_bScissorEnabled || !m_bScissorRectSet)
        return viewportRect;

    // Like D3D9, rendering is limited to the intersection of the viewport and scissor rectangles
    nvrhi::Rect rect;
    rect.minX = std::max(m_tScissorRect.minX, viewportRect.minX);
    rect.minY = std::max(m_tScissorRect.minY, viewportRect.minY);
    rect.maxX = std::max(std::min(m_tScissorRect.maxX, viewportRect.maxX), rect.minX);
    rect.maxY = std::max(std::min(m_tScissorRect.maxY, viewportRect.maxY), rect.minY);
    return rect;
}

void RenderStateNVRHI::Reset()
{
    RenderState::Reset();
}

const bool RenderStateNVRHI::Flush()
{
    if (m_bAlphaTestEnabled)
    {
        // Alpha testing is not supported by modern APIs (it would be silently ignored). Use clip() in the pixel
        // shader instead.
        S3D_DBGPRINT("Error: alpha testing (RenderState::SetAlphaTestEnabled()) is not supported by the NVRHI backends, use clip() in the pixel shader\n");
        assert(false);
    }

    assert(m_eZEnabled != ZB_USEW); // W-buffering is not supported

    // Blending
    Blend srcBlend = m_eColorSrcBlend;
    Blend dstBlend = m_eColorDstBlend;
    if (srcBlend == BLEND_BOTHSRCALPHA)
    {
        srcBlend = BLEND_SRCALPHA;
        dstBlend = BLEND_INVSRCALPHA;
    }
    else if (srcBlend == BLEND_BOTHINVSRCALPHA)
    {
        srcBlend = BLEND_INVSRCALPHA;
        dstBlend = BLEND_SRCALPHA;
    }

    nvrhi::ColorMask colorWriteMask = (nvrhi::ColorMask)0;
    if (m_bColorWriteRed)
        colorWriteMask = colorWriteMask | nvrhi::ColorMask::Red;
    if (m_bColorWriteGreen)
        colorWriteMask = colorWriteMask | nvrhi::ColorMask::Green;
    if (m_bColorWriteBlue)
        colorWriteMask = colorWriteMask | nvrhi::ColorMask::Blue;
    if (m_bColorWriteAlpha)
        colorWriteMask = colorWriteMask | nvrhi::ColorMask::Alpha;

    const bool depthEnabled = m_eZEnabled != ZB_DISABLED;
    const int depthBias = (int)(m_fDepthBias * RendererNVRHI::GetInstance()->GetDepthBiasScale());

    RenderStateKey key = {};
    key.blendEnable = m_bColorBlendEnabled;
    key.srcBlend = (unsigned char)srcBlend;
    key.dstBlend = (unsigned char)dstBlend;
    key.cullMode = (unsigned char)m_eCullMode;
    key.zEnable = depthEnabled;
    key.zFunc = (unsigned char)m_eZFunc;
    key.zWrite = m_bZWriteEnabled && depthEnabled;
    key.colorWriteMask = (unsigned char)colorWriteMask;
    key.stencilEnable = m_bStencilEnabled;
    key.stencilFunc = (unsigned char)m_eStencilFunc;
    key.stencilMask = (unsigned char)m_lStencilMask;
    key.stencilWriteMask = (unsigned char)m_lStencilWriteMask;
    key.stencilFail = (unsigned char)m_eStencilFail;
    key.stencilZFail = (unsigned char)m_eStencilZFail;
    key.stencilPass = (unsigned char)m_eStencilPass;
    key.fillMode = (unsigned char)m_eFillMode;
    key.depthBias = depthBias;
    key.slopeScaledDepthBias = m_fSlopeScaledDepthBias;

    m_tRenderStateKey = key;

    // Blend state (D3D9 applies the same blending and color write mask to all render targets)
    nvrhi::BlendState::RenderTarget blendRT;
    blendRT.blendEnable = m_bColorBlendEnabled;
    blendRT.srcBlend = BlendNVRHI(srcBlend);
    blendRT.destBlend = BlendNVRHI(dstBlend);
    blendRT.blendOp = nvrhi::BlendOp::Add;
    blendRT.srcBlendAlpha = BlendAlphaNVRHI(srcBlend);
    blendRT.destBlendAlpha = BlendAlphaNVRHI(dstBlend);
    blendRT.blendOpAlpha = nvrhi::BlendOp::Add;
    blendRT.colorWriteMask = colorWriteMask;

    nvrhi::BlendState blendState;
    for (unsigned int rt = 0; rt < nvrhi::c_MaxRenderTargets; rt++)
        blendState.targets[rt] = blendRT;

    // Depth-stencil state
    nvrhi::DepthStencilState depthStencilState;
    depthStencilState.depthTestEnable = depthEnabled;
    depthStencilState.depthWriteEnable = m_bZWriteEnabled && depthEnabled;
    depthStencilState.depthFunc = CmpNVRHI(m_eZFunc);
    depthStencilState.stencilEnable = m_bStencilEnabled;
    depthStencilState.stencilReadMask = (uint8_t)m_lStencilMask;
    depthStencilState.stencilWriteMask = (uint8_t)m_lStencilWriteMask;
    depthStencilState.stencilRefValue = (uint8_t)m_lStencilRef;
    depthStencilState.dynamicStencilRef = true;
    depthStencilState.frontFaceStencil.failOp = StencilOpNVRHI(m_eStencilFail);
    depthStencilState.frontFaceStencil.depthFailOp = StencilOpNVRHI(m_eStencilZFail);
    depthStencilState.frontFaceStencil.passOp = StencilOpNVRHI(m_eStencilPass);
    depthStencilState.frontFaceStencil.stencilFunc = CmpNVRHI(m_eStencilFunc);
    depthStencilState.backFaceStencil = depthStencilState.frontFaceStencil; // D3D9 stencil is single sided by default

    // Rasterizer state
    nvrhi::RasterState rasterState;
    rasterState.fillMode = FillNVRHI(m_eFillMode);
    rasterState.cullMode = CullNVRHI(m_eCullMode);
    rasterState.frontCounterClockwise = false;
    rasterState.depthClipEnable = true;
    rasterState.scissorEnable = true; // The scissor rectangle is always provided (see GetScissorRect())
    rasterState.multisampleEnable = false;
    rasterState.depthBias = depthBias;
    rasterState.depthBiasClamp = 0.f;
    rasterState.slopeScaledDepthBias = m_fSlopeScaledDepthBias;

    m_tRenderStateNVRHI.blendState = blendState;
    m_tRenderStateNVRHI.depthStencilState = depthStencilState;
    m_tRenderStateNVRHI.rasterState = rasterState;

    m_tBlendConstantColor = nvrhi::Color(m_vColorBlendFactor[0], m_vColorBlendFactor[1], m_vColorBlendFactor[2], m_vColorBlendFactor[3]);
    m_nStencilRef = (unsigned char)m_lStencilRef;

    return true;
}

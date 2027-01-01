#include "stdafx.h"
#include "RendererTest.h"

using namespace Synesthesia3D;

class StateTest : public NullRendererTest
{
protected:
    static RenderState& GetStates() { return *Renderer::GetInstance()->GetRenderStateManager(); }
};

TEST_F(StateTest, RenderStatesKeepTheirValues)
{
    RenderState& states = GetStates();
    states.SetColorBlendEnabled(true);
    states.SetColorSrcBlend(BLEND_SRCALPHA);
    states.SetColorDstBlend(BLEND_INVSRCALPHA);
    states.SetColorBlendFactor(glm::vec4(0.1f, 0.2f, 0.3f, 0.4f));
    states.SetAlphaTestEnabled(true);
    states.SetAlphaTestFunc(CMP_GREATER);
    states.SetAlphaTestRef(0.5f);
    states.SetCullMode(CULL_CW);
    states.SetFillMode(FILL_WIREFRAME);
    states.SetZEnabled(ZB_DISABLED);
    states.SetZFunc(CMP_NOTEQUAL);
    states.SetZWriteEnabled(false);
    states.SetDepthBias(0.25f);
    states.SetSlopeScaledDepthBias(2.f);
    states.SetColorWriteEnabled(true, false, true, false);
    states.SetScissorEnabled(true);
    states.SetSRGBWriteEnabled(true);
    states.SetStencilEnabled(true);
    states.SetStencilFunc(CMP_LESS);
    states.SetStencilRef(7);
    states.SetStencilMask(0xF0);
    states.SetStencilWriteMask(0x0F);
    states.SetStencilFail(STENCILOP_INCR);
    states.SetStencilZFail(STENCILOP_DECR);
    states.SetStencilPass(STENCILOP_REPLACE);

    EXPECT_TRUE(states.GetColorBlendEnabled());
    EXPECT_EQ(states.GetColorSrcBlend(), BLEND_SRCALPHA);
    EXPECT_EQ(states.GetColorDstBlend(), BLEND_INVSRCALPHA);
    EXPECT_EQ(states.GetColorBlendFactor(), glm::vec4(0.1f, 0.2f, 0.3f, 0.4f));
    EXPECT_TRUE(states.GetAlphaTestEnabled());
    EXPECT_EQ(states.GetAlphaTestFunc(), CMP_GREATER);
    EXPECT_EQ(states.GetAlphaTestRef(), 0.5f);
    EXPECT_EQ(states.GetCullMode(), CULL_CW);
    EXPECT_EQ(states.GetFillMode(), FILL_WIREFRAME);
    EXPECT_EQ(states.GetZEnabled(), ZB_DISABLED);
    EXPECT_EQ(states.GetZFunc(), CMP_NOTEQUAL);
    EXPECT_FALSE(states.GetZWriteEnabled());
    EXPECT_EQ(states.GetDepthBias(), 0.25f);
    EXPECT_EQ(states.GetSlopeScaledDepthBias(), 2.f);
    EXPECT_TRUE(states.GetScissorEnabled());
    EXPECT_TRUE(states.GetSRGBWriteEnabled());
    EXPECT_TRUE(states.GetStencilEnabled());
    EXPECT_EQ(states.GetStencilFunc(), CMP_LESS);
    EXPECT_EQ(states.GetStencilRef(), 7u);
    EXPECT_EQ(states.GetStencilMask(), 0xF0u);
    EXPECT_EQ(states.GetStencilWriteMask(), 0x0Fu);
    EXPECT_EQ(states.GetStencilFail(), STENCILOP_INCR);
    EXPECT_EQ(states.GetStencilZFail(), STENCILOP_DECR);
    EXPECT_EQ(states.GetStencilPass(), STENCILOP_REPLACE);

    bool red, green, blue, alpha;
    states.GetColorWriteEnabled(red, green, blue, alpha);
    EXPECT_TRUE(red && !green && blue && !alpha);
    EXPECT_TRUE(states.GetColorWriteRedEnabled());
    EXPECT_FALSE(states.GetColorWriteGreenEnabled());
    EXPECT_TRUE(states.GetColorWriteBlueEnabled());
    EXPECT_FALSE(states.GetColorWriteAlphaEnabled());

    states.Reset();
    EXPECT_FALSE(states.GetColorBlendEnabled());
    EXPECT_EQ(states.GetColorSrcBlend(), BLEND_ONE);
    EXPECT_EQ(states.GetColorDstBlend(), BLEND_ZERO);
    EXPECT_FALSE(states.GetAlphaTestEnabled());
    EXPECT_EQ(states.GetCullMode(), CULL_CCW);
    EXPECT_EQ(states.GetFillMode(), FILL_SOLID);
    EXPECT_EQ(states.GetZEnabled(), ZB_ENABLED);
    EXPECT_EQ(states.GetZFunc(), CMP_LESSEQUAL);
    EXPECT_TRUE(states.GetZWriteEnabled());
    EXPECT_EQ(states.GetDepthBias(), 0.f);
    EXPECT_EQ(states.GetSlopeScaledDepthBias(), 0.f);
    EXPECT_TRUE(states.GetColorWriteGreenEnabled() && states.GetColorWriteAlphaEnabled());
    EXPECT_FALSE(states.GetScissorEnabled());
    EXPECT_FALSE(states.GetSRGBWriteEnabled());
    EXPECT_FALSE(states.GetStencilEnabled());
    EXPECT_EQ(states.GetStencilFunc(), CMP_ALWAYS);
    EXPECT_EQ(states.GetStencilRef(), 0u);
    EXPECT_EQ(states.GetStencilPass(), STENCILOP_KEEP);
}

TEST_F(StateTest, SamplerSlotsAreIndependent)
{
    SamplerState& states = *Renderer::GetInstance()->GetSamplerStateManager();
    states.SetFilter(3, SF_MIN_MAG_LINEAR_MIP_LINEAR);
    states.SetAnisotropy(3, 4);
    states.SetMipLodBias(3, -1.5f);
    states.SetBorderColor(3, glm::vec4(0.1f, 0.2f, 0.3f, 0.4f));
    states.SetAddressingModeU(3, SAM_CLAMP);
    states.SetAddressingModeV(3, SAM_MIRROR);
    states.SetAddressingModeW(3, SAM_BORDER);
    states.SetSRGBEnabled(3, true);

    EXPECT_EQ(states.GetFilter(3), SF_MIN_MAG_LINEAR_MIP_LINEAR);
    EXPECT_EQ(states.GetAnisotropy(3), 4u);
    EXPECT_EQ(states.GetMipLodBias(3), -1.5f);
    EXPECT_EQ(states.GetBorderColor(3), glm::vec4(0.1f, 0.2f, 0.3f, 0.4f));
    EXPECT_EQ(states.GetAddressingModeU(3), SAM_CLAMP);
    EXPECT_EQ(states.GetAddressingModeV(3), SAM_MIRROR);
    EXPECT_EQ(states.GetAddressingModeW(3), SAM_BORDER);
    EXPECT_TRUE(states.GetSRGBEnabled(3));

    EXPECT_EQ(states.GetFilter(2), SF_MIN_MAG_POINT_MIP_NONE);
    EXPECT_EQ(states.GetAnisotropy(2), 1u);
    EXPECT_EQ(states.GetAddressingModeU(2), SAM_WRAP);
    EXPECT_FALSE(states.GetSRGBEnabled(2));

    states.SetAddressingMode(3, SAM_CLAMP);
    EXPECT_EQ(states.GetAddressingMode(3), SAM_CLAMP);
    states.SetAnisotropy(3, 0);
    EXPECT_EQ(states.GetAnisotropy(3), 1u);
    states.SetAnisotropy(3, 1000);
    EXPECT_EQ(states.GetAnisotropy(3), (unsigned int)MAX_ANISOTROPY);

    states.Reset();
    EXPECT_EQ(states.GetFilter(3), SF_MIN_MAG_POINT_MIP_NONE);
    EXPECT_EQ(states.GetMipLodBias(3), 0.f);
    EXPECT_EQ(states.GetAddressingMode(3), SAM_WRAP);
    EXPECT_FALSE(states.GetSRGBEnabled(3));
}

TEST_F(StateTest, TextureKeepsItsSamplerState)
{
    Texture& texture = *GetResources().GetTexture(GetResources().CreateTexture(PF_A8R8G8B8, TT_3D, 4, 4, 4));
    texture.SetFilter(SF_MIN_MAG_LINEAR_MIP_POINT);
    texture.SetAnisotropy(8);
    texture.SetMipLodBias(0.5f);
    texture.SetBorderColor(glm::vec4(0.1f, 0.2f, 0.3f, 0.4f));
    texture.SetAddressingModeU(SAM_CLAMP);
    texture.SetAddressingModeV(SAM_MIRROR);
    texture.SetAddressingModeW(SAM_BORDER);
    texture.SetSRGBEnabled(true);

    EXPECT_EQ(texture.GetFilter(), SF_MIN_MAG_LINEAR_MIP_POINT);
    EXPECT_EQ(texture.GetAnisotropy(), 8u);
    EXPECT_EQ(texture.GetMipLodBias(), 0.5f);
    EXPECT_EQ(texture.GetBorderColor(), glm::vec4(0.1f, 0.2f, 0.3f, 0.4f));
    EXPECT_EQ(texture.GetAddressingModeU(), SAM_CLAMP);
    EXPECT_EQ(texture.GetAddressingModeV(), SAM_MIRROR);
    EXPECT_EQ(texture.GetAddressingModeW(), SAM_BORDER);
    EXPECT_TRUE(texture.GetSRGBEnabled());

    texture.SetAddressingMode(SAM_WRAP);
    EXPECT_EQ(texture.GetAddressingMode(), SAM_WRAP);
    EXPECT_EQ(texture.GetAddressingModeW(), SAM_WRAP);
}

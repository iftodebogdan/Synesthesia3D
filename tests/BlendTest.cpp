#include "stdafx.h"
#include "RendererTest.h"

using namespace Synesthesia3D;

namespace
{
    const glm::vec4 Source(0.2f, 0.4f, 0.6f, 0.6f);
    const glm::vec4 Destination(0.8f, 0.2f, 0.4f, 0.2f);
    const glm::vec4 Constant(0.4f, 0.6f, 1.f, 0.8f);

    // The factors for colors use the alpha channel for alpha
    glm::vec4 GetFactor(const Blend blend)
    {
        const glm::vec4 one(1.f, 1.f, 1.f, 1.f);
        const auto alpha = [](const glm::vec4& color) { return glm::vec4(color[3], color[3], color[3], color[3]); };
        switch (blend)
        {
        case BLEND_ZERO:            return glm::vec4(0.f, 0.f, 0.f, 0.f);
        case BLEND_ONE:             return one;
        case BLEND_SRCCOLOR:        return Source;
        case BLEND_INVSRCCOLOR:     return glm::vec4(one - Source);
        case BLEND_SRCALPHA:        return alpha(Source);
        case BLEND_INVSRCALPHA:     return glm::vec4(one - alpha(Source));
        case BLEND_DESTALPHA:       return alpha(Destination);
        case BLEND_INVDESTALPHA:    return glm::vec4(one - alpha(Destination));
        case BLEND_DESTCOLOR:       return Destination;
        case BLEND_INVDESTCOLOR:    return glm::vec4(one - Destination);
        case BLEND_BLENDFACTOR:     return Constant;
        case BLEND_INVBLENDFACTOR:  return glm::vec4(one - Constant);
        case BLEND_SRCALPHASAT:
        {
            const float factor = std::min(Source[3], 1.f - Destination[3]);
            return glm::vec4(factor, factor, factor, 1.f);
        }
        default:
            throw std::logic_error("Unknown blend factor");
        }
    }

    const std::vector<Blend> Factors = { BLEND_ZERO, BLEND_ONE, BLEND_SRCCOLOR, BLEND_INVSRCCOLOR, BLEND_SRCALPHA, BLEND_INVSRCALPHA,
        BLEND_DESTALPHA, BLEND_INVDESTALPHA, BLEND_DESTCOLOR, BLEND_INVDESTCOLOR };
}

class BlendTest : public RendererTest
{
protected:
    void TestFactors(const std::function<std::pair<Blend, Blend>(Blend)>& getFactors, const std::vector<Blend>& factors)
    {
        const Image image = DrawInto(CreateTarget(), [&]()
        {
            GetStates().SetColorBlendEnabled(false);
            DrawRect(Destination, { 0, 0, 16, 16 });
            GetStates().SetColorBlendEnabled(true);
            GetStates().SetColorBlendFactor(Constant);
            for (unsigned int i = 0; i < factors.size(); i++)
            {
                GetStates().SetColorSrcBlend(getFactors(factors[i]).first);
                GetStates().SetColorDstBlend(getFactors(factors[i]).second);
                DrawColumn(i, Source);
            }
        });

        for (unsigned int i = 0; i < factors.size(); i++)
        {
            SCOPED_TRACE("factor " + std::to_string(factors[i]));
            const glm::vec4 sourceFactor = GetFactor(getFactors(factors[i]).first), destinationFactor = GetFactor(getFactors(factors[i]).second);
            glm::vec4 expected;
            for (unsigned int channel = 0; channel < 4; channel++)
                expected[channel] = std::min(Source[channel] * sourceFactor[channel] + Destination[channel] * destinationFactor[channel], 1.f);
            EXPECT_PIXEL_NEAR(image, i, 0, expected, 1.6f / 255.f);
        }
    }
};
INSTANTIATE_FOR_ALL_APIS(BlendTest);

TEST_P(BlendTest, MultipliesSource)
{
    TestFactors([](const Blend factor) { return std::make_pair(factor, BLEND_ZERO); }, Factors);
    TestFactors([](const Blend factor) { return std::make_pair(factor, BLEND_ZERO); }, { BLEND_SRCALPHASAT });
}

TEST_P(BlendTest, MultipliesDestination)
{
    TestFactors([](const Blend factor) { return std::make_pair(BLEND_ZERO, factor); }, Factors);
}

TEST_P(BlendTest, UsesConstantFactor)
{
    TestFactors([](const Blend factor) { return std::make_pair(factor, BLEND_ZERO); }, { BLEND_BLENDFACTOR, BLEND_INVBLENDFACTOR });
    TestFactors([](const Blend factor) { return std::make_pair(BLEND_ZERO, factor); }, { BLEND_BLENDFACTOR, BLEND_INVBLENDFACTOR });
}

TEST_P(BlendTest, KeepsConstantFactorWhileUnused)
{
    const Image image = DrawInto(CreateTarget(), [&]()
    {
        GetStates().SetColorBlendFactor(Constant);
        GetStates().SetColorBlendEnabled(false);
        DrawColumn(0, Source);
        GetStates().SetColorBlendEnabled(true);
        GetStates().SetColorSrcBlend(BLEND_BLENDFACTOR);
        GetStates().SetColorDstBlend(BLEND_ZERO);
        DrawColumn(1, glm::vec4(1.f, 1.f, 1.f, 1.f));
    });
    EXPECT_PIXEL(image, 1, 0, Constant);
}

TEST_P(BlendTest, AddsBoth)
{
    TestFactors([](const Blend factor) { return std::make_pair(factor, BLEND_INVSRCALPHA); }, { BLEND_ONE, BLEND_SRCALPHA });
    TestFactors([](const Blend factor) { return std::make_pair(factor, BLEND_ONE); }, { BLEND_ONE });
}

#include "stdafx.h"
#include "RendererTest.h"

using namespace Synesthesia3D;

class BackBufferTest : public RendererTest
{
protected:
    // The picture that would be shown
    Image DrawToBackBuffer(const std::function<void()>& draw) const
    {
        const glm::ivec2 size = GetRenderer().GetDisplayResolution();
        Texture& copy = *GetResources().GetTexture(GetResources().CreateTexture(GetRenderer().GetBackBufferFormat(), TT_2D, size[0], size[1], 1, 1));
        EXPECT_TRUE(GetRenderer().BeginFrame());
        GetRenderer().Clear(glm::vec4(0.f, 0.f, 0.f, 1.f), 1.f, 0);
        draw();
        GetRenderer().EndFrame();
        EXPECT_TRUE(GetRenderer().CopyBackBuffer(&copy));
        GetRenderer().SwapBuffers();
        return Image(copy);
    }

    static void ExpectRect(const Image& image, const Rect& rect)
    {
        for (unsigned int y = 0; y < image.GetHeight(); y++)
            for (unsigned int x = 0; x < image.GetWidth(); x++)
            {
                const bool inside = (int)x >= rect.nLeft && (int)x < rect.nRight && (int)y >= rect.nTop && (int)y < rect.nBottom;
                for (unsigned int channel = 0; channel < 3; channel++)
                    ASSERT_NEAR(image.At(x, y)[channel], inside ? 0.2f * (float)(channel + 1) : 0.f, TOLERANCE_8BIT)
                        << "at pixel " << x << ", " << y << ", channel " << channel;
            }
    }

    const glm::vec4 m_vColor = glm::vec4(0.2f, 0.4f, 0.6f, 1.f);
};
INSTANTIATE_FOR_ALL_APIS(BackBufferTest);

TEST_P(BackBufferTest, IsCopied)
{
    // More frames than there are back buffers
    for (int i = 0; i < 5; i++)
    {
        const Rect rect = { i, 2 * i, i + 10, 2 * i + 5 };
        ExpectRect(DrawToBackBuffer([&]() { DrawRect(m_vColor, rect); }), rect);
    }
}

TEST_P(BackBufferTest, ChangesSize)
{
    for (const glm::ivec2& size : { glm::ivec2(100, 50), glm::ivec2(33, 57), glm::ivec2(320, 200) })
    {
        SCOPED_TRACE(std::to_string(size[0]) + " x " + std::to_string(size[1]));
        Resize(size);
        EXPECT_EQ(GetRenderer().GetDisplayResolution(), size);

        const Rect rect = { size[0] - 9, size[1] - 7, size[0] - 1, size[1] - 1 };
        const Image image = DrawToBackBuffer([&]() { DrawRect(m_vColor, rect); });
        EXPECT_EQ(glm::ivec2(image.GetWidth(), image.GetHeight()), size);
        ExpectRect(image, rect);
    }
}

#include "stdafx.h"
#include "RendererTest.h"

using namespace Synesthesia3D;

class ClearTest : public RendererTest {};
INSTANTIATE_FOR_ALL_APIS(ClearTest);

TEST_P(ClearTest, FillsRenderTarget)
{
    const glm::vec4 color(0.2f, 0.4f, 0.6f, 0.8f);
    RenderTarget& target = CreateTarget();
    DrawFrame([&]()
    {
        target.Enable();
        GetRenderer().Clear(color, 1.f, 0);
        target.Disable();
    });

    const Image image = Read(target);
    for (unsigned int y = 0; y < image.GetHeight(); y++)
        for (unsigned int x = 0; x < image.GetWidth(); x++)
            EXPECT_PIXEL(image, x, y, color);
}

TEST_P(ClearTest, DrawsRect)
{
    RenderTarget& target = CreateTarget();
    DrawFrame([&]()
    {
        target.Enable();
        GetRenderer().Clear(glm::vec4(0.f, 0.f, 0.f, 1.f), 1.f, 0);
        DrawRect(glm::vec4(1.f, 0.5f, 0.25f, 1.f), { 2, 3, 7, 5 });
        target.Disable();
    });

    const Image image = Read(target);
    for (unsigned int y = 0; y < 16; y++)
        for (unsigned int x = 0; x < 16; x++)
            EXPECT_PIXEL(image, x, y, x >= 2 && x < 7 && y >= 3 && y < 5 ? glm::vec4(1.f, 0.5f, 0.25f, 1.f) : glm::vec4(0.f, 0.f, 0.f, 1.f));
}

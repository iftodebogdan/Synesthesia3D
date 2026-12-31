#include "stdafx.h"
#include "RendererTest.h"

using namespace Synesthesia3D;

namespace
{
    struct Channels
    {
        PixelFormat eFormat;
        unsigned int arrBits[4]; // red, green, blue, alpha
    };

    const Channels Formats[] =
    {
        { PF_R8G8B8, { 8, 8, 8, 0 } },
        { PF_X8R8G8B8, { 8, 8, 8, 0 } },
        { PF_A8R8G8B8, { 8, 8, 8, 8 } },
        { PF_A8B8G8R8, { 8, 8, 8, 8 } },
        { PF_G16R16, { 16, 16, 0, 0 } },
        { PF_A16B16G16R16, { 16, 16, 16, 16 } },
        { PF_R16F, { 10, 0, 0, 0 } },
        { PF_G16R16F, { 10, 10, 0, 0 } },
        { PF_A16B16G16R16F, { 10, 10, 10, 10 } },
        { PF_R32F, { 23, 0, 0, 0 } },
        { PF_G32R32F, { 23, 23, 0, 0 } },
        { PF_A32B32G32R32F, { 23, 23, 23, 23 } },
    };
}

TEST(ColorTest, ConvertsToFormatAndBack)
{
    const Vec4f colors[] = { Vec4f(0.1f, 0.4f, 0.7f, 1.f), Vec4f(0.9f, 0.6f, 0.2f, 0.f), Vec4f(1.f, 1.f, 1.f, 1.f) };
    for (const Channels& format : Formats)
    {
        SCOPED_TRACE(Renderer::GetEnumString(format.eFormat));
        std::vector<s3dByte> data(3 * Texture::GetBytesPerPixel(format.eFormat));
        Vec4f result[3];
        ColorUtility::ConvertTo[format.eFormat](colors, data.data(), 3, 1, 1);
        ColorUtility::ConvertFrom[format.eFormat](data.data(), result, 3, 1, 1);

        for (unsigned int i = 0; i < 3; i++)
            for (unsigned int channel = 0; channel < 4; channel++)
                if (format.arrBits[channel])
                    EXPECT_NEAR(result[i][channel], colors[i][channel], 1.f / (float)((1 << format.arrBits[channel]) - 1))
                        << "color " << i << ", channel " << channel;
    }
}

TEST(ColorTest, StoresChannelsInTheOrderOfTheGraphicsApis)
{
    const Vec4f color(1.f, 0.f, 0.f, 1.f);
    s3dByte data[4];
    ColorUtility::ConvertTo[PF_A8R8G8B8](&color, data, 1, 1, 1);
    EXPECT_EQ(std::vector<int>(data, data + 4), (std::vector<int> { 0, 0, 255, 255 }));
    ColorUtility::ConvertTo[PF_A8B8G8R8](&color, data, 1, 1, 1);
    EXPECT_EQ(std::vector<int>(data, data + 4), (std::vector<int> { 255, 0, 0, 255 }));
}

TEST(ColorTest, ConvertsHalfFloats)
{
    for (const float value : { 1.f, -1.f, 0.5f, 1024.f, -0.25f, 65504.f, 0.0001220703125f })
        EXPECT_EQ((float)HalfFloat(value), value);
    EXPECT_EQ((float)HalfFloat(1e6f), 65504.f); // the largest one
}

TEST(ColorTest, PacksBytes)
{
    s3dByte red, green, blue, alpha;
    ColorUtility::ExtractR8G8B8A8(ColorUtility::MakeR8G8B8A8(10, 20, 30, 40), red, green, blue, alpha);
    EXPECT_EQ((std::vector<int> { red, green, blue, alpha }), (std::vector<int> { 10, 20, 30, 40 }));
    ColorUtility::ExtractB8G8R8A8(ColorUtility::MakeB8G8R8A8(10, 20, 30, 40), red, green, blue, alpha);
    EXPECT_EQ((std::vector<int> { red, green, blue, alpha }), (std::vector<int> { 10, 20, 30, 40 }));
    ColorUtility::ExtractR8G8B8(ColorUtility::MakeR8G8B8(50, 60, 70), red, green, blue);
    EXPECT_EQ((std::vector<int> { red, green, blue }), (std::vector<int> { 50, 60, 70 }));
    ColorUtility::ExtractB8G8R8(ColorUtility::MakeB8G8R8(50, 60, 70), red, green, blue);
    EXPECT_EQ((std::vector<int> { red, green, blue }), (std::vector<int> { 50, 60, 70 }));
}

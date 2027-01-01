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
        { PF_R5G6B5, { 5, 6, 5, 0 } },
        { PF_A1R5G5B5, { 5, 5, 5, 1 } },
        { PF_A4R4G4B4, { 4, 4, 4, 4 } },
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
    const glm::vec4 colors[] = { glm::vec4(0.1f, 0.4f, 0.7f, 1.f), glm::vec4(0.9f, 0.6f, 0.2f, 0.f), glm::vec4(1.f, 1.f, 1.f, 1.f) };
    for (const Channels& format : Formats)
    {
        SCOPED_TRACE(Renderer::GetEnumString(format.eFormat));
        std::vector<s3dByte> data(3 * Texture::GetBytesPerPixel(format.eFormat));
        glm::vec4 result[3];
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
    const glm::vec4 color(1.f, 0.f, 0.f, 1.f);
    s3dByte data[4];
    ColorUtility::ConvertTo[PF_A8R8G8B8](&color, data, 1, 1, 1);
    EXPECT_EQ(std::vector<int>(data, data + 4), (std::vector<int> { 0, 0, 255, 255 }));
    ColorUtility::ConvertTo[PF_A8B8G8R8](&color, data, 1, 1, 1);
    EXPECT_EQ(std::vector<int>(data, data + 4), (std::vector<int> { 255, 0, 0, 255 }));
}

TEST(ColorTest, ConvertsHalfFloats)
{
    for (const float value : { 1.f, -1.f, 0.5f, 1024.f, -0.25f, 65504.f, 0.0001220703125f, 0.f, 0.000000059604645f })
        EXPECT_EQ((float)HalfFloat(value), value);
    EXPECT_EQ((float)HalfFloat(1e6f), 65504.f); // the largest one
    EXPECT_EQ((float)HalfFloat(-1e6f), -65504.f);
    EXPECT_EQ((float)HalfFloat(1.0009f), 1.0009765625f); // rounds to the nearest one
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
    ColorUtility::ExtractR5G6B5(ColorUtility::MakeR5G6B5(255, 130, 0), red, green, blue);
    EXPECT_EQ((std::vector<int> { red, green, blue }), (std::vector<int> { 255, 130, 0 }));
}

TEST(ColorTest, KeepsEveryValueOf16BitFormats)
{
    for (const PixelFormat format : { PF_R5G6B5, PF_A1R5G5B5, PF_A4R4G4B4 })
    {
        SCOPED_TRACE(Renderer::GetEnumString(format));
        std::vector<s3dWord> values(65536), result(65536);
        std::iota(values.begin(), values.end(), (s3dWord)0);
        std::vector<glm::vec4> colors(65536);
        ColorUtility::ConvertFrom[format]((const s3dByte*)values.data(), colors.data(), 256, 256, 1);
        ColorUtility::ConvertTo[format](colors.data(), (s3dByte*)result.data(), 256, 256, 1);
        EXPECT_TRUE(result == values);
    }
}

TEST(ColorTest, CompressesToDXT1)
{
    // One color per block of 4x4 pixels, with values that the format can store
    const glm::vec4 colors[] = { glm::vec4(1.f, 0.f, 0.f, 1.f), glm::vec4(0.f, 1.f, 0.f, 1.f), glm::vec4(0.f, 0.f, 1.f, 1.f), glm::vec4(1.f, 1.f, 1.f, 1.f),
        glm::vec4(1.f, 1.f, 0.f, 1.f), glm::vec4(0.f, 1.f, 1.f, 1.f), glm::vec4(1.f, 0.f, 1.f, 1.f), glm::vec4(0.f, 0.f, 0.f, 0.f) };
    for (const glm::ivec2& size : { glm::ivec2(8, 8), glm::ivec2(16, 8), glm::ivec2(8, 16), glm::ivec2(4, 32) })
    {
        SCOPED_TRACE(std::to_string(size[0]) + "x" + std::to_string(size[1]));
        const unsigned int width = size[0], height = size[1];
        std::vector<glm::vec4> pixels(width * height), result(width * height);
        for (unsigned int i = 0; i < pixels.size(); i++)
            pixels[i] = colors[(i / width / 4 * (width / 4) + i % width / 4) % 8];

        std::vector<s3dByte> data(pixels.size() / 2);
        ColorUtility::ConvertTo[PF_DXT1](pixels.data(), data.data(), width, height, 1);
        ColorUtility::ConvertFrom[PF_DXT1](data.data(), result.data(), width, height, 1);
        for (unsigned int i = 0; i < pixels.size(); i++)
            EXPECT_TRUE(IsNear(result[i], pixels[i], TOLERANCE_8BIT)) << "at pixel " << i % width << ", " << i / width;
    }
}

TEST(ColorTest, CompressesBlocksWithSeveralColorsToDXT1)
{
    // Shades of one color, which the format can only store with its two colors in between
    const glm::vec3 color(1.f, 0.5f, 0.25f);
    std::vector<glm::vec4> pixels(16), result(16);
    for (unsigned int i = 0; i < 16; i++)
        pixels[i] = glm::vec4(color * (float)(1 + i % 4) * 0.25f, 1.f);

    s3dByte data[8];
    ColorUtility::ConvertTo[PF_DXT1](pixels.data(), data, 4, 4, 1);
    ColorUtility::ConvertFrom[PF_DXT1](data, result.data(), 4, 4, 1);
    for (unsigned int i = 0; i < 16; i++)
        EXPECT_TRUE(IsNear(result[i], pixels[i], 0.04f)) << "at pixel " << i; // it has 5 bits for red and blue
}

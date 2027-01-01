#include "stdafx.h"
#include "RendererTest.h"

using namespace Synesthesia3D;

class TextureLayoutTest : public NullRendererTest
{
protected:
    Texture& Create(const PixelFormat format, const TextureType type, const unsigned int x, const unsigned int y = 1, const unsigned int z = 1, const unsigned int mips = 0) const
    {
        return *GetResources().GetTexture(GetResources().CreateTexture(format, type, x, y, z, mips));
    }

    // Width, height, depth and bytes of each mip, one after the other in memory
    static void ExpectMips(const Texture& texture, const std::vector<std::array<unsigned int, 4>>& mips)
    {
        ASSERT_EQ(texture.GetMipCount(), mips.size());
        unsigned int offset = 0;
        for (unsigned int i = 0; i < mips.size(); i++)
        {
            SCOPED_TRACE("mip " + std::to_string(i));
            EXPECT_EQ(texture.GetWidth(i), mips[i][0]);
            EXPECT_EQ(texture.GetHeight(i), mips[i][1]);
            EXPECT_EQ(texture.GetDepth(i), mips[i][2]);
            EXPECT_EQ(texture.GetMipSizeBytes(i), mips[i][3]);
            EXPECT_EQ(texture.GetMipOffset(i), offset);
            offset += mips[i][3];
        }
    }
};

TEST_F(TextureLayoutTest, 2D)
{
    ExpectMips(Create(PF_A8R8G8B8, TT_2D, 16, 4), { { 16, 4, 1, 256 }, { 8, 2, 1, 64 }, { 4, 1, 1, 16 }, { 2, 1, 1, 8 }, { 1, 1, 1, 4 } });
}

TEST_F(TextureLayoutTest, SizeThatIsNoPowerOfTwo)
{
    ExpectMips(Create(PF_A8R8G8B8, TT_2D, 13, 5), { { 13, 5, 1, 260 }, { 6, 2, 1, 48 }, { 3, 1, 1, 12 }, { 1, 1, 1, 4 } });
}

TEST_F(TextureLayoutTest, LimitedMips)
{
    ExpectMips(Create(PF_A8R8G8B8, TT_2D, 16, 16, 1, 2), { { 16, 16, 1, 1024 }, { 8, 8, 1, 256 } });
}

TEST_F(TextureLayoutTest, 1D)
{
    ExpectMips(Create(PF_A8R8G8B8, TT_1D, 4), { { 4, 1, 1, 16 }, { 2, 1, 1, 8 }, { 1, 1, 1, 4 } });
}

TEST_F(TextureLayoutTest, 3D)
{
    ExpectMips(Create(PF_A8R8G8B8, TT_3D, 4, 4, 2), { { 4, 4, 2, 128 }, { 2, 2, 1, 16 }, { 1, 1, 1, 4 } });
    ExpectMips(Create(PF_A8R8G8B8, TT_3D, 1, 1, 4), { { 1, 1, 4, 16 }, { 1, 1, 2, 8 }, { 1, 1, 1, 4 } });
}

TEST_F(TextureLayoutTest, Compressed)
{
    ExpectMips(Create(PF_DXT1, TT_2D, 16, 8), { { 16, 8, 1, 64 }, { 8, 4, 1, 16 }, { 4, 2, 1, 8 }, { 2, 1, 1, 8 }, { 1, 1, 1, 8 } });
    ExpectMips(Create(PF_DXT5, TT_2D, 8, 8, 1, 1), { { 8, 8, 1, 64 } });
    ExpectMips(Create(PF_DXT1, TT_2D, 12, 4), { { 12, 4, 1, 24 }, { 6, 2, 1, 16 }, { 3, 1, 1, 8 }, { 1, 1, 1, 8 } });
}

TEST_F(TextureLayoutTest, Cube)
{
    const Texture& texture = Create(PF_A8R8G8B8, TT_CUBE, 4, 4);
    ExpectMips(texture, { { 4, 4, 1, 64 }, { 2, 2, 1, 16 }, { 1, 1, 1, 4 } });
    EXPECT_GE(texture.GetCubeFaceOffset(), 84u);
    EXPECT_GE(texture.GetSize(), texture.GetCubeFaceOffset() * 6);
}

TEST_F(TextureLayoutTest, GeneratesMips)
{
    Texture& texture = Create(PF_A16B16G16R16F, TT_2D, 4, 2);
    ASSERT_EQ(texture.GetMipCount(), 3u);
    HalfFloat* const pixels = (HalfFloat*)texture.GetMipData(0);
    for (unsigned int i = 0; i < 8; i++)
    {
        const float color[] = { (float)i, 2.f, 1.f, 1.f };
        std::copy(color, color + 4, pixels + i * 4);
    }

    EXPECT_TRUE(texture.GenerateMips());
    const HalfFloat* const mip1 = (const HalfFloat*)texture.GetMipData(1);
    EXPECT_EQ((float)mip1[0], 2.5f); // (0 + 1 + 4 + 5) / 4
    EXPECT_EQ((float)mip1[1], 2.f);
    EXPECT_EQ((float)mip1[4], 4.5f); // (2 + 3 + 6 + 7) / 4
    EXPECT_EQ((float)*(const HalfFloat*)texture.GetMipData(2), 3.5f);
}

TEST_F(TextureLayoutTest, GeneratesMipsOfNarrowTextures)
{
    for (const auto& size : { glm::ivec3(8, 1, 1), glm::ivec3(1, 8, 1), glm::ivec3(1, 1, 8) })
    {
        SCOPED_TRACE(size[0] > 1 ? "wide" : size[1] > 1 ? "high" : "deep");
        Texture& texture = Create(PF_A16B16G16R16F, size[2] > 1 ? TT_3D : TT_2D, size[0], size[1], size[2]);
        HalfFloat* const pixels = (HalfFloat*)texture.GetMipData(0);
        for (unsigned int i = 0; i < 8; i++)
            std::fill_n(pixels + i * 4, 4, HalfFloat(1.f + 2.f * i));
        EXPECT_TRUE(texture.GenerateMips());
        const HalfFloat* const mip1 = (const HalfFloat*)texture.GetMipData(1);
        for (unsigned int i = 0; i < 4; i++)
            EXPECT_EQ((float)mip1[i * 4], 2.f + 4.f * i) << "at texel " << i;
        EXPECT_EQ((float)*(const HalfFloat*)texture.GetMipData(3), 8.f);
    }
}

TEST_F(TextureLayoutTest, GeneratesCompressedMips)
{
    // The left half is white, the right half black
    Texture& texture = Create(PF_DXT1, TT_2D, 8, 8);
    std::vector<glm::vec4> pixels(8 * 8, glm::vec4(0.f, 0.f, 0.f, 1.f));
    for (unsigned int i = 0; i < pixels.size(); i++)
        if (i % 8 < 4)
            pixels[i] = glm::vec4(1.f, 1.f, 1.f, 1.f);
    ColorUtility::ConvertTo[PF_DXT1](pixels.data(), texture.GetMipData(0), 8, 8, 1);

    ASSERT_TRUE(texture.GenerateMips());
    for (const unsigned int mip : { 1u, 2u })
    {
        SCOPED_TRACE(mip);
        const unsigned int size = texture.GetWidth(mip);
        glm::vec4 result[4 * 4];
        ColorUtility::ConvertFrom[PF_DXT1](texture.GetMipData(mip), result, 4, 4, 1);
        for (unsigned int y = 0; y < size; y++)
            for (unsigned int x = 0; x < size; x++)
                EXPECT_TRUE(IsNear(result[y * 4 + x], x < size / 2 ? pixels[0] : pixels[4], TOLERANCE_8BIT)) << "at pixel " << x << ", " << y;
    }
}

TEST_F(TextureLayoutTest, KnowsItsKind)
{
    const Texture& volume = Create(PF_A16B16G16R16F, TT_3D, 4, 4, 4);
    EXPECT_EQ(volume.GetTextureType(), TT_3D);
    EXPECT_EQ(volume.GetDimensionCount(), 3u);
    EXPECT_TRUE(volume.IsFloatingPoint());
    EXPECT_FALSE(volume.IsCompressed() || volume.IsDepthStencil() || volume.IsRenderTarget());

    const Texture& compressed = Create(PF_DXT5, TT_2D, 4, 4);
    EXPECT_TRUE(compressed.IsCompressed());
    EXPECT_FALSE(compressed.IsFloatingPoint());
    EXPECT_EQ(Create(PF_A8, TT_1D, 4).GetDimensionCount(), 1u);

    const RenderTarget& target = *GetResources().GetRenderTarget(GetResources().CreateRenderTarget(1, PF_A8R8G8B8, 4u, 4u, false, true, PF_D24S8));
    EXPECT_TRUE(GetResources().GetTexture(target.GetColorBuffer())->IsRenderTarget());
    EXPECT_TRUE(GetResources().GetTexture(target.GetDepthBuffer())->IsDepthStencil());
}

TEST_F(TextureLayoutTest, KnowsWhatIsLocked)
{
    Texture& texture = Create(PF_A8R8G8B8, TT_2D, 8, 8);
    EXPECT_FALSE(texture.IsLocked());
    ASSERT_TRUE(texture.Lock(2, BL_WRITE_ONLY));
    EXPECT_TRUE(texture.IsLocked());
    EXPECT_EQ(texture.GetLockedMip(), 2u);
    texture.Unlock();
    EXPECT_FALSE(texture.IsLocked());

    Texture& cube = Create(PF_A8R8G8B8, TT_CUBE, 8, 8);
    ASSERT_TRUE(cube.Lock(FACE_ZPOS, 1, BL_WRITE_ONLY));
    EXPECT_EQ(cube.GetLockedCubeFace(), FACE_ZPOS);
    EXPECT_EQ(cube.GetLockedMip(), 1u);
    cube.Unlock();
}

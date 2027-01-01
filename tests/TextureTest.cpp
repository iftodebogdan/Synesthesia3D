#include "stdafx.h"
#include "RendererTest.h"

using namespace Synesthesia3D;

class TextureTest : public RendererTest
{
protected:
    // Point filtering, one pixel per texel
    Image DrawTexture(const Texture& texture, const Handle<Texture> handle)
    {
        const Shader shader = CompilePixelShader(R"(
            Sampler2D Map;
            cbuffer Constants { float4 Size; };
            float4 psmain(PIXEL_POSITION) : OUT_COLOR(0) { return SAMPLE_2D(Map, (PIXEL_INDEX + 0.5) / Size.xy); }
        )");
        shader.SetTexture("Map", handle);
        shader.pInput->SetFloat4(shader["Size"], glm::vec4((float)texture.GetWidth(), (float)texture.GetHeight(), 0.f, 0.f));
        return Render(shader, PF_A32B32G32R32F, texture.GetWidth(), texture.GetHeight());
    }

    // 4 texels with the red values 0.2, 0.4, 0.6 and 0.8
    Handle<Texture> CreateRow(const TextureType type) const
    {
        const Handle<Texture> handle = GetResources().CreateTexture(PF_A8R8G8B8, type, 4, 1, 1, 1);
        const s3dByte texels[4][4] = { { 0, 0, 51, 255 }, { 0, 0, 102, 255 }, { 0, 0, 153, 255 }, { 0, 0, 204, 255 } }; // blue, green, red, alpha
        Upload(*GetResources().GetTexture(handle), texels);
        return handle;
    }

    // The red channel at a place in a texture
    float Sample(const Handle<Texture> handle, const float u)
    {
        const Shader shader = CompilePixelShader("Sampler2D Map; cbuffer Constants { float4 Place; }; float4 psmain() : OUT_COLOR(0) { return SAMPLE_2D_LOD(Map, Place.xy, Place.z); }");
        shader.SetTexture("Map", handle);
        shader.pInput->SetFloat4(shader["Place"], glm::vec4(u, 0.5f, 0.f, 0.f));
        return Render(shader, PF_A32B32G32R32F, 1, 1).At(0, 0)[0];
    }

    // Each mip has the number of the mip in the red channel
    // Far enough apart for software drivers that filter with 8 bits
    static const unsigned int MIP_STEP = 32;

    Handle<Texture> CreateNumberedMips(const unsigned int size) const
    {
        const Handle<Texture> handle = GetResources().CreateTexture(PF_A8R8G8B8, TT_2D, size, size);
        Texture& texture = *GetResources().GetTexture(handle);
        for (unsigned int mip = 0; mip < texture.GetMipCount(); mip++)
            Upload(texture, std::vector<s3dByte>(texture.GetMipSizeBytes(mip), (s3dByte)(mip * MIP_STEP)).data(), mip);
        texture.SetFilter(SF_MIN_MAG_LINEAR_MIP_LINEAR);
        return handle;
    }

    // The mip that is read when the texture is made smaller
    float FindMip(const Handle<Texture> handle, const glm::vec2& texelsPerPixel)
    {
        const Shader shader = CompilePixelShader("Sampler2D Map; cbuffer Constants { float4 Scale; }; float4 psmain(PIXEL_POSITION) : OUT_COLOR(0) { return SAMPLE_2D(Map, PIXEL_INDEX * Scale.xy); }");
        const float size = (float)GetResources().GetTexture(handle)->GetWidth();
        shader.SetTexture("Map", handle);
        shader.pInput->SetFloat4(shader["Scale"], glm::vec4(texelsPerPixel[0] / size, texelsPerPixel[1] / size, 0.f, 0.f));
        return Render(shader, PF_A32B32G32R32F).At(8, 8)[0] * 255.f / (float)MIP_STEP;
    }
};
INSTANTIATE_FOR_ALL_APIS(TextureTest);

TEST_P(TextureTest, ReadsFormats)
{
    struct Format
    {
        PixelFormat eFormat;
        std::vector<s3dByte> arrData; // of a texel, or of a block of 4x4
        glm::vec4 vExpected;
        unsigned int nChannels; // that are the same with all APIs
    };

    const auto bytes = [](const auto& values)
    {
        const s3dByte* const data = (const s3dByte*)values.data();
        return std::vector<s3dByte>(data, data + values.size() * sizeof(values[0]));
    };
    typedef std::vector<s3dWord> Words;
    typedef std::vector<HalfFloat> Halves;
    typedef std::vector<float> Floats;

    const Format formats[] =
    {
        { PF_R5G6B5, bytes(Words { 0xF810 }), glm::vec4(1.f, 0.f, 16.f / 31.f, 1.f), 4 },
        { PF_A1R5G5B5, bytes(Words { 0xFC08 }), glm::vec4(1.f, 0.f, 8.f / 31.f, 1.f), 4 },
        { PF_A4R4G4B4, bytes(Words { 0x8F05 }), glm::vec4(1.f, 0.f, 5.f / 15.f, 8.f / 15.f), 4 },
        { PF_L8, { 51 }, glm::vec4(0.2f, 0.f, 0.f, 0.f), 1 },
        { PF_L16, bytes(Words { 13107 }), glm::vec4(0.2f, 0.f, 0.f, 0.f), 1 },
        { PF_A8L8, { 51, 102 }, glm::vec4(0.2f, 0.f, 0.f, 0.f), 1 },
        { PF_X8R8G8B8, { 51, 102, 153, 0 }, glm::vec4(0.6f, 0.4f, 0.2f, 1.f), 4 },
        { PF_A8R8G8B8, { 51, 102, 153, 204 }, glm::vec4(0.6f, 0.4f, 0.2f, 0.8f), 4 },
        { PF_A8B8G8R8, { 51, 102, 153, 204 }, glm::vec4(0.2f, 0.4f, 0.6f, 0.8f), 4 },
        { PF_G16R16, bytes(Words { 13107, 26214 }), glm::vec4(0.2f, 0.4f, 0.f, 0.f), 2 },
        { PF_A16B16G16R16, bytes(Words { 13107, 26214, 39321, 52428 }), glm::vec4(0.2f, 0.4f, 0.6f, 0.8f), 4 },
        { PF_R16F, bytes(Halves { 1.5f }), glm::vec4(1.5f, 0.f, 0.f, 0.f), 1 },
        { PF_G16R16F, bytes(Halves { 1.5f, -2.f }), glm::vec4(1.5f, -2.f, 0.f, 0.f), 2 },
        { PF_A16B16G16R16F, bytes(Halves { 1.5f, -2.f, 3.f, 4.f }), glm::vec4(1.5f, -2.f, 3.f, 4.f), 4 },
        { PF_R32F, bytes(Floats { 1.5f }), glm::vec4(1.5f, 0.f, 0.f, 0.f), 1 },
        { PF_G32R32F, bytes(Floats { 1.5f, -2.f }), glm::vec4(1.5f, -2.f, 0.f, 0.f), 2 },
        { PF_A32B32G32R32F, bytes(Floats { 1.5f, -2.f, 3.f, 4.f }), glm::vec4(1.5f, -2.f, 3.f, 4.f), 4 },
        // The two colors of the block, then which one each texel has
        { PF_DXT1, bytes(Words { 0xF810, 0, 0, 0 }), glm::vec4(1.f, 0.f, 16.f / 31.f, 1.f), 4 },
        { PF_DXT3, bytes(Words { 0x8888, 0x8888, 0x8888, 0x8888, 0xF810, 0, 0, 0 }), glm::vec4(1.f, 0.f, 16.f / 31.f, 8.f / 15.f), 4 },
        { PF_DXT5, bytes(Words { 0x0088, 0, 0, 0, 0xF810, 0, 0, 0 }), glm::vec4(1.f, 0.f, 16.f / 31.f, 136.f / 255.f), 4 }
    };

    for (const Format& format : formats)
    {
        SCOPED_TRACE(Renderer::GetEnumString(format.eFormat));
        if (IsD3D9() && format.eFormat == PF_A8B8G8R8)
            continue; // graphics cards do not have it there
        if (GetAPI() == API_NVRHI_VULKAN && format.eFormat == PF_X8R8G8B8)
            continue; // see docs/KNOWN_ISSUES.md

        // 3x2 texels or blocks, all but the last one zeros
        const unsigned int size = format.arrData.size() >= 8 && format.eFormat >= PF_DXT1 ? 4 : 1;
        std::vector<s3dByte> data(5 * format.arrData.size());
        data.insert(data.end(), format.arrData.begin(), format.arrData.end());

        const Handle<Texture> handle = GetResources().CreateTexture(format.eFormat, TT_2D, 3 * size, 2 * size, 1, 1);
        Texture& texture = *GetResources().GetTexture(handle);
        ASSERT_EQ(texture.GetPixelFormat(), format.eFormat) << "The format was replaced by " << Renderer::GetEnumString(texture.GetPixelFormat());
        ASSERT_EQ(texture.GetMipSizeBytes(0), data.size());
        Upload(texture, data.data());

        const Image image = DrawTexture(texture, handle);
        for (unsigned int y = 0; y < 2 * size; y++)
            for (unsigned int x = 0; x < 3 * size; x++)
                for (unsigned int channel = 0; channel < std::min(format.nChannels, 3u); channel++)
                    EXPECT_NEAR(image.At(x, y)[channel], x >= 2 * size && y >= size ? format.vExpected[channel] : 0.f, 0.005f)
                        << "at pixel " << x << ", " << y << ", channel " << channel;
        if (format.nChannels == 4)
            EXPECT_NEAR(image.At(3 * size - 1, 2 * size - 1)[3], format.vExpected[3], 0.005f);
    }
}

TEST_P(TextureTest, ReadsMips)
{
    const Handle<Texture> handle = GetResources().CreateTexture(PF_A8R8G8B8, TT_2D, 8, 8);
    Texture& texture = *GetResources().GetTexture(handle);
    ASSERT_EQ(texture.GetMipCount(), 4u);
    for (unsigned int mip = 0; mip < 4; mip++)
        Upload(texture, std::vector<s3dByte>(texture.GetMipSizeBytes(mip), (s3dByte)(51 * (mip + 1))).data(), mip);

    const Shader shader = CompilePixelShader("Sampler2D Map; float4 psmain(PIXEL_POSITION) : OUT_COLOR(0) { return SAMPLE_2D_LOD(Map, float2(0.5, 0.5), PIXEL_INDEX.x * 0.5); }");
    shader.SetTexture("Map", handle);

    texture.SetFilter(SF_MIN_MAG_POINT_MIP_POINT);
    const Image nearest = Render(shader);
    texture.SetFilter(SF_MIN_MAG_LINEAR_MIP_LINEAR);
    const Image linear = Render(shader);
    for (unsigned int mip = 0; mip < 4; mip++)
    {
        const float value = 0.2f * (float)(mip + 1);
        EXPECT_PIXEL(nearest, 2 * mip, 0, glm::vec4(value, value, value, value));
        EXPECT_PIXEL(linear, 2 * mip, 0, glm::vec4(value, value, value, value));
        if (mip < 3)
            EXPECT_PIXEL_NEAR(linear, 2 * mip + 1, 0, glm::vec4(value + 0.1f, value + 0.1f, value + 0.1f, value + 0.1f), 2.f / 255.f);
    }
}

TEST_P(TextureTest, ReadsVolume)
{
    const Handle<Texture> handle = GetResources().CreateTexture(PF_A8R8G8B8, TT_3D, 2, 2, 4, 1);
    std::vector<s3dByte> texels;
    for (unsigned int i = 0; i < 16; i++)
        texels.insert(texels.end(), { 0, (s3dByte)(i / 4 * 51), (s3dByte)(i * 16), 255 });
    Upload(*GetResources().GetTexture(handle), texels.data());

    const Shader shader = CompilePixelShader(R"(
        Sampler3D Map;
        float4 psmain(PIXEL_POSITION) : OUT_COLOR(0)
        {
            const float2 index = PIXEL_INDEX;
            return SAMPLE_3D(Map, float3(frac(index.x / 2) + 0.25, index.y / 2 + 0.25, (floor(index.x / 2) + 0.5) / 4));
        }
    )");
    shader.SetTexture("Map", handle);
    const Image image = Render(shader, PF_A8R8G8B8, 8, 2);
    for (unsigned int z = 0; z < 4; z++)
        for (unsigned int y = 0; y < 2; y++)
            for (unsigned int x = 0; x < 2; x++)
                EXPECT_PIXEL(image, z * 2 + x, y, glm::vec4((float)((z * 4 + y * 2 + x) * 16) / 255.f, (float)z * 0.2f, 0.f, 1.f));
}

TEST_P(TextureTest, ReadsCubeFaces)
{
    const Handle<Texture> handle = GetResources().CreateTexture(PF_A8R8G8B8, TT_CUBE, 4, 4, 1, 1);
    Texture& texture = *GetResources().GetTexture(handle);
    for (unsigned int face = 0; face < FACE_MAX; face++)
    {
        ASSERT_TRUE(texture.Lock((CubeFace)face, 0, BL_WRITE_ONLY));
        memset(texture.GetMipData((CubeFace)face, 0), 40 * (face + 1), texture.GetMipSizeBytes(0));
        texture.Update();
        texture.Unlock();
    }

    // In the order of the graphics APIs, which the names in CubeFace do not have
    const glm::vec4 directions[] = { glm::vec4(1.f, 0.f, 0.f, 0.f), glm::vec4(-1.f, 0.f, 0.f, 0.f), glm::vec4(0.f, 1.f, 0.f, 0.f),
        glm::vec4(0.f, -1.f, 0.f, 0.f), glm::vec4(0.f, 0.f, 1.f, 0.f), glm::vec4(0.f, 0.f, -1.f, 0.f) };

    const Shader shader = CompilePixelShader("SamplerCube Map; cbuffer Constants { float4 Direction; }; float4 psmain() : OUT_COLOR(0) { return SAMPLE_CUBE(Map, Direction.xyz); }");
    shader.SetTexture("Map", handle);
    const Image image = DrawInto(CreateTarget(), [&]()
    {
        for (unsigned int face = 0; face < FACE_MAX; face++)
        {
            shader.pInput->SetFloat4(shader["Direction"], directions[face]);
            DrawRect(shader, { (int)face, 0, (int)face + 1, 16 });
        }
    });
    for (unsigned int face = 0; face < FACE_MAX; face++)
    {
        const float value = (float)(40 * (face + 1)) / 255.f;
        EXPECT_PIXEL(image, face, 0, glm::vec4(value, value, value, value));
    }
}

TEST_P(TextureTest, Reads1D)
{
    const Shader shader = CompilePixelShader("Sampler1D Map; float4 psmain(PIXEL_POSITION) : OUT_COLOR(0) { return SAMPLE_1D(Map, (PIXEL_INDEX.x + 0.5) / 4); }");
    shader.SetTexture("Map", CreateRow(TT_1D));
    const Image image = Render(shader, PF_A8R8G8B8, 4, 1);
    for (unsigned int i = 0; i < 4; i++)
        EXPECT_PIXEL(image, i, 0, glm::vec4(0.2f * (float)(i + 1), 0.f, 0.f, 1.f));
}

TEST_P(TextureTest, ReadsCompressedMipsWithPartlyUsedBlocks)
{
    // 3x3 blocks of 4x4 texels, then 2x2 blocks for 6x6 texels
    const Handle<Texture> handle = GetResources().CreateTexture(PF_DXT1, TT_2D, 12, 12, 1, 2);
    Texture& texture = *GetResources().GetTexture(handle);
    const s3dWord red = 0xF800, green = 0x07E0, blue = 0x001F, white = 0xFFFF;
    const s3dWord blocks[4][4] = { { red, 0, 0, 0 }, { green, 0, 0, 0 }, { blue, 0, 0, 0 }, { white, 0, 0, 0 } };
    ASSERT_EQ(texture.GetMipSizeBytes(1), sizeof(blocks));
    Upload(texture, std::vector<s3dByte>(texture.GetMipSizeBytes(0)).data(), 0);
    Upload(texture, blocks, 1);
    texture.SetFilter(SF_MIN_MAG_POINT_MIP_POINT);

    const Shader shader = CompilePixelShader("Sampler2D Map; float4 psmain(PIXEL_POSITION) : OUT_COLOR(0) { return SAMPLE_2D_LOD(Map, (PIXEL_INDEX + 0.5) / 6, 1); }");
    shader.SetTexture("Map", handle);
    const Image image = Render(shader, PF_A8R8G8B8, 6, 6);
    EXPECT_PIXEL(image, 3, 3, glm::vec4(1.f, 0.f, 0.f, 1.f));
    EXPECT_PIXEL(image, 5, 3, glm::vec4(0.f, 1.f, 0.f, 1.f));
    EXPECT_PIXEL(image, 3, 5, glm::vec4(0.f, 0.f, 1.f, 1.f));
    EXPECT_PIXEL(image, 5, 5, glm::vec4(1.f, 1.f, 1.f, 1.f));
}

TEST_P(TextureTest, AddressesOutsideTexels)
{
    const Handle<Texture> handle = CreateRow(TT_2D);
    Texture& texture = *GetResources().GetTexture(handle);
    texture.SetBorderColor(glm::vec4(1.f, 1.f, 1.f, 1.f));
    const std::pair<SamplerAddressingMode, float> modes[] = { { SAM_WRAP, 0.4f }, { SAM_CLAMP, 0.8f }, { SAM_MIRROR, 0.6f }, { SAM_BORDER, 1.f } };
    for (const auto& mode : modes)
    {
        SCOPED_TRACE(Renderer::GetEnumString(mode.first));
        texture.SetAddressingMode(mode.first);
        EXPECT_NEAR(Sample(handle, 1.375f), mode.second, TOLERANCE_8BIT);
    }
}

TEST_P(TextureTest, Filters)
{
    const Handle<Texture> handle = CreateRow(TT_2D);
    Texture& texture = *GetResources().GetTexture(handle);
    texture.SetFilter(SF_MIN_MAG_LINEAR_MIP_NONE);
    EXPECT_NEAR(Sample(handle, 0.25f), 0.3f, 0.01f);
    texture.SetFilter(SF_MIN_MAG_POINT_MIP_NONE);
    EXPECT_NEAR(Sample(handle, 0.3f), 0.4f, TOLERANCE_8BIT);
}

TEST_P(TextureTest, ConvertsFromSRGB)
{
    const Handle<Texture> handle = GetResources().CreateTexture(PF_A8R8G8B8, TT_2D, 1, 1, 1, 1);
    const s3dByte texel[] = { 255, 89, 188, 128 };
    Texture& texture = *GetResources().GetTexture(handle);
    Upload(texture, texel);

    EXPECT_PIXEL_NEAR(DrawTexture(texture, handle), 0, 0, glm::vec4(0.737f, 0.349f, 1.f, 0.502f), 0.001f);
    texture.SetSRGBEnabled(true);
    EXPECT_PIXEL_NEAR(DrawTexture(texture, handle), 0, 0, glm::vec4(0.503f, 0.1f, 1.f, 0.502f), 0.002f);
}

TEST_P(TextureTest, ChoosesMip)
{
    const Handle<Texture> handle = CreateNumberedMips(64);
    Texture& texture = *GetResources().GetTexture(handle);
    EXPECT_NEAR(FindMip(handle, glm::vec2(1.f, 1.f)), 0.f, 0.1f);
    EXPECT_NEAR(FindMip(handle, glm::vec2(4.f, 4.f)), 2.f, 0.1f);
    EXPECT_NEAR(FindMip(handle, glm::vec2(8.f, 1.f)), 3.f, 0.1f);

    texture.SetMipLodBias(1.f);
    EXPECT_NEAR(FindMip(handle, glm::vec2(4.f, 4.f)), 3.f, 0.1f);
    texture.SetMipLodBias(-1.5f);
    EXPECT_NEAR(FindMip(handle, glm::vec2(4.f, 4.f)), 0.5f, 0.1f);
}

TEST_P(TextureTest, AnisotropicFilterReadsLargerMip)
{
    const Handle<Texture> handle = CreateNumberedMips(64);
    GetResources().GetTexture(handle)->SetAnisotropy(16);
    EXPECT_LT(FindMip(handle, glm::vec2(8.f, 1.f)), 1.f);
    EXPECT_NEAR(FindMip(handle, glm::vec2(4.f, 4.f)), 2.f, 0.2f);
}

TEST_P(TextureTest, AddressesAxesIndependently)
{
    // The red channel is x * 0.2, the green one y * 0.2 and the blue one z * 0.2
    const Handle<Texture> handle = GetResources().CreateTexture(PF_A8R8G8B8, TT_3D, 4, 4, 4, 1);
    std::vector<s3dByte> texels;
    for (unsigned int i = 0; i < 64; i++)
        texels.insert(texels.end(), { (s3dByte)(i / 16 * 51), (s3dByte)(i / 4 % 4 * 51), (s3dByte)(i % 4 * 51), 255 });
    Texture& texture = *GetResources().GetTexture(handle);
    Upload(texture, texels.data());
    texture.SetAddressingModeU(SAM_CLAMP);
    texture.SetAddressingModeV(SAM_WRAP);
    texture.SetAddressingModeW(SAM_MIRROR);

    const Shader shader = CompilePixelShader("Sampler3D Map; float4 psmain() : OUT_COLOR(0) { return SAMPLE_3D_LOD(Map, float3(1.375, 1.375, 1.375), 0); }");
    shader.SetTexture("Map", handle);
    EXPECT_PIXEL(Render(shader), 8, 8, glm::vec4(0.6f, 0.2f, 0.4f, 1.f));
}

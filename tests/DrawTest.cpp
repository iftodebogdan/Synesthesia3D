#include "stdafx.h"
#include "RendererTest.h"

using namespace Synesthesia3D;

namespace
{
    const glm::vec4 Nothing(0.f, 0.f, 0.f, 0.f);
    const glm::vec4 White(1.f, 1.f, 1.f, 1.f);

    // The corners of the left and of the right half of the render target
    const glm::vec4 HalfCorners[] =
    {
        glm::vec4(-1.f, 1.f, 0.f, 1.f), glm::vec4(0.f, 1.f, 0.f, 1.f), glm::vec4(-1.f, -1.f, 0.f, 1.f), glm::vec4(0.f, -1.f, 0.f, 1.f),
        glm::vec4(0.f, 1.f, 0.f, 1.f), glm::vec4(1.f, 1.f, 0.f, 1.f), glm::vec4(0.f, -1.f, 0.f, 1.f), glm::vec4(1.f, -1.f, 0.f, 1.f)
    };
    const unsigned int HalfIndices[] = { 0, 1, 2, 2, 1, 3, 4, 5, 6, 6, 5, 7 };
}

class DrawTest : public RendererTest
{
protected:
    // Two rectangles, whose vertices begin at firstVertex
    VertexBuffer& CreateHalves(const IndexBufferFormat indexFormat, const unsigned int firstVertex = 0) const
    {
        IndexBuffer* const indices = GetResources().GetIndexBuffer(GetResources().CreateIndexBuffer(12, indexFormat));
        indices->Lock(BL_WRITE_ONLY);
        for (unsigned int i = 0; i < 12; i++)
            indices->SetIndex(i, firstVertex + HalfIndices[i]);
        indices->Update();
        indices->Unlock();

        VertexFormat* const format = GetResources().GetVertexFormat(GetResources().CreateVertexFormat(1, VAS_POSITION, VAT_FLOAT4, 0));
        VertexBuffer& vertices = *GetResources().GetVertexBuffer(GetResources().CreateVertexBuffer(format, firstVertex + 8, indices));
        vertices.Lock(BL_WRITE_ONLY);
        memset(vertices.GetData(), 0, vertices.GetSize());
        for (unsigned int i = 0; i < 8; i++)
            vertices.Position<glm::vec4>(firstVertex + i) = HalfCorners[i];
        vertices.Update();
        vertices.Unlock();
        return vertices;
    }

    // The arguments are those of Renderer::DrawVertexBuffer()
    Image DrawHalves(VertexBuffer& vertices, const unsigned int vtxOffset = 0, const unsigned int primCount = 0,
        const unsigned int vtxCount = 0, const unsigned int idxOffset = 0) const
    {
        const Shader vertexShader = Compile(SPT_VERTEX,
            "void vsmain(float4 position : POSITION, out float4 outPosition : OUT_POSITION) { outPosition = position; }");
        const Shader pixelShader = CompileColor();
        pixelShader.pInput->SetFloat4(pixelShader["Color"], White);

        return DrawInto(CreateTarget(), [&]()
        {
            vertexShader.pProgram->Enable(vertexShader.pInput);
            pixelShader.pProgram->Enable(pixelShader.pInput);
            GetRenderer().DrawVertexBuffer(&vertices, vtxOffset, primCount, vtxCount, idxOffset);
            pixelShader.pProgram->Disable();
            vertexShader.pProgram->Disable();
        });
    }

    // Shows its texture coordinates, and in blue whether shaders have to care about Direct3D 9's pixel centers
    Shader CompileTexCoord() const
    {
        return CompilePixelShader(R"(
            #if defined(D3D9) && !defined(D3D9_HALF_PIXEL_CORRECTION)
                #define BLUE 1
            #else
                #define BLUE 0
            #endif
            float4 psmain(PIXEL_POSITION, float2 texCoord : TEXCOORD0) : OUT_COLOR(0) { return float4(texCoord, BLUE, 1); }
        )");
    }

    // The coordinates go from 0 to 1 in this rectangle. A pixel shows them at its center.
    static void ExpectTexCoords(const Image& image, const Rect& rect, const float center = 0.5f, const float blue = 0.f)
    {
        for (int y = rect.nTop; y < rect.nBottom; y++)
            for (int x = rect.nLeft; x < rect.nRight; x++)
                EXPECT_PIXEL(image, x, y, glm::vec4((x - rect.nLeft + center) / (rect.nRight - rect.nLeft),
                    (y - rect.nTop + center) / (rect.nBottom - rect.nTop), blue, 1.f));
    }

    static void ExpectHalves(const Image& image, const bool left, const bool right)
    {
        for (const unsigned int y : { 0u, 15u })
            for (const unsigned int x : { 0u, 7u, 8u, 15u })
                EXPECT_PIXEL(image, x, y, (x < 8 ? left : right) ? White : Nothing);
    }
};
INSTANTIATE_FOR_ALL_APIS(DrawTest);

TEST_P(DrawTest, UsesIndices)
{
    ExpectHalves(DrawHalves(CreateHalves(IBF_INDEX16)), true, true);
    ExpectHalves(DrawHalves(CreateHalves(IBF_INDEX32)), true, true);
}

TEST_P(DrawTest, LongIndicesReachEveryVertex)
{
    ExpectHalves(DrawHalves(CreateHalves(IBF_INDEX32, 70000)), true, true);
}

TEST_P(DrawTest, DrawsPartOfBuffer)
{
    VertexBuffer& vertices = CreateHalves(IBF_INDEX16);
    {
        SCOPED_TRACE("first two triangles");
        ExpectHalves(DrawHalves(vertices, 0, 2), true, false);
    }
    {
        SCOPED_TRACE("last two triangles");
        ExpectHalves(DrawHalves(vertices, 0, 2, 0, 6), false, true);
    }
    {
        SCOPED_TRACE("first two triangles, with the vertices of the last ones");
        ExpectHalves(DrawHalves(vertices, 4, 2, 4), false, true);
    }
}

TEST_P(DrawTest, DrawsPartOfBufferWithoutIndices)
{
    VertexBuffer& vertices = CreateRect({ 0, 0, 16, 16 }, glm::ivec2(16, 16));
    const Shader vertexShader = CompilePassThrough();
    const Shader pixelShader = CompileColor();
    pixelShader.pInput->SetFloat4(pixelShader["Color"], White);
    const Image image = DrawInto(CreateTarget(), [&]()
    {
        vertexShader.pProgram->Enable(vertexShader.pInput);
        pixelShader.pProgram->Enable(pixelShader.pInput);
        GetRenderer().DrawVertexBuffer(&vertices, 3, 1);
        pixelShader.pProgram->Disable();
        vertexShader.pProgram->Disable();
    });
    EXPECT_PIXEL(image, 1, 1, Nothing);
    EXPECT_PIXEL(image, 14, 14, White);
}

TEST_P(DrawTest, ReadsVertexAttributes)
{
    struct Attribute
    {
        const char* szName;
        VertexAttributeType eType;
        std::vector<s3dByte> arrData;
        glm::vec4 vExpected; // What is missing is 0, or 1 for the last channel
    };

    const auto bytes = [](const auto& values)
    {
        const s3dByte* const data = (const s3dByte*)values.data();
        return std::vector<s3dByte>(data, data + values.size() * sizeof(values[0]));
    };

    const Attribute attributes[] =
    {
        { "FLOAT1", VAT_FLOAT1, bytes(std::vector<float> { 1.5f }), glm::vec4(1.5f, 0.f, 0.f, 1.f) },
        { "FLOAT2", VAT_FLOAT2, bytes(std::vector<float> { 1.5f, -2.f }), glm::vec4(1.5f, -2.f, 0.f, 1.f) },
        { "FLOAT3", VAT_FLOAT3, bytes(std::vector<float> { 1.5f, -2.f, 3.f }), glm::vec4(1.5f, -2.f, 3.f, 1.f) },
        { "FLOAT4", VAT_FLOAT4, bytes(std::vector<float> { 1.5f, -2.f, 3.f, 4.f }), glm::vec4(1.5f, -2.f, 3.f, 4.f) },
        { "HALF2", VAT_HALF2, bytes(std::vector<HalfFloat> { 1.5f, -2.f }), glm::vec4(1.5f, -2.f, 0.f, 1.f) },
        { "HALF4", VAT_HALF4, bytes(std::vector<HalfFloat> { 1.5f, -2.f, 3.f, 4.f }), glm::vec4(1.5f, -2.f, 3.f, 4.f) },
        { "UBYTE4", VAT_UBYTE4, { 51, 102, 153, 204 }, glm::vec4(0.6f, 0.4f, 0.2f, 0.8f) } // blue, green, red, alpha
    };

    const Shader vertexShader = Compile(SPT_VERTEX, R"(
        void vsmain(float4 position : POSITION, float4 value : TEXCOORD0, out float4 outPosition : OUT_POSITION, out float4 outValue : TEXCOORD0)
        {
            outPosition = position;
            outValue = value;
        }
    )");
    const Shader pixelShader = CompilePixelShader("float4 psmain(PIXEL_POSITION, float4 value : TEXCOORD0) : OUT_COLOR(0) { return value; }");

    for (const Attribute& attribute : attributes)
    {
        SCOPED_TRACE(attribute.szName);
        VertexFormat* const format = GetResources().GetVertexFormat(GetResources().CreateVertexFormat(2,
            VAS_POSITION, VAT_FLOAT4, 0, VAS_TEXCOORD, attribute.eType, 0));
        ASSERT_EQ(format->GetStride(), sizeof(glm::vec4) + attribute.arrData.size());

        const glm::vec4 corners[] = { glm::vec4(-1.f, 1.f, 0.f, 1.f), glm::vec4(3.f, 1.f, 0.f, 1.f), glm::vec4(-1.f, -3.f, 0.f, 1.f) };
        VertexBuffer& vertices = *GetResources().GetVertexBuffer(GetResources().CreateVertexBuffer(format, 3));
        vertices.Lock(BL_WRITE_ONLY);
        for (unsigned int i = 0; i < 3; i++)
        {
            memcpy(vertices.GetData() + i * format->GetStride(), &corners[i], sizeof(glm::vec4));
            memcpy(vertices.GetData() + i * format->GetStride() + sizeof(glm::vec4), attribute.arrData.data(), attribute.arrData.size());
        }
        vertices.Update();
        vertices.Unlock();

        const Image image = DrawInto(CreateTarget(PF_A32B32G32R32F), [&]() { Draw(vertexShader, pixelShader, vertices); });
        EXPECT_PIXEL_NEAR(image, 7, 7, attribute.vExpected, 0.001f);
    }
}

TEST_P(DrawTest, FindsVertexAttributesBySemantic)
{
    const Shader vertexShader = Compile(SPT_VERTEX, R"(
        void vsmain(float4 position : POSITION, float normal : NORMAL, float tangent : TANGENT, float binormal : BINORMAL,
            float texCoord0 : TEXCOORD0, float texCoord1 : TEXCOORD1, float color : COLOR0, float indices : BLENDINDICES, float weight : BLENDWEIGHT,
            out float4 outPosition : OUT_POSITION, out float4 outValues0 : TEXCOORD0, out float4 outValues1 : TEXCOORD1)
        {
            outPosition = position;
            outValues0 = float4(normal, tangent, binormal, texCoord0);
            outValues1 = float4(texCoord1, color, indices, weight);
        }
    )");
    const Shader pixelShader = CompilePixelShader(R"(
        float4 psmain(PIXEL_POSITION, float4 values0 : TEXCOORD0, float4 values1 : TEXCOORD1) : OUT_COLOR(0)
        {
            return PIXEL_INDEX.x < 8 ? values0 : values1;
        }
    )");

    struct Vertex
    {
        glm::vec4 vPosition;
        float arrValues[8] = { 1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 7.f, 8.f };
    };

    VertexFormat* const format = GetResources().GetVertexFormat(GetResources().CreateVertexFormat(9, VAS_POSITION, VAT_FLOAT4, 0,
        VAS_NORMAL, VAT_FLOAT1, 0, VAS_TANGENT, VAT_FLOAT1, 0, VAS_BINORMAL, VAT_FLOAT1, 0, VAS_TEXCOORD, VAT_FLOAT1, 0,
        VAS_TEXCOORD, VAT_FLOAT1, 1, VAS_COLOR, VAT_FLOAT1, 0, VAS_BLENDINDICES, VAT_FLOAT1, 0, VAS_BLENDWEIGHT, VAT_FLOAT1, 0));
    const Vertex data[] = { { glm::vec4(-1.f, 1.f, 0.f, 1.f) }, { glm::vec4(3.f, 1.f, 0.f, 1.f) }, { glm::vec4(-1.f, -3.f, 0.f, 1.f) } };
    VertexBuffer& vertices = *GetResources().GetVertexBuffer(GetResources().CreateVertexBuffer(format, 3));
    ASSERT_EQ(vertices.GetSize(), sizeof(data));
    vertices.Lock(BL_WRITE_ONLY);
    memcpy(vertices.GetData(), data, sizeof(data));
    vertices.Update();
    vertices.Unlock();

    const Image image = DrawInto(CreateTarget(PF_A32B32G32R32F), [&]() { Draw(vertexShader, pixelShader, vertices); });
    EXPECT_PIXEL_NEAR(image, 0, 0, glm::vec4(1.f, 2.f, 3.f, 4.f), 0.001f);
    EXPECT_PIXEL_NEAR(image, 8, 0, glm::vec4(5.f, 6.f, 7.f, 8.f), 0.001f);
}

TEST_P(DrawTest, CullsTriangles)
{
    const auto draw = [this](const Cull cull)
    {
        return DrawInto(CreateTarget(), [&]()
        {
            GetStates().SetCullMode(cull);
            DrawRect(White, { 0, 0, 8, 16 }); // clockwise
            DrawRect(White, { 16, 0, 8, 16 }); // counterclockwise
        });
    };
    const Image none = draw(CULL_NONE), clockwise = draw(CULL_CW), counterclockwise = draw(CULL_CCW);
    EXPECT_PIXEL(none, 4, 4, White);
    EXPECT_PIXEL(none, 12, 4, White);
    EXPECT_PIXEL(clockwise, 4, 4, Nothing);
    EXPECT_PIXEL(clockwise, 12, 4, White);
    EXPECT_PIXEL(counterclockwise, 4, 4, White);
    EXPECT_PIXEL(counterclockwise, 12, 4, Nothing);
}

TEST_P(DrawTest, StaysInScissorRect)
{
    const Image image = DrawInto(CreateTarget(), [this]()
    {
        GetStates().SetScissorEnabled(true);
        GetStates().SetScissor(glm::ivec2(5, 3), glm::ivec2(2, 4));
        DrawRect(White, { 0, 0, 16, 16 });
    });
    for (unsigned int y = 0; y < 16; y++)
        for (unsigned int x = 0; x < 16; x++)
            EXPECT_PIXEL(image, x, y, x >= 2 && x < 7 && y >= 4 && y < 7 ? White : Nothing);
}

TEST_P(DrawTest, FillsViewport)
{
    const Image image = DrawInto(CreateTarget(), [this]()
    {
        GetRenderer().SetViewport(glm::ivec2(4, 8), glm::ivec2(2, 3));
        DrawRect(White, { 0, 0, 16, 16 });
    });
    for (unsigned int y = 0; y < 16; y++)
        for (unsigned int x = 0; x < 16; x++)
            EXPECT_PIXEL(image, x, y, x >= 2 && x < 6 && y >= 3 && y < 11 ? White : Nothing);
}

TEST_P(DrawTest, HasSamePixelCenters)
{
    const Shader vertexShader = CompilePassThrough();
    const Shader pixelShader = CompileTexCoord();
    VertexBuffer& vertices = CreateRect({ 0, 0, 16, 16 }, glm::ivec2(16, 16));
    const auto draw = [&](const std::function<void()>& setViewport)
    {
        return DrawInto(CreateTarget(), [&]()
        {
            vertexShader.pProgram->Enable(vertexShader.pInput);
            pixelShader.pProgram->Enable(pixelShader.pInput);
            setViewport();
            GetRenderer().DrawVertexBuffer(&vertices);
            pixelShader.pProgram->Disable();
            vertexShader.pProgram->Disable();
        });
    };
    ExpectTexCoords(draw([]() {}), { 0, 0, 16, 16 });
    ExpectTexCoords(draw([this]() { GetRenderer().SetViewport(glm::ivec2(4, 8), glm::ivec2(2, 3)); }), { 2, 3, 6, 11 });

    // Disabling a render target returns to the viewport of the previous one
    ExpectTexCoords(draw([this]()
    {
        RenderTarget& other = CreateTarget(PF_A8R8G8B8, 4, 4);
        other.Enable();
        other.Disable();
    }), { 0, 0, 16, 16 });
}

TEST_P(DrawTest, HasSamePixelCentersWithBranches)
{
    const Shader vertexShader = Compile(SPT_VERTEX, R"(
        float4 Scale;
        void vsmain(float4 position : POSITION, float2 texCoord : TEXCOORD0,
            out float4 outPosition : OUT_POSITION, out float2 outTexCoord : TEXCOORD0)
        {
            outTexCoord = texCoord;
            outPosition = position;
            [branch] if (texCoord.x > 0.5)
                outPosition.xw *= Scale.xw;
            else
                outPosition *= Scale.y;
            outPosition.y *= outPosition.w;
        }
    )");
    vertexShader.pInput->SetFloat4(vertexShader["Scale"], glm::vec4(2.f, 1.f, 0.f, 2.f));
    const Shader pixelShader = CompileTexCoord();
    const Image image = DrawInto(CreateTarget(), [&]() { Draw(vertexShader, pixelShader, CreateRect({ 0, 0, 16, 16 }, glm::ivec2(16, 16))); });

    // The right side is twice as far away, so the texture coordinates in between are not linear
    const auto getU = [](const float x) { return x / (2.f - x); };
    for (unsigned int x = 0; x < 16; x++)
        EXPECT_NEAR(image.At(x, 8)[0], getU((x + 0.5f) / 16.f), TOLERANCE_8BIT) << "at pixel " << x;
}

TEST_P(DrawTest, CanHaveOriginalPixelCenters)
{
    DestroyRenderer();
    RendererSettings settings;
    settings.bD3D9HalfPixelCorrection = false;
    CreateRenderer(settings);
    {
        const Shader shader = CompileTexCoord();
        const Image image = Render(shader);
        ExpectTexCoords(image, { 0, 0, 16, 16 }, IsD3D9() ? 0.f : 0.5f, IsD3D9() ? 1.f : 0.f);
    }
    DestroyRenderer(); // The other tests need the default settings
}

TEST_P(DrawTest, WritesSelectedChannels)
{
    const Image image = DrawInto(CreateTarget(), [this]()
    {
        for (unsigned int i = 0; i < 16; i++)
        {
            GetStates().SetColorWriteEnabled((i & 1) != 0, (i & 2) != 0, (i & 4) != 0, (i & 8) != 0);
            DrawColumn(i, White);
        }
    });
    for (unsigned int i = 0; i < 16; i++)
        EXPECT_PIXEL(image, i, 0, glm::vec4(i & 1 ? 1.f : 0.f, i & 2 ? 1.f : 0.f, i & 4 ? 1.f : 0.f, i & 8 ? 1.f : 0.f));
}

TEST_P(DrawTest, DrawsWireframe)
{
    const Image image = DrawInto(CreateTarget(), [this]()
    {
        GetStates().SetFillMode(FILL_WIREFRAME);
        DrawRect(White, { 2, 2, 14, 14 });
    });
    unsigned int count = 0;
    for (unsigned int y = 0; y < 16; y++)
        for (unsigned int x = 0; x < 16; x++)
            count += image.At(x, y)[0] > 0.f;
    EXPECT_GE(count, 40u);
    EXPECT_LE(count, 70u);
    EXPECT_PIXEL(image, 5, 5, Nothing);
    EXPECT_PIXEL(image, 11, 11, Nothing);
}

TEST_P(DrawTest, ConvertsToSRGB)
{
    const Image image = DrawInto(CreateTarget(), [this]()
    {
        GetStates().SetSRGBWriteEnabled(true);
        DrawColumn(0, glm::vec4(0.5f, 0.1f, 1.f, 0.5f));
        GetStates().SetSRGBWriteEnabled(false);
        DrawColumn(1, glm::vec4(0.5f, 0.1f, 1.f, 0.5f));
    });
    EXPECT_PIXEL_NEAR(image, 0, 0, glm::vec4(0.735f, 0.349f, 1.f, 0.5f), 1.6f / 255.f);
    EXPECT_PIXEL(image, 1, 0, glm::vec4(0.5f, 0.1f, 1.f, 0.5f));
}

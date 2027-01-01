#include "stdafx.h"
#include "RendererTest.h"

using namespace Synesthesia3D;

class VertexDataTest : public NullRendererTest
{
protected:
    VertexFormat& CreateFormat() const
    {
        return *GetResources().GetVertexFormat(GetResources().CreateVertexFormat(10,
            VAS_POSITION, VAT_FLOAT3, 0,
            VAS_NORMAL, VAT_HALF4, 0,
            VAS_TANGENT, VAT_FLOAT4, 0,
            VAS_BINORMAL, VAT_FLOAT3, 0,
            VAS_TEXCOORD, VAT_FLOAT2, 0,
            VAS_TEXCOORD, VAT_FLOAT1, 1,
            VAS_COLOR, VAT_UBYTE4, 0,
            VAS_COLOR, VAT_UBYTE4, 1,
            VAS_BLENDINDICES, VAT_UBYTE4, 0,
            VAS_BLENDWEIGHT, VAT_FLOAT4, 0));
    }
};

TEST_F(VertexDataTest, FormatPacksAttributes)
{
    const VertexFormat& format = CreateFormat();
    const unsigned int offsets[] = { 0, 12, 20, 36, 48, 56, 60, 64, 68, 72 };
    ASSERT_EQ(format.GetAttributeCount(), 10u);
    for (unsigned int i = 0; i < 10; i++)
        EXPECT_EQ(format.GetOffset(i), offsets[i]) << "attribute " << i;
    EXPECT_EQ(format.GetStride(), 88u);
    EXPECT_EQ(format.CalculateStride(), 88u);
    EXPECT_EQ(format.GetAttributeSemantic(5), VAS_TEXCOORD);
    EXPECT_EQ(format.GetSemanticIndex(5), 1u);
    EXPECT_EQ(format.GetAttributeType(5), VAT_FLOAT1);
}

TEST_F(VertexDataTest, FormatCanBeInitializedLater)
{
    VertexFormat& format = *GetResources().GetVertexFormat(GetResources().CreateVertexFormat(3));
    format.Initialize(VAS_POSITION, VAT_FLOAT3, 0, VAS_TEXCOORD, VAT_FLOAT1, 0, VAS_COLOR, VAT_UBYTE4, 1);
    EXPECT_EQ(format.GetOffset(1), 12u);
    EXPECT_EQ(format.GetOffset(2), 16u);
    EXPECT_EQ(format.GetAttributeSemantic(2), VAS_COLOR);
    EXPECT_EQ(format.GetSemanticIndex(2), 1u);
    EXPECT_EQ(format.GetStride(), 20u);
}

TEST_F(VertexDataTest, FormatCanHaveGaps)
{
    VertexFormat& format = *GetResources().GetVertexFormat(GetResources().CreateVertexFormat(2));
    format.SetAttribute(0, 4, VAS_POSITION, VAT_FLOAT3, 0);
    format.SetAttribute(1, 24, VAS_TEXCOORD, VAT_FLOAT2, 0);
    format.SetStride(40);
    EXPECT_EQ(format.GetOffset(1), 24u);
    EXPECT_EQ(format.GetStride(), 40u);
    EXPECT_EQ(format.CalculateStride(), 20u);

    const VertexBuffer& vertices = *GetResources().GetVertexBuffer(GetResources().CreateVertexBuffer(&format, 3));
    EXPECT_EQ(vertices.GetSize(), 120u);
    EXPECT_EQ((s3dByte*)&vertices.TexCoord<glm::vec2>(2, 0), vertices.GetData() + 2 * 40 + 24);
}

TEST_F(VertexDataTest, TypesHaveTheirSizes)
{
    const std::pair<VertexAttributeType, unsigned int> sizes[] = { { VAT_FLOAT1, 4 }, { VAT_FLOAT2, 8 }, { VAT_FLOAT3, 12 }, { VAT_FLOAT4, 16 },
        { VAT_HALF2, 4 }, { VAT_HALF4, 8 }, { VAT_UBYTE4, 4 }, { VAT_SHORT2, 4 }, { VAT_SHORT4, 8 } };
    for (const auto& size : sizes)
        EXPECT_EQ(VertexFormat::GetAttributeTypeSize(size.first), size.second) << "type " << size.first;
}

TEST_F(VertexDataTest, FindsAttributes)
{
    const VertexBuffer& vertices = *GetResources().GetVertexBuffer(GetResources().CreateVertexBuffer(&CreateFormat(), 4));
    EXPECT_EQ(vertices.GetElementCount(), 4u);
    EXPECT_EQ(vertices.GetElementSize(), 88u);

    s3dByte* const vertex = vertices.GetData() + 3 * 88;
    EXPECT_EQ((s3dByte*)&vertices.Position<glm::vec3>(3), vertex);
    EXPECT_EQ((s3dByte*)&vertices.Normal<HalfFloat>(3), vertex + 12);
    EXPECT_EQ((s3dByte*)&vertices.Tangent<glm::vec4>(3), vertex + 20);
    EXPECT_EQ((s3dByte*)&vertices.Binormal<glm::vec3>(3), vertex + 36);
    EXPECT_EQ((s3dByte*)&vertices.TexCoord<glm::vec2>(3, 0), vertex + 48);
    EXPECT_EQ((s3dByte*)&vertices.TexCoord<float>(3, 1), vertex + 56);
    EXPECT_EQ((s3dByte*)&vertices.Color<s3dDword>(3, 0), vertex + 60);
    EXPECT_EQ((s3dByte*)&vertices.Color<s3dDword>(3, 1), vertex + 64);
    EXPECT_EQ((s3dByte*)&vertices.BlendIndices<s3dDword>(3), vertex + 68);
    EXPECT_EQ((s3dByte*)&vertices.BlendWeight<glm::vec4>(3), vertex + 72);

    EXPECT_TRUE(vertices.HasPosition() && vertices.HasNormal() && vertices.HasTangent() && vertices.HasBinormal());
    EXPECT_TRUE(vertices.HasTexCoord(0) && vertices.HasTexCoord(1) && vertices.HasColor(0) && vertices.HasColor(1));
    EXPECT_TRUE(vertices.HasBlendIndices() && vertices.HasBlendWeight());
    EXPECT_FALSE(vertices.HasTexCoord(2));
}

TEST_F(VertexDataTest, ReportsMissingAttributes)
{
    VertexFormat* const format = GetResources().GetVertexFormat(GetResources().CreateVertexFormat(1, VAS_FOGCOORD, VAT_FLOAT1, 0));
    const VertexBuffer& vertices = *GetResources().GetVertexBuffer(GetResources().CreateVertexBuffer(format, 1));
    EXPECT_FALSE(vertices.HasPosition() || vertices.HasNormal() || vertices.HasTangent() || vertices.HasBinormal());
    EXPECT_FALSE(vertices.HasTexCoord(0) || vertices.HasColor(0) || vertices.HasBlendIndices() || vertices.HasBlendWeight());
}

TEST_F(VertexDataTest, IndexBufferCanBeReplaced)
{
    IndexBuffer* const first = GetResources().GetIndexBuffer(GetResources().CreateIndexBuffer(3));
    IndexBuffer* const second = GetResources().GetIndexBuffer(GetResources().CreateIndexBuffer(3));
    VertexFormat& format = CreateFormat();
    VertexBuffer& vertices = *GetResources().GetVertexBuffer(GetResources().CreateVertexBuffer(&format, 3, first, BU_DYNAMIC));
    EXPECT_EQ(vertices.GetVertexFormat(), &format);
    EXPECT_EQ(vertices.GetUsage(), BU_DYNAMIC);
    EXPECT_EQ(vertices.GetIndexBuffer(), first);
    vertices.SetIndexBuffer(second);
    EXPECT_EQ(vertices.GetIndexBuffer(), second);
}

TEST_F(VertexDataTest, StoresIndices)
{
    IndexBuffer& small = *GetResources().GetIndexBuffer(GetResources().CreateIndexBuffer(6, IBF_INDEX16));
    const unsigned short shorts[] = { 1, 65535, 3 };
    small.SetIndices(shorts, 3, 2);
    small.SetIndex(5u, 40000);
    EXPECT_EQ(small.GetIndexFormat(), IBF_INDEX16);
    EXPECT_EQ(small.GetSize(), 12u);
    std::vector<unsigned int> stored;
    for (unsigned int i = 2; i < 6; i++)
        stored.push_back(small.GetIndex(i));
    EXPECT_EQ(stored, (std::vector<unsigned int> { 1, 65535, 3, 40000 }));

    IndexBuffer& large = *GetResources().GetIndexBuffer(GetResources().CreateIndexBuffer(4, IBF_INDEX32));
    const unsigned int ints[] = { 70000, 5 };
    large.SetIndices(ints, 2, 1);
    large.SetIndex(3u, 80000);
    EXPECT_EQ(large.GetIndexFormat(), IBF_INDEX32);
    EXPECT_EQ(large.GetIndex(1), 70000u);
    EXPECT_EQ(large.GetIndex(2), 5u);
    EXPECT_EQ(large.GetIndex(3), 80000u);
}

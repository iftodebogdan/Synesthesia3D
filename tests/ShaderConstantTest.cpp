#include "stdafx.h"
#include "RendererTest.h"

using namespace Synesthesia3D;

class ShaderConstantTest : public RendererTest
{
protected:
    // Declares the constants, and writes one expression per column
    Shader CompileColumns(const std::string& constants, const std::vector<std::string>& columns) const
    {
        std::string source = constants + "\nfloat4 psmain(PIXEL_POSITION) : OUT_COLOR(0)\n{\n    const float x = PIXEL_INDEX.x;\n";
        for (unsigned int i = 0; i < columns.size(); i++)
            source += "    if (x == " + std::to_string(i) + ") return " + columns[i] + ";\n";
        return CompilePixelShader(source + "    return 0;\n}\n");
    }

    void ExpectColumns(const Shader& shader, const std::vector<glm::vec4>& expected)
    {
        const Image image = Render(shader, PF_A32B32G32R32F);
        for (unsigned int i = 0; i < expected.size(); i++)
            EXPECT_PIXEL_NEAR(image, i, 0, expected[i], 0.0001f);
    }
};
INSTANTIATE_FOR_ALL_APIS(ShaderConstantTest);

TEST_P(ShaderConstantTest, Floats)
{
    const Shader shader = CompileColumns("float A; float2 B; float3 C; float4 D;",
        { "float4(A, 0, 0, 0)", "float4(B, 0, 0)", "float4(C, 0)", "D" });
    shader.pInput->SetFloat(shader["A"], 1.5f);
    shader.pInput->SetFloat2(shader["B"], glm::vec2(2.f, 3.f));
    shader.pInput->SetFloat3(shader["C"], glm::vec3(4.f, 5.f, 6.f));
    shader.pInput->SetFloat4(shader["D"], glm::vec4(7.f, 8.f, 9.f, -10.f));
    ExpectColumns(shader, { glm::vec4(1.5f, 0.f, 0.f, 0.f), glm::vec4(2.f, 3.f, 0.f, 0.f), glm::vec4(4.f, 5.f, 6.f, 0.f), glm::vec4(7.f, 8.f, 9.f, -10.f) });

    EXPECT_EQ(shader.pInput->GetFloat(shader["A"]), 1.5f);
    EXPECT_EQ(shader.pInput->GetFloat2(shader["B"]), glm::vec2(2.f, 3.f));
    EXPECT_EQ(shader.pInput->GetFloat3(shader["C"]), glm::vec3(4.f, 5.f, 6.f));
    EXPECT_EQ(shader.pInput->GetFloat4(shader["D"]), glm::vec4(7.f, 8.f, 9.f, -10.f));
}

TEST_P(ShaderConstantTest, FloatArrays)
{
    const Shader shader = CompileColumns("float A[3]; float2 B[2]; float3 C[2]; float4 D[2];",
        { "float4(A[0], A[1], A[2], 0)", "float4(B[0], B[1])", "float4(C[0], 0)", "float4(C[1], 0)", "D[0]", "D[1]" });

    const float a[] = { 1.f, 2.f, 3.f };
    const glm::vec2 b[] = { glm::vec2(4.f, 5.f), glm::vec2(6.f, 7.f) };
    const glm::vec3 c[] = { glm::vec3(8.f, 9.f, 10.f), glm::vec3(11.f, 12.f, 13.f) };
    const glm::vec4 d[] = { glm::vec4(14.f, 15.f, 16.f, 17.f), glm::vec4(18.f, 19.f, 20.f, 21.f) };
    shader.pInput->SetFloatArray(shader["A"], a);
    shader.pInput->SetFloatArray(shader["B"], b);
    shader.pInput->SetFloatArray(shader["C"], c);
    shader.pInput->SetFloatArray(shader["D"], d);
    ExpectColumns(shader, { glm::vec4(1.f, 2.f, 3.f, 0.f), glm::vec4(4.f, 5.f, 6.f, 7.f), glm::vec4(8.f, 9.f, 10.f, 0.f), glm::vec4(11.f, 12.f, 13.f, 0.f), d[0], d[1] });

    EXPECT_EQ(shader.pInput->GetFloat(shader["A"], 2), a[2]);
    EXPECT_EQ(shader.pInput->GetFloat2(shader["B"], 1), b[1]);
    EXPECT_EQ(shader.pInput->GetFloat3(shader["C"], 1), c[1]);
    EXPECT_EQ(shader.pInput->GetFloat4(shader["D"], 1), d[1]);
}

TEST_P(ShaderConstantTest, Ints)
{
    const Shader shader = CompileColumns("int A; int2 B; int3 C; int4 D; int E[2]; int4 F[2];",
        { "float4(A, 0, 0, 0)", "float4(B, 0, 0)", "float4(C, 0)", "D", "float4(E[0], E[1], 0, 0)", "F[0]", "F[1]" });
    const int e[] = { 11, 12 };
    const glm::ivec4 f[] = { glm::ivec4(13, 14, 15, 16), glm::ivec4(17, 18, 19, 20) };
    shader.pInput->SetInt(shader["A"], -1);
    shader.pInput->SetInt2(shader["B"], glm::ivec2(2, 3));
    shader.pInput->SetInt3(shader["C"], glm::ivec3(4, 5, 6));
    shader.pInput->SetInt4(shader["D"], glm::ivec4(7, 8, 9, 10));
    shader.pInput->SetIntArray(shader["E"], e);
    shader.pInput->SetIntArray(shader["F"], f);
    ExpectColumns(shader, { glm::vec4(-1.f, 0.f, 0.f, 0.f), glm::vec4(2.f, 3.f, 0.f, 0.f), glm::vec4(4.f, 5.f, 6.f, 0.f), glm::vec4(7.f, 8.f, 9.f, 10.f),
        glm::vec4(11.f, 12.f, 0.f, 0.f), glm::vec4(13.f, 14.f, 15.f, 16.f), glm::vec4(17.f, 18.f, 19.f, 20.f) });

    EXPECT_EQ(shader.pInput->GetInt(shader["A"]), -1);
    EXPECT_EQ(shader.pInput->GetInt2(shader["B"]), glm::ivec2(2, 3));
    EXPECT_EQ(shader.pInput->GetInt3(shader["C"]), glm::ivec3(4, 5, 6));
    EXPECT_EQ(shader.pInput->GetInt4(shader["D"]), glm::ivec4(7, 8, 9, 10));
    EXPECT_EQ(shader.pInput->GetInt(shader["E"], 1), 12);
    EXPECT_EQ(shader.pInput->GetInt4(shader["F"], 1), f[1]);
}

TEST_P(ShaderConstantTest, Bools)
{
    const Shader shader = CompileColumns("bool A; bool B; bool4 C; bool D[3];",
        { "float4(A ? 1 : 0, B ? 1 : 0, 0, 0)", "float4(C.x ? 1 : 0, C.y ? 1 : 0, C.z ? 1 : 0, C.w ? 1 : 0)", "float4(D[0] ? 1 : 0, D[1] ? 1 : 0, D[2] ? 1 : 0, 0)" });
    const bool d[] = { true, false, true };
    shader.pInput->SetBool(shader["A"], true);
    shader.pInput->SetBool(shader["B"], false);
    shader.pInput->SetBool4(shader["C"], glm::bvec4(false, true, true, false));
    shader.pInput->SetBoolArray(shader["D"], d);
    ExpectColumns(shader, { glm::vec4(1.f, 0.f, 0.f, 0.f), glm::vec4(0.f, 1.f, 1.f, 0.f), glm::vec4(1.f, 0.f, 1.f, 0.f) });

    EXPECT_TRUE(shader.pInput->GetBool(shader["A"]));
    EXPECT_FALSE(shader.pInput->GetBool(shader["B"]));
    EXPECT_EQ(shader.pInput->GetBool4(shader["C"]), (glm::bvec4(false, true, true, false)));
    EXPECT_FALSE(shader.pInput->GetBool(shader["D"], 1));
    EXPECT_TRUE(shader.pInput->GetBool(shader["D"], 2));
}

TEST_P(ShaderConstantTest, Matrices)
{
    const Shader shader = CompileColumns("float4x4 A; float3x3 B; float4x4 C[2];",
        { "mul(A, float4(1, 0, 0, 0))", "mul(A, float4(0, 0, 0, 1))", "float4(mul(B, float3(0, 0, 1)), 0)", "mul(C[0], float4(0, 1, 0, 0))", "mul(C[1], float4(0, 0, 1, 0))" });
    glm::mat4 a, c[2];
    glm::mat3 b;
    for (unsigned int row = 0; row < 4; row++)
        for (unsigned int column = 0; column < 4; column++)
        {
            a[column][row] = (float)(10 * row + column);
            c[0][column][row] = 100.f + a[column][row];
            c[1][column][row] = 200.f + a[column][row];
            if (row < 3 && column < 3)
                b[column][row] = 300.f + a[column][row];
        }
    shader.pInput->SetMatrix4x4(shader["A"], a);
    shader.pInput->SetMatrix3x3(shader["B"], b);
    shader.pInput->SetMatrixArray(shader["C"], c);
    ExpectColumns(shader, { glm::vec4(0.f, 10.f, 20.f, 30.f), glm::vec4(3.f, 13.f, 23.f, 33.f), glm::vec4(302.f, 312.f, 322.f, 0.f),
        glm::vec4(101.f, 111.f, 121.f, 131.f), glm::vec4(202.f, 212.f, 222.f, 232.f) });

    EXPECT_EQ(shader.pInput->GetMatrix4x4(shader["A"]), a);
    EXPECT_EQ(shader.pInput->GetMatrix3x3(shader["B"]), b);
    EXPECT_EQ(shader.pInput->GetMatrix4x4(shader["C"], 1), c[1]);
}

TEST_P(ShaderConstantTest, Structs)
{
    // Every member has a register of its own
    struct Light
    {
        glm::vec4 vPosition;
        glm::vec3 vColor;
        float fPadding0;
        float fRadius;
        float arrPadding1[3];
    };
    const Shader shader = CompileColumns("struct Light { float4 Position; float3 Color; float Radius; }; Light A; Light B[2];",
        { "A.Position", "float4(A.Color, A.Radius)", "B[0].Position", "float4(B[0].Color, B[0].Radius)", "B[1].Position", "float4(B[1].Color, B[1].Radius)" });
    const Light lights[] =
    {
        { glm::vec4(1.f, 2.f, 3.f, 4.f), glm::vec3(5.f, 6.f, 7.f), 0.f, 8.f, {} },
        { glm::vec4(9.f, 10.f, 11.f, 12.f), glm::vec3(13.f, 14.f, 15.f), 0.f, 16.f, {} },
        { glm::vec4(17.f, 18.f, 19.f, 20.f), glm::vec3(21.f, 22.f, 23.f), 0.f, 24.f, {} }
    };
    shader.pInput->SetStruct(shader["A"], lights[0]);
    shader.pInput->SetStructArray(shader["B"], lights + 1);
    std::vector<glm::vec4> expected;
    for (const Light& light : lights)
    {
        expected.push_back(light.vPosition);
        expected.push_back(glm::vec4(light.vColor[0], light.vColor[1], light.vColor[2], light.fRadius));
    }
    ExpectColumns(shader, expected);
}

TEST_P(ShaderConstantTest, VertexShaderHasItsOwn)
{
    const Shader vertexShader = Compile(SPT_VERTEX, R"(
        float4 Offset;
        void vsmain(float4 position : POSITION, float2 texCoord : TEXCOORD0, out float4 outPosition : OUT_POSITION, out float2 outTexCoord : TEXCOORD0)
        {
            outPosition = position + Offset;
            outTexCoord = texCoord;
        }
    )");
    const Shader pixelShader = CompileColor();
    vertexShader.pInput->SetFloat4(vertexShader["Offset"], glm::vec4(1.f, 0.f, 0.f, 0.f)); // half of the width
    pixelShader.pInput->SetFloat4(pixelShader["Color"], glm::vec4(0.2f, 0.4f, 0.6f, 0.8f));
    VertexBuffer& vertices = CreateRect({ 0, 0, 8, 16 }, glm::ivec2(16, 16));
    const Image image = DrawInto(CreateTarget(), [&]() { Draw(vertexShader, pixelShader, vertices); });
    EXPECT_PIXEL(image, 7, 0, glm::vec4(0.f, 0.f, 0.f, 0.f));
    EXPECT_PIXEL(image, 8, 0, glm::vec4(0.2f, 0.4f, 0.6f, 0.8f));
}

TEST_P(ShaderConstantTest, SmallBoolVectors)
{
    const Shader shader = CompileColumns("bool2 A; bool3 B;",
        { "float4(A.x ? 1 : 0, A.y ? 1 : 0, 0, 0)", "float4(B.x ? 1 : 0, B.y ? 1 : 0, B.z ? 1 : 0, 0)" });
    shader.pInput->SetBool2(shader["A"], glm::bvec2(false, true));
    shader.pInput->SetBool3(shader["B"], glm::bvec3(true, false, true));
    ExpectColumns(shader, { glm::vec4(0.f, 1.f, 0.f, 0.f), glm::vec4(1.f, 0.f, 1.f, 0.f) });

    EXPECT_EQ(shader.pInput->GetBool2(shader["A"]), (glm::bvec2(false, true)));
    EXPECT_EQ(shader.pInput->GetBool3(shader["B"]), (glm::bvec3(true, false, true)));
}

TEST_P(ShaderConstantTest, MatricesThatAreNotSquare)
{
    const Shader shader = CompileColumns("float4x3 A; float4x2 B;",
        { "mul(A, float3(1, 0, 0))", "mul(A, float3(0, 0, 1))", "mul(B, float2(0, 1))" });
    glm::mat3x4 a; // GLM names the columns first
    glm::mat2x4 b;
    for (unsigned int row = 0; row < 4; row++)
    {
        for (unsigned int column = 0; column < 3; column++)
            a[column][row] = (float)(10 * row + column);
        for (unsigned int column = 0; column < 2; column++)
            b[column][row] = 100.f + (float)(10 * row + column);
    }
    shader.pInput->SetMatrix(shader["A"], a);
    shader.pInput->SetMatrix(shader["B"], b);
    ExpectColumns(shader, { glm::vec4(0.f, 10.f, 20.f, 30.f), glm::vec4(2.f, 12.f, 22.f, 32.f), glm::vec4(101.f, 111.f, 121.f, 131.f) });
    EXPECT_EQ((shader.pInput->GetMatrix<float, 4, 3>(shader["A"])), a);
}

TEST_P(ShaderConstantTest, ReadsOnlyTheCallersData)
{
    // Nothing behind the first page can be read or written
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    char* const pages = (char*)VirtualAlloc(nullptr, 2 * info.dwPageSize, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    ASSERT_NE(pages, nullptr);
    DWORD oldProtection;
    ASSERT_TRUE(VirtualProtect(pages + info.dwPageSize, info.dwPageSize, PAGE_NOACCESS, &oldProtection));

    const Shader shader = CompileColumns("float A[3]; float3 B[2]; float3x3 C;",
        { "float4(A[0], A[1], A[2], 0)", "float4(B[0] + B[1], 0)", "float4(mul(C, float3(1, 1, 1)), 0)" });
    const auto atEnd = [&](const auto& values)
    {
        return (const float*)memcpy(pages + info.dwPageSize - sizeof(values), &values, sizeof(values));
    };
    glm::mat3 c;
    c[2][1] = 5.f;
    const float a[] = { 1.f, 2.f, 3.f };
    const float b[] = { 1.f, 2.f, 3.f, 10.f, 20.f, 30.f };
    shader.pInput->SetFloatArray(shader["A"], atEnd(a));
    shader.pInput->SetFloatArray(shader["B"], atEnd(b));
    shader.pInput->SetMatrixArray(shader["C"], (const glm::mat3*)atEnd(c));
    ExpectColumns(shader, { glm::vec4(1.f, 2.f, 3.f, 0.f), glm::vec4(11.f, 22.f, 33.f, 0.f), glm::vec4(1.f, 6.f, 1.f, 0.f) });

    const glm::mat3* const result = new (pages + info.dwPageSize - sizeof(glm::mat3)) glm::mat3(shader.pInput->GetMatrix3x3(shader["C"]));
    EXPECT_EQ(*result, c);
    VirtualFree(pages, 0, MEM_RELEASE);
}

TEST_P(ShaderConstantTest, PartlyUsedOnes)
{
    // Direct3D 9 only has registers for what the shader uses
    const Shader shader = CompileColumns("float4x4 A; float4 B; float C[4]; float4 D;",
        { "mul(A, float4(1, 0, 0, 0))", "B", "float4(C[0], 0, 0, 0)", "D" });
    glm::mat4 a;
    for (unsigned int row = 0; row < 4; row++)
        for (unsigned int column = 0; column < 4; column++)
            a[column][row] = (float)(10 * row + column);
    const float c[] = { 1.f, 2.f, 3.f, 4.f };
    shader.pInput->SetFloat4(shader["B"], glm::vec4(5.f, 6.f, 7.f, 8.f));
    shader.pInput->SetFloat4(shader["D"], glm::vec4(9.f, 10.f, 11.f, 12.f));
    shader.pInput->SetMatrix4x4(shader["A"], a);
    shader.pInput->SetFloatArray(shader["C"], c);
    ExpectColumns(shader, { glm::vec4(0.f, 10.f, 20.f, 30.f), glm::vec4(5.f, 6.f, 7.f, 8.f), glm::vec4(1.f, 0.f, 0.f, 0.f), glm::vec4(9.f, 10.f, 11.f, 12.f) });
}

TEST_P(ShaderConstantTest, FlowControl)
{
    // Direct3D 9 has registers of their own for these
    const Shader shader = CompilePixelShader(R"(
        int Count;
        bool2 Flags[2];
        float4 Step;
        float4 psmain() : OUT_COLOR(0)
        {
            float4 sum = 0;
            [loop] for (int i = 0; i < Count; i++)
                sum += Step;
            [branch] if (Flags[1].x)
                sum.z += Step.w;
            [branch] if (Flags[1].y)
                sum.w += Step.w;
            return sum;
        }
    )");
    if (IsD3D9())
    {
        EXPECT_EQ(shader.Describe("Count").eRegisterType, RT_INT4);
        EXPECT_EQ(shader.Describe("Flags").eRegisterType, RT_BOOL);
    }
    shader.pInput->SetInt(shader["Count"], 100000);
    EXPECT_EQ(shader.pInput->GetInt(shader["Count"]), 100000);

    const glm::bvec2 flags[] = { glm::bvec2(false, true), glm::bvec2(true, false) };
    shader.pInput->SetInt(shader["Count"], 3);
    shader.pInput->SetBoolArray(shader["Flags"], flags);
    shader.pInput->SetFloat4(shader["Step"], glm::vec4(1.f, 2.f, 0.f, 4.f));
    EXPECT_PIXEL_NEAR(Render(shader, PF_A32B32G32R32F), 8, 8, glm::vec4(3.f, 6.f, 4.f, 12.f), 0.0001f);
    EXPECT_EQ(shader.pInput->GetInt(shader["Count"]), 3);
    EXPECT_EQ(shader.pInput->GetBool2(shader["Flags"], 0), flags[0]);
    EXPECT_EQ(shader.pInput->GetBool2(shader["Flags"], 1), flags[1]);
}

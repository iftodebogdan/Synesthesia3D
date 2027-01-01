#include "stdafx.h"
#include "RendererTest.h"

using namespace Synesthesia3D;

#include "DebugOutput.h"

#include <Synesthesia3D/utils/Hash.h>

class ShaderProgramTest : public RendererTest {};
INSTANTIATE_FOR_ALL_APIS(ShaderProgramTest);

TEST_P(ShaderProgramTest, ListsConstants)
{
    const Shader shader = CompilePixelShader(R"(
        Sampler2D Map;
        cbuffer Constants { float4 Tint; float4x4 Transform; float Weights[3]; };
        float4 psmain() : OUT_COLOR(0) { return mul(Transform, SAMPLE_2D(Map, Tint.xy)) * (Weights[0] + Weights[1] + Weights[2]); }
    )");
    EXPECT_EQ(shader.pProgram->GetProgramType(), SPT_PIXEL);
    EXPECT_STREQ(shader.pProgram->GetEntryPoint(), "psmain");
    EXPECT_STREQ(shader.pProgram->GetCompilationErrors(), "");
    EXPECT_EQ(shader.pInput->GetAssociatedShaderProgram(), shader.pProgram);
    EXPECT_EQ(shader.pInput->GetInputCount(), 4u);
    EXPECT_EQ(shader.pProgram->GetConstantTable().size(), 4u);

    EXPECT_EQ(shader.Describe("Map").eRegisterType, RT_SAMPLER);
    EXPECT_EQ(shader.Describe("Map").eInputType, IT_SAMPLER2D);
    EXPECT_EQ(shader.Describe("Tint").eInputType, IT_FLOAT);
    EXPECT_EQ(shader.Describe("Tint").nColumns, 4u);
    EXPECT_EQ(shader.Describe("Transform").nRows, 4u);
    EXPECT_EQ(shader.Describe("Transform").nColumns, 4u);
    EXPECT_EQ(shader.Describe("Weights").nArrayElements, 3u);

    unsigned int handle = 0;
    EXPECT_TRUE(shader.pInput->GetInputHandleByNameHash(S3DHASH("Tint"), handle));
    EXPECT_EQ(handle, shader["Tint"]);
    EXPECT_FALSE(shader.pInput->GetInputHandleByName("Unknown", handle));
    EXPECT_FALSE(shader.pInput->GetInputHandleByNameHash(S3DHASH("Unknown"), handle));
}

TEST_P(ShaderProgramTest, ListsTextureOnce)
{
    const Shader shader = CompilePixelShader("Sampler2D Map; float4 Tint; float4 psmain() : OUT_COLOR(0) { return SAMPLE_2D(Map, Tint.xy); }");
    EXPECT_EQ(shader.pInput->GetInputCount(), 2u);
    EXPECT_EQ(shader.Describe("Map").eInputType, IT_SAMPLER2D);
}

#ifndef _DEBUG // where a mistake in a shader asserts
TEST_P(ShaderProgramTest, ReportsMistakes)
{
    const std::string path = CreateTemporaryFile();
    std::ofstream(path) << "float4 psmain() : COLOR0 { return unknown; }";
    const ShaderProgram& program = *GetResources().GetShaderProgram(GetResources().CreateShaderProgram(path.c_str(), SPT_PIXEL));
    DeleteFileA(path.c_str());

    EXPECT_EQ(program.GetFilePath(), path);
    EXPECT_STREQ(program.GetEntryPoint(), "psmain");
    EXPECT_NE(std::string(program.GetCompilationErrors()).find("unknown"), std::string::npos) << program.GetCompilationErrors();
    DebugOutput::Take(); // the same message
}
#endif

TEST_P(ShaderProgramTest, ReportsMissingRegisters)
{
    const std::string path = CreateTemporaryFile();
    std::ofstream(path) <<
        "#ifdef D3D9\n#define SV_Position POSITION\n#endif\n"
        "float4 Offsets[256];\n"
        "float4 vsmain(float4 position : POSITION) : SV_Position { return position + Offsets[(int)position.x]; }\n";
    const ShaderProgram& program = *GetResources().GetShaderProgram(GetResources().CreateShaderProgram(path.c_str(), SPT_VERTEX));
    DeleteFileA(path.c_str());

    // The half-pixel correction needs one of the 256 constants
    EXPECT_EQ(std::string(program.GetCompilationErrors()).find("bD3D9HalfPixelCorrection") != std::string::npos, IsD3D9()) << program.GetCompilationErrors();
    if (IsD3D9())
        DebugOutput::Take(); // the same message
}

TEST_P(ShaderProgramTest, UsesOtherEntryPoint)
{
    const std::string path = CreateTemporaryFile();
    std::ofstream(path) <<
        "#ifdef D3D9\n#define SV_Target COLOR0\n#endif\n"
        "float4 psmain() : SV_Target { return 0; }\n"
        "float4 other() : SV_Target { return float4(0.2, 0.4, 0.6, 0.8); }\n";
    Shader shader;
    shader.pProgram = GetResources().GetShaderProgram(GetResources().CreateShaderProgram(path.c_str(), SPT_PIXEL, "other"));
    DeleteFileA(path.c_str());
    ASSERT_STREQ(shader.pProgram->GetCompilationErrors(), "");
    EXPECT_STREQ(shader.pProgram->GetEntryPoint(), "other");
    EXPECT_EQ(shader.pProgram->GetFilePath(), path);
    shader.pInput = GetResources().GetShaderInput(GetResources().CreateShaderInput(shader.pProgram));
    EXPECT_PIXEL(Render(shader), 8, 8, glm::vec4(0.2f, 0.4f, 0.6f, 0.8f));
}

TEST_P(ShaderProgramTest, InputsAreIndependent)
{
    const Shader red = CompileColor();
    Shader green = red;
    green.pInput = GetResources().GetShaderInput(GetResources().CreateShaderInput(green.pProgram));
    red.pInput->SetFloat4(red["Color"], glm::vec4(1.f, 0.f, 0.f, 0.f));
    green.pInput->SetFloat4(green["Color"], glm::vec4(0.f, 1.f, 0.f, 0.f));

    const Image image = DrawInto(CreateTarget(), [&]()
    {
        DrawRect(red, { 0, 0, 4, 16 });
        DrawRect(green, { 4, 0, 8, 16 });
        DrawRect(red, { 8, 0, 12, 16 });
    });
    EXPECT_PIXEL(image, 2, 8, glm::vec4(1.f, 0.f, 0.f, 0.f));
    EXPECT_PIXEL(image, 6, 8, glm::vec4(0.f, 1.f, 0.f, 0.f));
    EXPECT_PIXEL(image, 10, 8, glm::vec4(1.f, 0.f, 0.f, 0.f));
}

TEST_P(ShaderProgramTest, CommitsChangesWhileEnabled)
{
    const Shader vertexShader = CompilePassThrough(), pixelShader = CompileColor();
    VertexBuffer& left = CreateRect({ 0, 0, 4, 16 }, glm::ivec2(16, 16)), &middle = CreateRect({ 4, 0, 8, 16 }, glm::ivec2(16, 16)),
        &right = CreateRect({ 8, 0, 16, 16 }, glm::ivec2(16, 16));
    const Image image = DrawInto(CreateTarget(), [&]()
    {
        vertexShader.pProgram->Enable(vertexShader.pInput);
        pixelShader.pInput->SetFloat4(pixelShader["Color"], glm::vec4(1.f, 0.f, 0.f, 0.f));
        pixelShader.pProgram->Enable(pixelShader.pInput);
        GetRenderer().DrawVertexBuffer(&left);
        pixelShader.pInput->SetFloat4(pixelShader["Color"], glm::vec4(0.f, 1.f, 0.f, 0.f));
        pixelShader.pProgram->CommitShaderInput(pixelShader.pInput);
        GetRenderer().DrawVertexBuffer(&middle);
        pixelShader.pInput->SetFloat4(pixelShader["Color"], glm::vec4(0.f, 0.f, 1.f, 0.f));
        pixelShader.pProgram->CommitShaderInput();
        GetRenderer().DrawVertexBuffer(&right);
        pixelShader.pProgram->Disable();
        vertexShader.pProgram->Disable();
    });
    EXPECT_PIXEL(image, 2, 8, glm::vec4(1.f, 0.f, 0.f, 0.f));
    EXPECT_PIXEL(image, 6, 8, glm::vec4(0.f, 1.f, 0.f, 0.f));
    EXPECT_PIXEL(image, 12, 8, glm::vec4(0.f, 0.f, 1.f, 0.f));
}

TEST_P(ShaderProgramTest, VertexShaderHasItsOwnTextures)
{
    const Shader vertexShader = Compile(SPT_VERTEX, R"(
        Sampler2D Colors;
        void vsmain(float4 position : POSITION, float2 texCoord : TEXCOORD0,
            out float4 outColor : TEXCOORD0, out float4 outPosition : OUT_POSITION)
        {
            outColor = SAMPLE_2D_LOD(Colors, float2(0.4, 0.5), 0);
            outPosition = position;
        }
    )");
    const Shader pixelShader = CompilePixelShader(R"(
        Sampler2D Map;
        float4 psmain(float4 color : TEXCOORD0) : OUT_COLOR(0) { return float4(color.rg, SAMPLE_2D_LOD(Map, float2(0.5, 0.5), 0).rg); }
    )");

    // One is read without filtering, the other one between two texels
    const glm::vec4 colors[] = { glm::vec4(0.2f, 0.4f, 0.f, 0.f), glm::vec4(1.f, 1.f, 0.f, 0.f) };
    const glm::vec4 map[] = { glm::vec4(0.f, 0.2f, 0.f, 0.f), glm::vec4(1.f, 0.6f, 0.f, 0.f) };
    const auto create = [&](const glm::vec4* const texels, const SamplerFilter filter)
    {
        const Handle<Texture> handle = GetResources().CreateTexture(PF_A32B32G32R32F, TT_2D, 2, 1, 1, 1);
        Upload(*GetResources().GetTexture(handle), texels);
        GetResources().GetTexture(handle)->SetFilter(filter);
        return handle;
    };
    vertexShader.SetTexture("Colors", create(colors, SF_MIN_MAG_POINT_MIP_NONE));
    pixelShader.SetTexture("Map", create(map, SF_MIN_MAG_LINEAR_MIP_NONE));

    VertexBuffer& vertices = CreateRect({ 0, 0, 16, 16 }, glm::ivec2(16, 16));
    const Image image = DrawInto(CreateTarget(), [&]() { Draw(vertexShader, pixelShader, vertices); });
    EXPECT_PIXEL(image, 8, 8, glm::vec4(0.2f, 0.4f, 0.5f, 0.4f));
}

TEST_P(ShaderProgramTest, CanBeReleased)
{
    const std::string path = CreateTemporaryFile();
    std::ofstream(path) << "#ifdef D3D9\n#define SV_Target COLOR0\n#endif\nfloat4 psmain() : SV_Target { return 0; }\n";
    const unsigned int programs = GetResources().GetShaderProgramCount(), inputs = GetResources().GetShaderInputCount();
    const Handle<ShaderProgram> program = GetResources().CreateShaderProgram(path.c_str(), SPT_PIXEL);
    DeleteFileA(path.c_str());
    const Handle<ShaderInput> input = GetResources().CreateShaderInput(GetResources().GetShaderProgram(program));
    EXPECT_EQ(GetResources().GetShaderProgramCount(), programs + 1);
    EXPECT_EQ(GetResources().GetShaderInputCount(), inputs + 1);

    GetResources().ReleaseShaderInput(input);
    GetResources().ReleaseShaderProgram(program);
    EXPECT_EQ(GetResources().GetShaderInput(input), nullptr);
    EXPECT_EQ(GetResources().GetShaderProgram(program), nullptr);
    EXPECT_EQ(GetResources().GetShaderProgramCount(), programs);
    EXPECT_EQ(GetResources().GetShaderInputCount(), inputs);
}

TEST(HashTest, IsKnownWhenCompiling)
{
    static_assert(S3DHASH("a") != S3DHASH("b"), "");
    EXPECT_EQ(S3DHASH(""), 0u);
    EXPECT_NE(S3DHASH("ab"), S3DHASH("ba"));
    EXPECT_EQ(S3DHASH(std::string("Color").c_str()), S3DHASH("Color"));
}

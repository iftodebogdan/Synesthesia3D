#include "stdafx.h"
#include "DebugOutput.h"
#include "RendererTest.h"

using namespace Synesthesia3D;

class RendererCreationTest : public RendererTest {};
INSTANTIATE_FOR_ALL_APIS(RendererCreationTest);

TEST_P(RendererCreationTest, OnlyOneExists)
{
    Renderer* const renderer = Renderer::GetInstance();
    EXPECT_EQ(Renderer::GetAPI(), GetAPI());
    EXPECT_EQ(Renderer::CreateInstance(API_NULL), Result::ALREADY_EXISTS);
    EXPECT_EQ(Renderer::GetInstance(), renderer);
}

TEST_P(RendererCreationTest, CanBeRepeated)
{
    DestroyRenderer();
    EXPECT_EQ(Renderer::GetInstance(), nullptr);
    CreateRenderer();
    const Image image = DrawInto(CreateTarget(), [this]() { DrawColumn(3, glm::vec4(1.f, 1.f, 1.f, 1.f)); });
    EXPECT_PIXEL(image, 3, 3, glm::vec4(1.f, 1.f, 1.f, 1.f));
}

TEST(SoftwareRendererTest, IsNotOnDirect3D9)
{
    RendererTest::DestroyRenderer();
    RendererSettings settings;
    settings.bSoftwareRenderer = true;
    EXPECT_EQ(Renderer::CreateInstance(API_D3D9, nullptr, settings), Result::API_NOT_SUPPORTED);
    EXPECT_EQ(Renderer::CreateInstance(API_D3D9On12, nullptr, settings), Result::API_NOT_SUPPORTED);
    EXPECT_EQ(Renderer::GetInstance(), nullptr);
}

TEST(SoftwareRendererTest, NeedsDriverOnVulkan)
{
    RendererTest::DestroyRenderer();
    const HWND window = CreateWindowA("STATIC", "", WS_POPUP, 0, 0, 64, 64, nullptr, nullptr, GetModuleHandleA(nullptr), nullptr);
    RendererSettings settings;
    settings.bSoftwareRenderer = true;
    const Result result = Renderer::CreateInstance(API_NVRHI_VULKAN, window, settings);
    if (result == Result::API_NOT_SUPPORTED)
        DebugOutput::Take(); // Says the same as an error
    RendererTest::DestroyRenderer();
    DestroyWindow(window);

    if (result == Result::API_NOT_SUPPORTED)
        GTEST_SKIP() << "This PC has no Vulkan driver that draws on the processor.";
    EXPECT_EQ(result, Result::OK);
}

TEST_P(RendererCreationTest, DescribesItself)
{
    EXPECT_STRNE(Renderer::GetAPIName(), "");
    EXPECT_EQ(GetRenderer().GetDisplayResolution(), glm::ivec2(SIZE, SIZE));
    EXPECT_FALSE(GetRenderer().IsFullscreen());
    EXPECT_EQ(GetRenderer().GetDeviceState(), DS_READY);
    EXPECT_NE(GetRenderer().GetBackBufferFormat(), PF_NONE);

    const DeviceCaps& caps = GetRenderer().GetDeviceCaps();
    EXPECT_GE(caps.nMaxTextureWidth, 4096u);
    EXPECT_GE(caps.nMaxTextureHeight, 4096u);
    EXPECT_GE(caps.nMaxTextureDepth, 256u);
    EXPECT_GE(caps.nNumSimultaneousRTs, 4u);
    EXPECT_GE(caps.nPixelShaderVersionMajor, 3u);
    EXPECT_TRUE(caps.bAnisotropicFiltering && caps.bDepthBias && caps.bSlopeScaledDepthBias && caps.bMipmapLodBias && caps.bTextureNPOT);
    EXPECT_TRUE(std::any_of(caps.arrSupportedPixelFormats.begin(), caps.arrSupportedPixelFormats.end(), [](const DeviceCaps::SupportedPixelFormat& format)
    {
        return format.ePixelFormat == PF_A8R8G8B8 && format.eTextureType == TT_2D && format.eResourceUsage == BU_RENDERTAGET;
    }));
}

TEST_P(RendererCreationTest, KeepsResourcesForNewDeviceObjects)
{
    const Handle<Texture> handle = GetResources().CreateTexture(PF_A8R8G8B8, TT_2D, 1, 1, 1, 1);
    const s3dByte texel[] = { 51, 102, 153, 204 };
    Upload(*GetResources().GetTexture(handle), texel);
    const Shader vertexShader = CompilePassThrough();
    const Shader pixelShader = CompilePixelShader("Sampler2D Map; float4 psmain() : OUT_COLOR(0) { return SAMPLE_2D(Map, float2(0.5, 0.5)); }");
    pixelShader.SetTexture("Map", handle);
    VertexBuffer& vertices = CreateRect({ 0, 0, 16, 16 }, glm::ivec2(16, 16));
    RenderTarget& target = CreateTarget();

    for (unsigned int i = 0; i < 2; i++)
    {
        EXPECT_PIXEL(DrawInto(target, [&]() { Draw(vertexShader, pixelShader, vertices); }), 8, 8, glm::vec4(0.6f, 0.4f, 0.2f, 0.8f));
        GetResources().UnbindAll();
        GetResources().UnbindShaderPrograms();
        GetResources().BindShaderPrograms();
        GetResources().BindAll();
    }
}

TEST(EnumStringTest, EveryValueHasItsOwn)
{
    std::set<std::string> names;
    for (unsigned int i = 0; i < PF_MAX; i++)
        names.insert(Renderer::GetEnumString((PixelFormat)i));
    EXPECT_EQ(names.size(), (size_t)PF_MAX);

    names.clear();
    for (unsigned int i = 0; i < TT_MAX; i++)
        names.insert(Renderer::GetEnumString((TextureType)i));
    for (unsigned int i = SAM_CLAMP; i < SAM_MAX; i++)
        names.insert(Renderer::GetEnumString((SamplerAddressingMode)i));
    for (unsigned int i = SF_MIN_MAG_POINT_MIP_NONE; i < SF_MAX; i++)
        names.insert(Renderer::GetEnumString((SamplerFilter)i));
    for (unsigned int i = 0; i < FACE_MAX; i++)
        names.insert(Renderer::GetEnumString((CubeFace)i));
    EXPECT_EQ(names.size(), (size_t)(TT_MAX + SAM_MAX - 1 + SF_MAX - 1 + FACE_MAX));
}

#include "stdafx.h"
#include "RendererTest.h"

using namespace Synesthesia3D;

class RenderTargetTest : public RendererTest {};
INSTANTIATE_FOR_ALL_APIS(RenderTargetTest);

TEST_P(RenderTargetTest, WritesSeveralTargets)
{
    RenderTarget& target = *GetResources().GetRenderTarget(GetResources().CreateRenderTarget(4,
        PF_A8R8G8B8, PF_A16B16G16R16F, PF_R32F, PF_G16R16F, 16u, 16u, false, false, PF_NONE));
    ASSERT_EQ(target.GetTargetCount(), 4u);
    const Shader shader = CompilePixelShader(R"(
        void psmain(out float4 color0 : OUT_COLOR(0), out float4 color1 : OUT_COLOR(1), out float4 color2 : OUT_COLOR(2), out float4 color3 : OUT_COLOR(3))
        {
            color0 = float4(0.2, 0.4, 0.6, 0.8);
            color1 = float4(1.5, -2, 3, 4);
            color2 = 5;
            color3 = float4(6, 7, 0, 0);
        }
    )");
    DrawInto(target, [&]() { DrawFullscreen(shader); });
    EXPECT_PIXEL(Read(target, 0), 8, 8, glm::vec4(0.2f, 0.4f, 0.6f, 0.8f));
    EXPECT_PIXEL(Read(target, 1), 8, 8, glm::vec4(1.5f, -2.f, 3.f, 4.f));
    EXPECT_EQ(Read(target, 2).At(8, 8)[0], 5.f);
    EXPECT_EQ(Read(target, 3).At(8, 8)[0], 6.f);
    EXPECT_EQ(Read(target, 3).At(8, 8)[1], 7.f);
}

TEST_P(RenderTargetTest, KeepsInitialColor)
{
    const glm::vec4 color(0.2f, 0.4f, 0.6f, 0.8f);
    RenderTarget& fixed = *GetResources().GetRenderTarget(GetResources().CreateRenderTarget(2,
        PF_A8R8G8B8, PF_A16B16G16R16F, PF_NONE, PF_NONE, 16u, 16u, false, false, PF_NONE));
    RenderTarget& dynamic = *GetResources().GetRenderTarget(GetResources().CreateRenderTarget(1, PF_R16F, 0.5f, 0.5f, false, false, PF_NONE));
    const auto expectColor = [&]()
    {
        EXPECT_PIXEL(Read(fixed, 0), 8, 8, color);
        EXPECT_PIXEL(Read(fixed, 1), 8, 8, color);
        EXPECT_NEAR(Read(dynamic).At(4, 4)[0], color[0], TOLERANCE_8BIT);
    };
    const auto draw = [&]()
    {
        for (RenderTarget* const target : { &fixed, &dynamic })
            DrawInto(*target, [this]() { GetRenderer().Clear(glm::vec4(1.f, 1.f, 1.f, 1.f), 1.f, 0); });
    };

    draw();
    fixed.SetInitialColor(color);
    dynamic.SetInitialColor(color);
    expectColor();

    draw();
    EXPECT_PIXEL(Read(fixed, 0), 8, 8, glm::vec4(1.f, 1.f, 1.f, 1.f));
    GetResources().UnbindAll();
    GetResources().BindAll();
    expectColor();

    draw();
    Resize(glm::ivec2(200, 100));
    EXPECT_NEAR(Read(dynamic).At(99, 49)[0], color[0], TOLERANCE_8BIT);

    draw();
    fixed.SetInitialColor(std::nullopt);
    EXPECT_PIXEL(Read(fixed, 0), 8, 8, glm::vec4(1.f, 1.f, 1.f, 1.f));
}

TEST_P(RenderTargetTest, FillsMipsWithInitialColor)
{
    RenderTarget& source = CreateTarget(PF_A8R8G8B8, 8, 8, true);
    source.SetInitialColor(glm::vec4(0.2f, 0.4f, 0.6f, 0.8f));
    GetColor(source).SetFilter(SF_MIN_MAG_POINT_MIP_POINT);
    const Shader shader = CompilePixelShader("Sampler2D Map; float4 psmain() : OUT_COLOR(0) { return SAMPLE_2D_LOD(Map, float2(0.5, 0.5), 3); }");
    shader.SetTexture("Map", source.GetColorBuffer());
    EXPECT_PIXEL(Render(shader), 8, 8, glm::vec4(0.2f, 0.4f, 0.6f, 0.8f));
}

TEST_P(RenderTargetTest, CanBeReleasedWhileItIsFilled)
{
    for (int i = 0; i < 16; i++)
    {
        Handle<RenderTarget> handle = GetResources().CreateRenderTarget(1, PF_A16B16G16R16F, 1024u, 1024u, false, false, PF_NONE);
        GetResources().GetRenderTarget(handle)->SetInitialColor(glm::vec4(0.f, 0.f, 0.f, 0.f));
        GetResources().ReleaseRenderTarget(handle);
    }
    DrawInto(CreateTarget(), [this]() { DrawColumn(0, glm::vec4(1.f, 1.f, 1.f, 1.f)); });
}

TEST_P(RenderTargetTest, GeneratesMips)
{
    RenderTarget& source = CreateTarget(PF_A8R8G8B8, 8, 8, true);
    ASSERT_EQ(GetColor(source).GetMipCount(), 4u);
    GetColor(source).SetFilter(SF_MIN_MAG_POINT_MIP_POINT);
    const Shader shader = CompilePixelShader("Sampler2D Map; float4 psmain() : OUT_COLOR(0) { return SAMPLE_2D_LOD(Map, float2(0.5, 0.5), 3); }");
    shader.SetTexture("Map", source.GetColorBuffer());

    // Twice, because the mips have to follow the changes
    for (const float value : { 1.f, 0.4f })
    {
        DrawInto(source, [&]() { DrawRect(glm::vec4(value, value, value, value), { 0, 0, 4, 8 }); });
        EXPECT_PIXEL_NEAR(Render(shader), 8, 8, glm::vec4(value, value, value, value) * 0.5f, 2.f / 255.f);
    }
}

TEST_P(RenderTargetTest, GeneratesSameMipsOfOddSizes)
{
    // The two columns in the middle become the middle one of the next mip, and the last mip has the color at its center
    RenderTarget& source = CreateTarget(PF_A8R8G8B8, 6, 6, true);
    ASSERT_EQ(GetColor(source).GetMipCount(), 3u);
    GetColor(source).SetFilter(SF_MIN_MAG_POINT_MIP_POINT);
    const Shader shader = CompilePixelShader("Sampler2D Map; float4 psmain() : OUT_COLOR(0) { return SAMPLE_2D_LOD(Map, float2(0.5, 0.5), 2); }");
    shader.SetTexture("Map", source.GetColorBuffer());
    DrawInto(source, [&]() { DrawRect(glm::vec4(1.f, 1.f, 1.f, 1.f), { 2, 0, 4, 6 }); });
    EXPECT_PIXEL_NEAR(Render(shader), 8, 8, glm::vec4(1.f, 1.f, 1.f, 1.f), 2.f / 255.f);
}

TEST_P(RenderTargetTest, ReadsOwnResultInSameFrame)
{
    RenderTarget& source = CreateTarget(), &target = CreateTarget();
    const Shader shader = CompilePixelShader("Sampler2D Map; float4 psmain() : OUT_COLOR(0) { return SAMPLE_2D(Map, float2(0.5, 0.5)); }");
    shader.SetTexture("Map", source.GetColorBuffer());
    DrawFrame([&]()
    {
        for (unsigned int i = 0; i < 4; i++)
        {
            source.Enable();
            const float value = 0.2f * (float)(i + 1);
            DrawRect(glm::vec4(value, value, value, value), { 0, 0, 16, 16 });
            source.Disable();
            target.Enable();
            DrawRect(shader, { (int)i, 0, (int)i + 1, 16 });
            target.Disable();
        }
    });
    const Image image = Read(target);
    for (unsigned int i = 0; i < 4; i++)
        EXPECT_NEAR(image.At(i, 0)[0], 0.2f * (float)(i + 1), TOLERANCE_8BIT);
}

TEST_P(RenderTargetTest, ReturnsToPreviousTarget)
{
    RenderTarget& outer = CreateTarget(), &inner = CreateTarget(PF_A8R8G8B8, 8, 8);
    const glm::vec4 red(1.f, 0.f, 0.f, 1.f), green(0.f, 1.f, 0.f, 1.f), blue(0.f, 0.f, 1.f, 1.f);
    const Image image = DrawInto(outer, [&]()
    {
        DrawColumn(0, red);
        inner.Enable();
        DrawRect(green, { 0, 0, 8, 8 });
        inner.Disable();
        EXPECT_EQ(RenderTarget::GetActiveRenderTarget(), &outer);
        DrawColumn(15, blue);
    });
    EXPECT_EQ(RenderTarget::GetActiveRenderTarget(), nullptr);
    EXPECT_PIXEL(image, 0, 15, red);
    EXPECT_PIXEL(image, 7, 7, glm::vec4(0.f, 0.f, 0.f, 0.f));
    EXPECT_PIXEL(image, 15, 15, blue);
    EXPECT_PIXEL(Read(inner), 7, 7, green);
}

TEST_P(RenderTargetTest, DepthCanBeSampled)
{
    // With a color buffer, and without one
    for (const unsigned int targetCount : { 1u, 0u })
    {
        SCOPED_TRACE(targetCount);
        RenderTarget& source = *GetResources().GetRenderTarget(GetResources().CreateRenderTarget(targetCount,
            targetCount ? PF_A8R8G8B8 : PF_NONE, 16u, 16u, false, true, PF_INTZ));
        DrawFrame([&]()
        {
            source.Enable();
            GetRenderer().Clear(glm::vec4(0.f, 0.f, 0.f, 0.f), 1.f, 0);
            DrawRect(glm::vec4(0.f, 0.f, 0.f, 0.f), { 0, 0, 8, 16 }, 0.25f);
            source.Disable();
        });

        const Shader shader = CompilePixelShader("Sampler2D Map; float4 psmain(PIXEL_POSITION) : OUT_COLOR(0) { return SAMPLE_2D(Map, (PIXEL_INDEX + 0.5) / 16).r; }");
        shader.SetTexture("Map", source.GetDepthBuffer());
        const Image image = Render(shader, PF_A32B32G32R32F);
        EXPECT_NEAR(image.At(7, 7)[0], 0.25f, 0.0001f);
        EXPECT_NEAR(image.At(8, 7)[0], 1.f, 0.0001f);
    }
}

TEST_P(RenderTargetTest, CanHaveOnlyDepth)
{
    const RenderTarget& target = *GetResources().GetRenderTarget(GetResources().CreateRenderTarget(0, PF_NONE, PF_NONE, PF_NONE, PF_NONE, 1.f, 1.f, false, true, PF_INTZ));
    EXPECT_EQ(GetResources().GetTexture(target.GetDepthBuffer())->GetWidth(), SIZE);
}

TEST_P(RenderTargetTest, FollowsBackBufferSize)
{
    RenderTarget& target = *GetResources().GetRenderTarget(GetResources().CreateRenderTarget(1, PF_A8R8G8B8, 0.5f, 0.25f, false, true, PF_D24S8));
    EXPECT_EQ(target.GetSize(), glm::ivec2(SIZE / 2, SIZE / 4));
    Resize(glm::ivec2(200, 100));
    EXPECT_EQ(target.GetSize(), glm::ivec2(100, 25));

    const Image image = DrawInto(target, [this]() { DrawRect(glm::vec4(1.f, 1.f, 1.f, 1.f), { 99, 24, 100, 25 }); });
    EXPECT_PIXEL(image, 99, 24, glm::vec4(1.f, 1.f, 1.f, 1.f));
    EXPECT_PIXEL(image, 98, 24, glm::vec4(0.f, 0.f, 0.f, 0.f));
}

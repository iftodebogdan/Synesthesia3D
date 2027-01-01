#include "stdafx.h"
#include "DebugOutput.h"
#include "RendererTest.h"

#include <d3d12.h>
#include <wrl/client.h>

#include "backends/nvrhi/RendererNVRHI.h"

using namespace Synesthesia3D;

// Only Direct3D 12 can lose its device on purpose
class LostDeviceTest : public RendererTest
{
protected:
    static void RemoveDevice()
    {
        ID3D12Device* const device = RendererNVRHI::GetInstance()->GetDevice()->getNativeObject(nvrhi::ObjectTypes::D3D12_Device);
        Microsoft::WRL::ComPtr<ID3D12Device5> device5;
        ASSERT_HRESULT_SUCCEEDED(device->QueryInterface(IID_PPV_ARGS(&device5)));
        device5->RemoveDevice();
        ASSERT_TRUE(RendererNVRHI::GetInstance()->IsDeviceLost());
    }

    // Like an application does it
    void Recover() const
    {
        unsigned int attempts = 0;
        while (!GetRenderer().BeginFrame())
            ASSERT_LT(++attempts, 100u);
        GetRenderer().EndFrame();
        GetRenderer().SwapBuffers();
        ASSERT_TRUE(GetRenderer().SetDisplayResolution(glm::ivec2(SIZE, SIZE), glm::ivec2(0, 0), false, 0, false));

        // The messages about the lost device are expected
        DebugOutput::Take();
    }
};
INSTANTIATE_FOR_D3D12(LostDeviceTest);

TEST_P(LostDeviceTest, ResourcesAreRestored)
{
    const s3dByte texel[] = { 51, 102, 153, 204 };
    const Handle<Texture> texture = GetResources().CreateTexture(PF_A8B8G8R8, TT_2D, 1, 1, 1, 1);
    Upload(*GetResources().GetTexture(texture), texel);
    const Shader vertexShader = CompilePassThrough();
    const Shader pixelShader = CompilePixelShader("Sampler2D Map; float4 psmain() : OUT_COLOR(0) { return SAMPLE_2D(Map, float2(0.5, 0.5)); }");
    pixelShader.SetTexture("Map", texture);
    VertexBuffer& vertices = CreateRect({ 0, 0, 16, 16 }, glm::ivec2(16, 16));
    RenderTarget& target = CreateTarget();

    RenderTarget& filledTarget = CreateTarget();
    filledTarget.SetInitialColor(glm::vec4(0.f, 1.f, 0.f, 1.f));

    const auto draw = [&]() { Draw(vertexShader, pixelShader, vertices); };
    EXPECT_PIXEL(DrawInto(target, draw), 8, 8, glm::vec4(0.2f, 0.4f, 0.6f, 0.8f));
    RemoveDevice();
    Recover();
    EXPECT_PIXEL(Read(filledTarget), 8, 8, glm::vec4(0.f, 1.f, 0.f, 1.f));
    EXPECT_PIXEL(DrawInto(target, draw), 8, 8, glm::vec4(0.2f, 0.4f, 0.6f, 0.8f));
}

TEST_P(LostDeviceTest, CanHappenInTheMiddleOfAFrame)
{
    RenderTarget& target = CreateTarget();
    ASSERT_TRUE(GetRenderer().BeginFrame());
    target.Enable();
    DrawColumn(0, glm::vec4(1.f, 1.f, 1.f, 1.f));
    RemoveDevice();
    DrawColumn(1, glm::vec4(1.f, 1.f, 1.f, 1.f));
    target.Disable();
    GetRenderer().EndFrame();
    GetRenderer().SwapBuffers();

    Recover();
    const Image image = DrawInto(target, [this]() { DrawColumn(2, glm::vec4(1.f, 1.f, 1.f, 1.f)); });
    EXPECT_PIXEL(image, 0, 0, glm::vec4(0.f, 0.f, 0.f, 0.f));
    EXPECT_PIXEL(image, 2, 0, glm::vec4(1.f, 1.f, 1.f, 1.f));
}

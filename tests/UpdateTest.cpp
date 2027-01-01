#include "stdafx.h"
#include "RendererTest.h"

using namespace Synesthesia3D;

// What changes between two draw calls must not change what the first one draws
class UpdateTest : public RendererTest {};
INSTANTIATE_FOR_ALL_APIS(UpdateTest);

TEST_P(UpdateTest, Constants)
{
    const Shader shader = CompileColor();
    const Image image = DrawInto(CreateTarget(), [&]()
    {
        for (unsigned int i = 0; i < 16; i++)
        {
            shader.pInput->SetFloat4(shader["Color"], glm::vec4((float)i / 15.f, 0.f, 0.f, 1.f));
            DrawRect(shader, { (int)i, 0, (int)i + 1, 16 });
        }
    });
    for (unsigned int i = 0; i < 16; i++)
        EXPECT_PIXEL(image, i, 0, glm::vec4((float)i / 15.f, 0.f, 0.f, 1.f));
}

TEST_P(UpdateTest, VertexAndIndexBuffer)
{
    const Shader vertexShader = Compile(SPT_VERTEX,
        "void vsmain(float4 position : POSITION, out float4 outPosition : OUT_POSITION) { outPosition = position; }");
    const Shader pixelShader = CompileColor();
    pixelShader.pInput->SetFloat4(pixelShader["Color"], glm::vec4(1.f, 1.f, 1.f, 1.f));

    VertexFormat* const format = GetResources().GetVertexFormat(GetResources().CreateVertexFormat(1, VAS_POSITION, VAT_FLOAT4, 0));
    IndexBuffer* const indices = GetResources().GetIndexBuffer(GetResources().CreateIndexBuffer(3, IBF_INDEX16, BU_DYNAMIC));
    VertexBuffer* const vertices = GetResources().GetVertexBuffer(GetResources().CreateVertexBuffer(format, 6, indices, BU_DYNAMIC));

    // A triangle at the left edge of each quarter of the target. The indices use one half of the vertices,
    // the other half would cover everything.
    const Image image = DrawInto(CreateTarget(), [&]()
    {
        vertexShader.pProgram->Enable(vertexShader.pInput);
        pixelShader.pProgram->Enable(pixelShader.pInput);
        for (unsigned int i = 0; i < 4; i++)
        {
            const unsigned int used = i % 2;
            vertices->Lock(BL_WRITE_ONLY);
            for (unsigned int half = 0; half < 2; half++)
            {
                const float left = half == used ? (float)i * 0.5f - 1.f : -1.f, size = half == used ? 0.25f : 4.f;
                vertices->Position<glm::vec4>(half * 3) = glm::vec4(left, 1.f, 0.f, 1.f);
                vertices->Position<glm::vec4>(half * 3 + 1) = glm::vec4(left + size, 1.f, 0.f, 1.f);
                vertices->Position<glm::vec4>(half * 3 + 2) = glm::vec4(left, 1.f - size, 0.f, 1.f);
            }
            vertices->Update();
            vertices->Unlock();

            indices->Lock(BL_WRITE_ONLY);
            for (unsigned int j = 0; j < 3; j++)
                indices->SetIndex(j, used * 3 + j);
            indices->Update();
            indices->Unlock();

            GetRenderer().DrawVertexBuffer(vertices);
        }
        pixelShader.pProgram->Disable();
        vertexShader.pProgram->Disable();
    });
    for (unsigned int i = 0; i < 4; i++)
    {
        EXPECT_NEAR(image.At(i * 4, 0)[0], 1.f, TOLERANCE_8BIT) << "at column " << i * 4;
        EXPECT_NEAR(image.At(i * 4 + 3, 0)[0], 0.f, TOLERANCE_8BIT) << "at column " << i * 4 + 3;
    }
}

TEST_P(UpdateTest, Texture)
{
    const Handle<Texture> handle = GetResources().CreateTexture(PF_A8R8G8B8, TT_2D, 4, 4, 1, 1, BU_DYNAMIC);
    const Shader shader = CompilePixelShader("Sampler2D Map; float4 psmain() : OUT_COLOR(0) { return SAMPLE_2D(Map, float2(0.5, 0.5)); }");
    shader.SetTexture("Map", handle);
    const Image image = DrawInto(CreateTarget(), [&]()
    {
        for (unsigned int i = 0; i < 4; i++)
        {
            Upload(*GetResources().GetTexture(handle), std::vector<s3dByte>(4 * 4 * 4, (s3dByte)(51 * (i + 1))).data());
            DrawRect(shader, { (int)i, 0, (int)i + 1, 16 });
        }
    });
    for (unsigned int i = 0; i < 4; i++)
        EXPECT_NEAR(image.At(i, 0)[0], 0.2f * (float)(i + 1), TOLERANCE_8BIT) << "at column " << i;
}

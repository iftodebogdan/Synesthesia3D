#include "stdafx.h"
#include "RendererTest.h"

#include <d3d12.h>
#include <wrl/client.h>

#include "DebugOutput.h"

using namespace Synesthesia3D;

namespace
{
    // Shaders are written once for all APIs. Like in an application, a sampler is a pair of texture and sampler state
    // on everything but Direct3D 9.
    const char* const ShaderPrelude = R"(
#ifdef D3D9
    typedef sampler1D Sampler1D;
    typedef sampler2D Sampler2D;
    typedef sampler3D Sampler3D;
    typedef samplerCUBE SamplerCube;
    #define SAMPLE_1D(name, uv) tex1D(name, uv)
    #define SAMPLE_2D(name, uv) tex2D(name, uv)
    #define SAMPLE_3D(name, uv) tex3D(name, uv)
    #define SAMPLE_CUBE(name, uv) texCUBE(name, uv)
    #define SAMPLE_2D_LOD(name, uv, lod) tex2Dlod(name, float4(uv, 0, lod))
    #define SAMPLE_3D_LOD(name, uv, lod) tex3Dlod(name, float4(uv, lod))
    #define SAMPLE_CUBE_LOD(name, uv, lod) texCUBElod(name, float4(uv, lod))
    #define OUT_POSITION POSITION
    #define OUT_COLOR(index) COLOR##index
    #define OUT_DEPTH DEPTH
    #define PIXEL_POSITION float2 pixelPosition : VPOS
#else
    struct Sampler1D { Texture1D Texture; SamplerState Sampler; };
    struct Sampler2D { Texture2D Texture; SamplerState Sampler; };
    struct Sampler3D { Texture3D Texture; SamplerState Sampler; };
    struct SamplerCube { TextureCube Texture; SamplerState Sampler; };
    #define SAMPLE_1D(name, uv) name.Texture.Sample(name.Sampler, uv)
    #define SAMPLE_2D(name, uv) name.Texture.Sample(name.Sampler, uv)
    #define SAMPLE_3D(name, uv) name.Texture.Sample(name.Sampler, uv)
    #define SAMPLE_CUBE(name, uv) name.Texture.Sample(name.Sampler, uv)
    #define SAMPLE_2D_LOD(name, uv, lod) name.Texture.SampleLevel(name.Sampler, uv, lod)
    #define SAMPLE_3D_LOD(name, uv, lod) name.Texture.SampleLevel(name.Sampler, uv, lod)
    #define SAMPLE_CUBE_LOD(name, uv, lod) name.Texture.SampleLevel(name.Sampler, uv, lod)
    #define OUT_POSITION SV_Position
    #define OUT_COLOR(index) SV_Target##index
    #define OUT_DEPTH SV_Depth
    #define PIXEL_POSITION float4 pixelPosition : SV_Position
#endif
    // The column and row, starting at 0. Direct3D 9 has the centers of the pixels at whole numbers.
    #define PIXEL_INDEX floor(pixelPosition.xy)
)";

    struct Vertex
    {
        glm::vec4 vPosition;
        glm::vec2 vTexCoord;
    };
}

Image::Image(Texture& texture)
    : m_nWidth(texture.GetWidth())
    , m_nHeight(texture.GetHeight())
    , m_arrPixels(m_nWidth * m_nHeight)
{
    ColorUtility::ConvertFrom[texture.GetPixelFormat()](texture.GetMipData(0), m_arrPixels.data(), m_nWidth, m_nHeight, 1);
}

testing::AssertionResult IsNear(const glm::vec4& actual, const glm::vec4& expected, const float tolerance)
{
    for (unsigned int i = 0; i < 4; i++)
        if (!(fabsf(actual[i] - expected[i]) <= tolerance)) // also finds NaN
            return testing::AssertionFailure()
                << "(" << actual[0] << ", " << actual[1] << ", " << actual[2] << ", " << actual[3] << ") instead of ("
                << expected[0] << ", " << expected[1] << ", " << expected[2] << ", " << expected[3] << ")";
    return testing::AssertionSuccess();
}

unsigned int Shader::operator[](const char* const name) const
{
    unsigned int handle = ~0u;
    if (!pInput->GetInputHandleByName(name, handle))
        throw std::runtime_error(std::string("The shader has no constant ") + name);
    return handle;
}

void Shader::SetTexture(const char* const name, const Handle<Texture> texture) const
{
    pInput->SetTexture((*this)[name], texture);
}

std::string CreateTemporaryFile()
{
    char folder[MAX_PATH], path[MAX_PATH];
    if (!GetTempPathA(MAX_PATH, folder) || !GetTempFileNameA(folder, "S3D", 0, path))
        throw std::runtime_error("There is no folder for temporary files");
    return path;
}

HWND RendererTest::ms_hWindow = nullptr;
Backend RendererTest::ms_tBackend = {};

void RendererTest::SetUp()
{
    if (Renderer::GetInstance() && (ms_tBackend.eAPI != GetAPI() || ms_tBackend.bSoftwareRenderer != GetParam().bSoftwareRenderer))
        DestroyRenderer();
    if (!Renderer::GetInstance())
        CreateRenderer();
}

void RendererTest::CreateRenderer(RendererSettings settings)
{
    static const ATOM windowClass = []()
    {
        WNDCLASSA description = {};
        description.lpfnWndProc = DefWindowProcA;
        description.hInstance = GetModuleHandleA(nullptr);
        description.lpszClassName = "Synesthesia3DTests";
        return RegisterClassA(&description);
    }();

    // It is never shown
    ms_hWindow = CreateWindowA(MAKEINTATOM(windowClass), "Synesthesia3DTests", WS_POPUP, 0, 0, SIZE, SIZE,
        nullptr, nullptr, GetModuleHandleA(nullptr), nullptr);
    ASSERT_TRUE(ms_hWindow);

    ms_tBackend = GetParam();
    settings.bSoftwareRenderer = ms_tBackend.bSoftwareRenderer;
    ASSERT_EQ(Renderer::CreateInstance(ms_tBackend.eAPI, ms_hWindow, settings), Result::OK) << "This API does not work on this PC.";
    ASSERT_TRUE(Renderer::GetInstance()->SetDisplayResolution(glm::ivec2(SIZE, SIZE), glm::ivec2(0, 0), false, 0, false));
}

void RendererTest::DestroyRenderer()
{
    Renderer::DestroyInstance();
    if (ms_hWindow)
        DestroyWindow(ms_hWindow);
    ms_hWindow = nullptr;

    // Debug layers report here what still exists
    ExpectNoProblems();

    // It would also check the next renderer, if that is Vulkan's: graphics drivers can use Direct3D 12 inside
    Microsoft::WRL::ComPtr<ID3D12Debug4> debug;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug))))
        debug->DisableDebugLayer();
}

void RendererTest::ExpectNoProblems()
{
    // There are always warnings about how Windows implements it
    DebugOutput::ExpectNoProblems(ms_tBackend.eAPI == API_D3D9On12);
}

void RendererTest::TearDown()
{
    if (!Renderer::GetInstance())
        return; // The test has destroyed it

    // A test that failed in the middle of a frame
    while (RenderTarget* const target = RenderTarget::GetActiveRenderTarget())
        target->Disable();
    if (GetRenderer().GetDeviceState() == DS_RENDERING)
        GetRenderer().EndFrame();

    ExpectNoProblems();
    if (HasFailure() || GetRenderer().GetDisplayResolution() != glm::ivec2(SIZE, SIZE))
        DestroyRenderer();
    else
    {
        GetStates().Reset();
        GetResources().ReleaseAll();
    }
}

void RendererTest::Resize(const glm::ivec2& size) const
{
    SetWindowPos(ms_hWindow, nullptr, 0, 0, size[0], size[1], SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    ASSERT_TRUE(GetRenderer().SetDisplayResolution(size, glm::ivec2(0, 0), false, 0, false));
}

RenderTarget& RendererTest::CreateTarget(const PixelFormat format, const unsigned int width, const unsigned int height, const bool hasMips, const bool hasDepth) const
{
    return *GetResources().GetRenderTarget(GetResources().CreateRenderTarget(1, format, width, height, hasMips, hasDepth, hasDepth ? PF_D24S8 : PF_NONE));
}

Texture& RendererTest::GetColor(const RenderTarget& target, const unsigned int index) const
{
    return *GetResources().GetTexture(target.GetColorBuffer(index));
}

Texture& RendererTest::CreateTexture(const PixelFormat format, const unsigned int width, const unsigned int height, const void* const data) const
{
    Texture& texture = *GetResources().GetTexture(GetResources().CreateTexture(format, TT_2D, width, height, 1, 1));
    Upload(texture, data);
    return texture;
}

void RendererTest::Upload(Texture& texture, const void* const data, const unsigned int mip)
{
    ASSERT_TRUE(texture.Lock(mip, BL_WRITE_ONLY));
    memcpy(texture.GetMipData(mip), data, texture.GetMipSizeBytes(mip));
    texture.Update();
    texture.Unlock();
}

Shader RendererTest::Compile(const ShaderProgramType type, const std::string& source) const
{
    // Synesthesia3D only reads shaders from files
    const std::string path = CreateTemporaryFile();
    std::ofstream(path) << ShaderPrelude << source;

    Shader shader;
    shader.pProgram = GetResources().GetShaderProgram(GetResources().CreateShaderProgram(path.c_str(), type));
    DeleteFileA(path.c_str());

    if (*shader.pProgram->GetCompilationErrors())
        throw std::runtime_error(shader.pProgram->GetCompilationErrors() + source);

    shader.pInput = GetResources().GetShaderInput(GetResources().CreateShaderInput(shader.pProgram));
    return shader;
}

Shader RendererTest::CompilePassThrough() const
{
    return Compile(SPT_VERTEX, R"(
        void vsmain(float4 position : POSITION, float2 texCoord : TEXCOORD0,
            out float4 outPosition : OUT_POSITION, out float2 outTexCoord : TEXCOORD0)
        {
            outPosition = position;
            outTexCoord = texCoord;
        }
    )");
}

Shader RendererTest::CompileColor() const
{
    return CompilePixelShader("float4 Color; float4 psmain() : OUT_COLOR(0) { return Color; }");
}

VertexBuffer& RendererTest::CreateRect(const Rect& rect, const glm::ivec2& targetSize, const float depth) const
{
    VertexFormat* const format = GetResources().GetVertexFormat(GetResources().CreateVertexFormat(2,
        VAS_POSITION, VAT_FLOAT4, 0, VAS_TEXCOORD, VAT_FLOAT2, 0));
    VertexBuffer& buffer = *GetResources().GetVertexBuffer(GetResources().CreateVertexBuffer(format, 6));

    const auto corner = [&](const bool right, const bool bottom)
    {
        const float x = (float)(right ? rect.nRight : rect.nLeft) / (float)targetSize[0];
        const float y = (float)(bottom ? rect.nBottom : rect.nTop) / (float)targetSize[1];
        return Vertex { glm::vec4(x * 2.f - 1.f, 1.f - y * 2.f, depth, 1.f), glm::vec2(right ? 1.f : 0.f, bottom ? 1.f : 0.f) };
    };

    const Vertex vertices[] = { corner(false, false), corner(true, false), corner(false, true), corner(false, true), corner(true, false), corner(true, true) };
    buffer.Lock(BL_WRITE_ONLY);
    memcpy(buffer.GetData(), vertices, sizeof(vertices));
    buffer.Update();
    buffer.Unlock();
    return buffer;
}

void RendererTest::DrawFrame(const std::function<void()>& draw) const
{
    ASSERT_TRUE(GetRenderer().BeginFrame());
    draw();
    GetRenderer().EndFrame();
    GetRenderer().SwapBuffers();
}

void RendererTest::Draw(const Shader& vertexShader, const Shader& pixelShader, VertexBuffer& vertices) const
{
    vertexShader.pProgram->Enable(vertexShader.pInput);
    pixelShader.pProgram->Enable(pixelShader.pInput);
    GetRenderer().DrawVertexBuffer(&vertices);
    pixelShader.pProgram->Disable();
    vertexShader.pProgram->Disable();
}

glm::ivec2 RendererTest::GetTargetSize() const
{
    const RenderTarget* const target = RenderTarget::GetActiveRenderTarget();
    return target ? target->GetSize() : GetRenderer().GetDisplayResolution();
}

void RendererTest::DrawRect(const Shader& pixelShader, const Rect& rect, const float depth)
{
    if (!m_tPassThrough.pProgram)
        m_tPassThrough = CompilePassThrough();
    Draw(m_tPassThrough, pixelShader, CreateRect(rect, GetTargetSize(), depth));
}

void RendererTest::DrawRect(const glm::vec4& color, const Rect& rect, const float depth)
{
    if (!m_tColor.pProgram)
        m_tColor = CompileColor();
    m_tColor.pInput->SetFloat4(m_tColor["Color"], color);
    DrawRect(m_tColor, rect, depth);
}

void RendererTest::DrawFullscreen(const Shader& pixelShader)
{
    const glm::ivec2 size = GetTargetSize();
    DrawRect(pixelShader, { 0, 0, size[0], size[1] });
}

void RendererTest::DrawColumn(const unsigned int x, const glm::vec4& color, const float depth)
{
    DrawRect(color, { (int)x, 0, (int)x + 1, GetTargetSize()[1] }, depth);
}

Image RendererTest::Read(RenderTarget& target, const unsigned int index) const
{
    Texture& copy = *GetResources().GetTexture(GetResources().CreateTexture(
        target.GetPixelFormat(index), TT_2D, target.GetWidth(), target.GetHeight(), 1, 1));
    EXPECT_TRUE(target.CopyColorBuffer(index, &copy));
    return Image(copy);
}

Image RendererTest::DrawInto(RenderTarget& target, const std::function<void()>& draw) const
{
    DrawFrame([&]()
    {
        target.Enable();
        GetRenderer().Clear(glm::vec4(0.f, 0.f, 0.f, 0.f), 1.f, 0);
        draw();
        target.Disable();
    });
    return Read(target);
}

Image RendererTest::Render(const Shader& pixelShader, const PixelFormat format, const unsigned int width, const unsigned int height)
{
    return DrawInto(CreateTarget(format, width, height), [&]() { DrawFullscreen(pixelShader); });
}

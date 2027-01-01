#pragma once

// The colors of a render target or of the back buffer
class Image
{
public:
    Image() = default;
    Image(Synesthesia3D::Texture& texture);

    const glm::vec4& At(const unsigned int x, const unsigned int y) const { return m_arrPixels.at(y * m_nWidth + x); }

    unsigned int GetWidth() const { return m_nWidth; }
    unsigned int GetHeight() const { return m_nHeight; }

private:
    unsigned int m_nWidth = 0;
    unsigned int m_nHeight = 0;
    std::vector<glm::vec4> m_arrPixels;
};

testing::AssertionResult IsNear(const glm::vec4& actual, const glm::vec4& expected, const float tolerance);

// Half a step of a channel with 8 bits, and what the graphics card may round differently
const float TOLERANCE_8BIT = 0.6f / 255.f;

#define EXPECT_PIXEL(image, x, y, expected) EXPECT_PIXEL_NEAR(image, x, y, expected, TOLERANCE_8BIT)
#define EXPECT_PIXEL_NEAR(image, x, y, expected, tolerance) \
    EXPECT_TRUE(IsNear((image).At(x, y), expected, tolerance)) << "at pixel " << (x) << ", " << (y)

// A shader with its constants
struct Shader
{
    Synesthesia3D::ShaderProgram* pProgram = nullptr;
    Synesthesia3D::ShaderInput* pInput = nullptr;

    // The handle of a constant or texture
    unsigned int operator[](const char* const name) const;
    const Synesthesia3D::ShaderInputDesc& Describe(const char* const name) const { return pInput->GetInputDesc((*this)[name]); }
    void SetTexture(const char* const name, const Synesthesia3D::Handle<Synesthesia3D::Texture> texture) const;
};

// The path of a new, empty file
std::string CreateTemporaryFile();

// A rectangle in pixels
struct Rect
{
    int nLeft, nTop, nRight, nBottom;
};

// What a test draws with
struct Backend
{
    Synesthesia3D::API eAPI;
    bool bSoftwareRenderer;
};

// For Google Test. The name of the test already says which API it is.
inline void PrintTo(const Backend& backend, std::ostream* const stream)
{
    *stream << (backend.bSoftwareRenderer ? "software" : "graphics card");
}

// A test that runs with each graphics API. The renderer has a hidden window. It stays for the next test with the same API,
// which gets it without resources and with the default render states.
class RendererTest : public testing::TestWithParam<Backend>
{
public:
    static const unsigned int SIZE = 64; // of the back buffer

    static void DestroyRenderer();

protected:
    void SetUp() override;
    void TearDown() override;

    static Synesthesia3D::API GetAPI() { return GetParam().eAPI; }
    static bool IsD3D9() { return GetAPI() == Synesthesia3D::API_D3D9 || GetAPI() == Synesthesia3D::API_D3D9On12; }

    static void CreateRenderer(Synesthesia3D::RendererSettings settings = {});

    // Changes the size of the window, and then of the back buffer
    void Resize(const glm::ivec2& size) const;

    Synesthesia3D::Renderer& GetRenderer() const { return *Synesthesia3D::Renderer::GetInstance(); }
    Synesthesia3D::ResourceManager& GetResources() const { return *GetRenderer().GetResourceManager(); }
    Synesthesia3D::RenderState& GetStates() const { return *GetRenderer().GetRenderStateManager(); }

    Synesthesia3D::RenderTarget& CreateTarget(
        const Synesthesia3D::PixelFormat format = Synesthesia3D::PF_A8R8G8B8,
        const unsigned int width = 16, const unsigned int height = 16,
        const bool hasMips = false, const bool hasDepth = false) const;

    Synesthesia3D::Texture& GetColor(const Synesthesia3D::RenderTarget& target, const unsigned int index = 0) const;

    Synesthesia3D::Texture& CreateTexture(const Synesthesia3D::PixelFormat format, const unsigned int width, const unsigned int height,
        const void* const data) const;
    static void Upload(Synesthesia3D::Texture& texture, const void* const data, const unsigned int mip = 0);

    // See ShaderPrelude in the source file for what the shaders can use
    Shader Compile(const Synesthesia3D::ShaderProgramType type, const std::string& source) const;
    Shader CompilePixelShader(const std::string& source) const { return Compile(Synesthesia3D::SPT_PIXEL, source); }

    // A vertex shader for vertices with a position in clip space and texture coordinates
    Shader CompilePassThrough() const;

    // Writes "Color"
    Shader CompileColor() const;

    // Vertices for CompilePassThrough()
    Synesthesia3D::VertexBuffer& CreateRect(const Rect& rect, const glm::ivec2& targetSize, const float depth = 0.f) const;

    void DrawFrame(const std::function<void()>& draw) const;
    void Draw(const Shader& vertexShader, const Shader& pixelShader, Synesthesia3D::VertexBuffer& vertices) const;

    // Draws into the active render target with CompilePassThrough()
    void DrawRect(const Shader& pixelShader, const Rect& rect, const float depth = 0.f);
    void DrawRect(const glm::vec4& color, const Rect& rect, const float depth = 0.f);
    void DrawFullscreen(const Shader& pixelShader);
    void DrawColumn(const unsigned int x, const glm::vec4& color, const float depth = 0.f);

    // Between two frames
    Image Read(Synesthesia3D::RenderTarget& target, const unsigned int index = 0) const;

    // Clears the render target to zeros, draws into it and returns its contents
    Image DrawInto(Synesthesia3D::RenderTarget& target, const std::function<void()>& draw) const;

    // The same for a new render target and a pixel shader
    Image Render(const Shader& pixelShader, const Synesthesia3D::PixelFormat format = Synesthesia3D::PF_A8R8G8B8,
        const unsigned int width = 16, const unsigned int height = 16);

private:
    static void ExpectNoProblems();

    glm::ivec2 GetTargetSize() const;

    Shader m_tPassThrough;
    Shader m_tColor;

    static HWND ms_hWindow;
    static Backend ms_tBackend; // of the current renderer
};

// The software renderer comes with Windows, so these tests also run on a PC without a graphics card
#define INSTANTIATE_FOR_D3D12(name) \
    INSTANTIATE_TEST_SUITE_P(Direct3D12, name, testing::Values(Backend { Synesthesia3D::API_NVRHI_D3D12, false })); \
    INSTANTIATE_TEST_SUITE_P(SoftwareDirect3D12, name, testing::Values(Backend { Synesthesia3D::API_NVRHI_D3D12, true }))

#define INSTANTIATE_FOR_ALL_APIS(name) \
    INSTANTIATE_TEST_SUITE_P(Direct3D9, name, testing::Values(Backend { Synesthesia3D::API_D3D9, false })); \
    INSTANTIATE_TEST_SUITE_P(Direct3D9On12, name, testing::Values(Backend { Synesthesia3D::API_D3D9On12, false })); \
    INSTANTIATE_TEST_SUITE_P(Direct3D11, name, testing::Values(Backend { Synesthesia3D::API_NVRHI_D3D11, false })); \
    INSTANTIATE_TEST_SUITE_P(SoftwareDirect3D11, name, testing::Values(Backend { Synesthesia3D::API_NVRHI_D3D11, true })); \
    INSTANTIATE_FOR_D3D12(name); \
    INSTANTIATE_TEST_SUITE_P(Vulkan, name, testing::Values(Backend { Synesthesia3D::API_NVRHI_VULKAN, false }))

// For what needs a renderer, but no graphics API
class NullRendererTest : public testing::Test
{
protected:
    void SetUp() override
    {
        RendererTest::DestroyRenderer();
        ASSERT_EQ(Synesthesia3D::Renderer::CreateInstance(Synesthesia3D::API_NULL), Synesthesia3D::Result::OK);
    }
    void TearDown() override { Synesthesia3D::Renderer::DestroyInstance(); }

    Synesthesia3D::ResourceManager& GetResources() const { return *Synesthesia3D::Renderer::GetInstance()->GetResourceManager(); }
};

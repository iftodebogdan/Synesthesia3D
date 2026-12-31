#include "stdafx.h"
#include "RendererTest.h"

using namespace Synesthesia3D;

namespace
{
    const Vec4f White(1.f, 1.f, 1.f, 1.f);
    const unsigned int WIDTH = 32;

    bool Compare(const Cmp function, const unsigned int left, const unsigned int right)
    {
        switch (function)
        {
        case CMP_NEVER:         return false;
        case CMP_LESS:          return left < right;
        case CMP_EQUAL:         return left == right;
        case CMP_LESSEQUAL:     return left <= right;
        case CMP_GREATER:       return left > right;
        case CMP_NOTEQUAL:      return left != right;
        case CMP_GREATEREQUAL:  return left >= right;
        default:                return true;
        }
    }
}

class DepthStencilTest : public RendererTest
{
protected:
    RenderTarget& CreateDepthTarget() const { return CreateTarget(PF_A8R8G8B8, WIDTH, 4, false, true); }

    // Which columns were drawn in white
    static std::vector<bool> GetColumns(const Image& image, const unsigned int count)
    {
        std::vector<bool> columns;
        for (unsigned int i = 0; i < count; i++)
            columns.push_back(image.At(i, 2)[0] > 0.5f);
        return columns;
    }

    // What is drawn next changes only the stencil buffer, or only the color buffer
    void WriteStencil(const unsigned int value) const
    {
        SetStencil(CMP_ALWAYS, value, STENCILOP_REPLACE);
        GetStates().SetColorWriteEnabled(false, false, false, false);
    }
    void TestStencil(const Cmp function, const unsigned int reference) const
    {
        SetStencil(function, reference, STENCILOP_KEEP);
        GetStates().SetColorWriteEnabled(true, true, true, true);
    }
    void SetStencil(const Cmp function, const unsigned int reference, const StencilOp operation) const
    {
        GetStates().SetStencilEnabled(true);
        GetStates().SetStencilFunc(function);
        GetStates().SetStencilRef(reference);
        GetStates().SetStencilFail(operation);
        GetStates().SetStencilZFail(operation);
        GetStates().SetStencilPass(operation);
        GetStates().SetZFunc(CMP_ALWAYS);
    }
};
INSTANTIATE_FOR_ALL_APIS(DepthStencilTest);

TEST_P(DepthStencilTest, ComparesDepth)
{
    const float depths[] = { 0.25f, 0.5f, 0.75f };
    std::vector<bool> expected;
    const Image image = DrawInto(CreateDepthTarget(), [&]()
    {
        DrawRect(Vec4f(0.f, 0.f, 0.f, 0.f), { 0, 0, WIDTH, 4 }, 0.5f);
        for (unsigned int function = CMP_NEVER; function <= CMP_ALWAYS; function++)
            for (unsigned int i = 0; i < 3; i++)
            {
                GetStates().SetZFunc((Cmp)function);
                DrawColumn((unsigned int)expected.size(), White, depths[i]);
                expected.push_back(Compare((Cmp)function, i, 1));
            }
    });
    EXPECT_EQ(GetColumns(image, 24), expected);
}

TEST_P(DepthStencilTest, DepthCanBeSwitchedOff)
{
    const Image image = DrawInto(CreateDepthTarget(), [this]()
    {
        // Nothing is written, so what is behind it is drawn too
        GetStates().SetZWriteEnabled(false);
        DrawColumn(0, Vec4f(0.f, 0.f, 0.f, 0.f), 0.25f);
        GetStates().SetZWriteEnabled(true);
        DrawColumn(0, White, 0.5f);

        DrawColumn(1, Vec4f(0.f, 0.f, 0.f, 0.f), 0.25f);
        DrawColumn(1, White, 0.5f);

        DrawColumn(2, Vec4f(0.f, 0.f, 0.f, 0.f), 0.25f);
        GetStates().SetZEnabled(ZB_DISABLED);
        DrawColumn(2, White, 0.5f);
    });
    EXPECT_EQ(GetColumns(image, 3), (std::vector<bool> { true, false, true }));
}

TEST_P(DepthStencilTest, BiasMovesDepth)
{
    const Image image = DrawInto(CreateDepthTarget(), [this]()
    {
        DrawRect(Vec4f(0.f, 0.f, 0.f, 0.f), { 0, 0, WIDTH, 4 }, 0.5f);
        GetStates().SetDepthBias(-0.01f);
        DrawColumn(0, White, 0.505f);
        DrawColumn(1, White, 0.515f);
        GetStates().SetDepthBias(0.01f);
        DrawColumn(2, White, 0.495f);
        DrawColumn(3, White, 0.485f);
    });
    EXPECT_EQ(GetColumns(image, 4), (std::vector<bool> { true, false, false, true }));
}

TEST_P(DepthStencilTest, ComparesStencil)
{
    std::vector<bool> expected;
    const Image image = DrawInto(CreateDepthTarget(), [&]()
    {
        WriteStencil(5);
        DrawRect(White, { 0, 0, WIDTH, 4 });
        for (unsigned int function = CMP_NEVER; function <= CMP_ALWAYS; function++)
            for (unsigned int reference = 4; reference <= 6; reference++)
            {
                TestStencil((Cmp)function, reference);
                DrawColumn((unsigned int)expected.size(), White);
                expected.push_back(Compare((Cmp)function, reference, 5));
            }
    });
    EXPECT_EQ(GetColumns(image, 24), expected);
}

TEST_P(DepthStencilTest, ChangesStencil)
{
    struct Operation
    {
        StencilOp eOperation;
        unsigned int nBefore, nAfter;
    };
    const Operation operations[] =
    {
        { STENCILOP_KEEP, 5, 5 }, { STENCILOP_ZERO, 5, 0 }, { STENCILOP_REPLACE, 5, 9 }, { STENCILOP_INVERT, 5, 250 },
        { STENCILOP_INCRSAT, 5, 6 }, { STENCILOP_INCRSAT, 255, 255 }, { STENCILOP_DECRSAT, 5, 4 }, { STENCILOP_DECRSAT, 0, 0 },
        { STENCILOP_INCR, 255, 0 }, { STENCILOP_DECR, 0, 255 }
    };

    const std::pair<const char*, std::function<void(StencilOp)>> stages[] =
    {
        { "stencil test fails", [this](const StencilOp operation) { GetStates().SetStencilFunc(CMP_NEVER); GetStates().SetStencilFail(operation); } },
        { "depth test fails", [this](const StencilOp operation) { GetStates().SetZFunc(CMP_NEVER); GetStates().SetStencilZFail(operation); } },
        { "both pass", [this](const StencilOp operation) { GetStates().SetStencilPass(operation); } }
    };
    for (const auto& stage : stages)
    {
        SCOPED_TRACE(stage.first);
        const Image image = DrawInto(CreateDepthTarget(), [&]()
        {
            unsigned int column = 0;
            for (const Operation& operation : operations)
            {
                WriteStencil(operation.nBefore);
                DrawColumn(column, White);

                SetStencil(CMP_ALWAYS, 9, STENCILOP_KEEP);
                stage.second(operation.eOperation);
                DrawColumn(column, White);

                TestStencil(CMP_EQUAL, operation.nAfter);
                DrawColumn(column++, White);
            }
        });
        EXPECT_EQ(GetColumns(image, 10), std::vector<bool>(10, true));
    }
}

TEST_P(DepthStencilTest, MasksStencil)
{
    const Image image = DrawInto(CreateDepthTarget(), [this]()
    {
        WriteStencil(0x23);
        DrawRect(White, { 0, 0, 2, 4 });
        GetStates().SetStencilWriteMask(0x0F);
        WriteStencil(0xFF);
        DrawRect(White, { 2, 0, 4, 4 });

        TestStencil(CMP_EQUAL, 0x13);
        DrawColumn(0, White);
        GetStates().SetStencilMask(0x0F);
        DrawColumn(1, White);

        GetStates().SetStencilMask(0xFF);
        TestStencil(CMP_EQUAL, 0xFF);
        DrawColumn(2, White);
        TestStencil(CMP_EQUAL, 0x0F);
        DrawColumn(3, White);
    });
    EXPECT_EQ(GetColumns(image, 4), (std::vector<bool> { false, true, false, true }));
}

TEST_P(DepthStencilTest, ClearsBoth)
{
    const Image image = DrawInto(CreateDepthTarget(), [this]()
    {
        GetRenderer().Clear(Vec4f(0.f, 0.f, 0.f, 0.f), 0.5f, 7);
        DrawColumn(0, White, 0.4f);
        DrawColumn(1, White, 0.6f);
        TestStencil(CMP_EQUAL, 7);
        DrawColumn(2, White);
        TestStencil(CMP_EQUAL, 0);
        DrawColumn(3, White);
    });
    EXPECT_EQ(GetColumns(image, 4), (std::vector<bool> { true, false, true, false }));
}

TEST_P(DepthStencilTest, SlopeScaledBiasFollowsSlope)
{
    // From left to right, the depth grows by 1/64 with every pixel
    const auto createSlope = [this](const Rect& rect, const float offset) -> VertexBuffer&
    {
        VertexBuffer& vertices = CreateRect(rect, Vec2i(WIDTH, 4));
        vertices.Lock(BL_WRITE_ONLY);
        for (unsigned int i = 0; i < vertices.GetElementCount(); i++)
            vertices.Position<Vec4f>(i)[2] = 0.25f + offset + (vertices.Position<Vec4f>(i)[0] * 0.5f + 0.5f) * 0.5f;
        vertices.Update();
        vertices.Unlock();
        return vertices;
    };

    const Shader vertexShader = CompilePassThrough(), pixelShader = CompileColor();
    const Image image = DrawInto(CreateDepthTarget(), [&]()
    {
        pixelShader.pInput->SetFloat4(pixelShader["Color"], Vec4f(0.f, 0.f, 0.f, 0.f));
        Draw(vertexShader, pixelShader, createSlope({ 0, 0, WIDTH, 4 }, 0.f));
        pixelShader.pInput->SetFloat4(pixelShader["Color"], White);
        Draw(vertexShader, pixelShader, createSlope({ 0, 0, 1, 4 }, 0.01f));
        GetStates().SetSlopeScaledDepthBias(-1.f);
        if (GetAPI() == API_NVRHI_VULKAN)
            GetStates().SetDepthBias(-0.0001f); // see docs/KNOWN_ISSUES.md
        Draw(vertexShader, pixelShader, createSlope({ 1, 0, 2, 4 }, 0.01f));
        Draw(vertexShader, pixelShader, createSlope({ 2, 0, 3, 4 }, 0.02f));
    });
    EXPECT_EQ(GetColumns(image, 3), (std::vector<bool> { false, true, false }));
}

#include "stdafx.h"
#include "RendererTest.h"

using namespace Synesthesia3D;

#include <Synesthesia3D/Profiler.h>

class ProfilerTest : public RendererTest {};
INSTANTIATE_FOR_ALL_APIS(ProfilerTest);

TEST_P(ProfilerTest, MeasuresMarkers)
{
    const Profiler& profiler = *GetRenderer().GetProfiler();
    RenderTarget& target = CreateTarget(PF_A8R8G8B8, 256, 256);
    const auto drawFrame = [&]()
    {
        DrawInto(target, [this]()
        {
            PUSH_PROFILE_MARKER_WITH_GPU_QUERY("outer");
            DrawRect(glm::vec4(1.f, 0.f, 0.f, 0.f), { 0, 0, 256, 256 });
            PUSH_PROFILE_MARKER_WITH_GPU_QUERY("inner");
            DrawRect(glm::vec4(0.f, 1.f, 0.f, 0.f), { 0, 0, 256, 256 });
            POP_PROFILE_MARKER();
            PUSH_PROFILE_MARKER("not measured");
            POP_PROFILE_MARKER();
            POP_PROFILE_MARKER();
        });
    };

#if ENABLE_PROFILE_MARKERS
    // The results arrive some frames later
    for (unsigned int i = 0; i < 100 && !profiler.RetrieveGPUProfileMarker("outer"); i++)
        drawFrame();

    const GPUProfileMarkerResult* const outer = profiler.RetrieveGPUProfileMarker("outer");
    const GPUProfileMarkerResult* const inner = profiler.RetrieveGPUProfileMarker("inner");
    ASSERT_TRUE(outer && inner);
    EXPECT_STREQ(outer->GetLabel(), "outer");
    EXPECT_GE(inner->GetTiming(), 0.f);
    EXPECT_GE(outer->GetTiming(), inner->GetTiming());
    EXPECT_LT(outer->GetStart(), 60000000.0); // Counted from the first measurement of this renderer
    EXPECT_LE(outer->GetStart(), inner->GetStart());
    EXPECT_LE(inner->GetStart(), inner->GetEnd());
    EXPECT_LE(inner->GetEnd(), outer->GetEnd());
    EXPECT_NEAR(outer->GetTiming(), (outer->GetEnd() - outer->GetStart()) / 1000.0, 0.001);

    EXPECT_EQ(profiler.RetrieveGPUProfileMarkerResult("outer"), outer->GetTiming());
    EXPECT_EQ(profiler.RetrieveGPUProfileMarkerStart("outer"), outer->GetStart());
    EXPECT_EQ(profiler.RetrieveGPUProfileMarkerEnd("outer"), outer->GetEnd());

    // Old results are replaced
    for (unsigned int i = 0; i < 20; i++)
        drawFrame();
    EXPECT_LE(profiler.GetGPUProfileMarkerCount(), 10u);
#else
    drawFrame();
    EXPECT_EQ(profiler.GetGPUProfileMarkerCount(), 0u);
    EXPECT_EQ(profiler.RetrieveGPUProfileMarker("outer"), nullptr);
#endif
    EXPECT_EQ(profiler.RetrieveGPUProfileMarker("not measured"), nullptr);
    EXPECT_EQ(profiler.RetrieveGPUProfileMarkerResult("not measured"), -1.f);
}

#include "stdafx.h"
#include "DebugOutput.h"
#include "RendererTest.h"

namespace
{
    class LastRenderer : public testing::Environment
    {
        void TearDown() override { RendererTest::DestroyRenderer(); }
    };
}

int main(int argc, char** argv)
{
    DebugOutput::StartCapture();
    testing::InitGoogleTest(&argc, argv);
    testing::AddGlobalTestEnvironment(new LastRenderer);
    return RUN_ALL_TESTS();
}

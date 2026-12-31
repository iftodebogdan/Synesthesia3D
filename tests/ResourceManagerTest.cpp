#include "stdafx.h"
#include "RendererTest.h"

using namespace Synesthesia3D;

class ResourceManagerTest : public NullRendererTest {};

TEST_F(ResourceManagerTest, CreatesAndReleases)
{
    Handle<Texture> handle = GetResources().CreateTexture(PF_A8R8G8B8, TT_2D, 8, 4);
    const Handle<Texture> copy = handle;
    ASSERT_NE(GetResources().GetTexture(handle), nullptr);
    EXPECT_EQ(GetResources().GetTexture(handle)->GetWidth(), 8u);
    EXPECT_EQ(GetResources().GetTextureCount(), 1u);

    GetResources().ReleaseTexture(handle);
    EXPECT_EQ(handle, NullHandle);
    EXPECT_EQ(GetResources().GetTexture(copy), nullptr);
    EXPECT_EQ(GetResources().GetTextureCount(), 0u);
}

TEST_F(ResourceManagerTest, ReleasingEmptyHandleDoesNothing)
{
    GetResources().ReleaseTexture(NullHandle);
    GetResources().ReleaseRenderTarget(NullHandle);
}

TEST_F(ResourceManagerTest, SecondReleaseIsReported)
{
    const Handle<Texture> old = GetResources().CreateTexture(PF_A8R8G8B8, TT_2D, 4, 4);
    GetResources().ReleaseTexture(old);
    const Handle<Texture> current = GetResources().CreateTexture(PF_A8R8G8B8, TT_2D, 4, 4);

    EXPECT_DEBUG_DEATH(GetResources().ReleaseTexture(old), "resource \\|\\| !handle");
    EXPECT_NE(GetResources().GetTexture(current), nullptr);
}

TEST_F(ResourceManagerTest, RenderTargetOwnsItsTextures)
{
    const Handle<Texture> other = GetResources().CreateTexture(PF_A8R8G8B8, TT_2D, 4, 4);
    const Handle<RenderTarget> handle = GetResources().CreateRenderTarget(2, PF_A8R8G8B8, 16u, 16u, false, true, PF_D24S8);
    const Handle<Texture> color = GetResources().GetRenderTarget(handle)->GetColorBuffer(1);
    const Handle<Texture> depth = GetResources().GetRenderTarget(handle)->GetDepthBuffer();
    EXPECT_NE(GetResources().GetTexture(color), nullptr);
    EXPECT_NE(GetResources().GetTexture(depth), nullptr);

    GetResources().ReleaseRenderTarget(handle);
    EXPECT_EQ(GetResources().GetTexture(color), nullptr);
    EXPECT_EQ(GetResources().GetTexture(depth), nullptr);
    EXPECT_NE(GetResources().GetTexture(other), nullptr);
    EXPECT_EQ(GetResources().GetTextureCount(), 1u);
}

TEST_F(ResourceManagerTest, WorksAfterReleaseAll)
{
    const Handle<Texture> texture = GetResources().CreateTexture(PF_A8R8G8B8, TT_2D, 4, 4);
    const Handle<IndexBuffer> indices = GetResources().CreateIndexBuffer(3);
    GetResources().ReleaseAll();
    EXPECT_EQ(GetResources().GetTextureCount(), 0u);
    EXPECT_EQ(GetResources().GetIndexBufferCount(), 0u);

    EXPECT_NE(GetResources().GetTexture(GetResources().CreateTexture(PF_A8R8G8B8, TT_2D, 4, 4)), nullptr);
    EXPECT_EQ(GetResources().GetTexture(texture), nullptr);
    EXPECT_EQ(GetResources().GetIndexBuffer(indices), nullptr);
}

TEST_F(ResourceManagerTest, WorksOnSeveralThreads)
{
    std::atomic<unsigned int> mistakes(0);
    std::vector<std::thread> threads;
    for (unsigned int size = 1; size <= 8; size++)
        threads.emplace_back([&, size]()
        {
            std::vector<Handle<IndexBuffer>> handles(50);
            for (unsigned int i = 0; i < 20000; i++)
            {
                Handle<IndexBuffer>& handle = handles[i * 7 % handles.size()];
                if (handle)
                {
                    const Handle<IndexBuffer> old = handle;
                    const IndexBuffer* const buffer = GetResources().GetIndexBuffer(handle);
                    if (!buffer || buffer->GetElementCount() != size)
                        mistakes++;
                    GetResources().ReleaseIndexBuffer(handle);
                    if (GetResources().GetIndexBuffer(old))
                        mistakes++;
                }
                handle = GetResources().CreateIndexBuffer(size);
            }
        });
    for (std::thread& thread : threads)
        thread.join();

    EXPECT_EQ(mistakes, 0u);
    EXPECT_EQ(GetResources().GetIndexBufferCount(), 8u * 50u);
}

TEST_F(ResourceManagerTest, ReleasesVertexData)
{
    Handle<VertexFormat> format = GetResources().CreateVertexFormat(1, VAS_POSITION, VAT_FLOAT4, 0);
    Handle<IndexBuffer> indices = GetResources().CreateIndexBuffer(3);
    Handle<VertexBuffer> vertices = GetResources().CreateVertexBuffer(GetResources().GetVertexFormat(format), 3, GetResources().GetIndexBuffer(indices));
    EXPECT_EQ(GetResources().GetVertexFormatCount(), 1u);
    EXPECT_EQ(GetResources().GetIndexBufferCount(), 1u);
    EXPECT_EQ(GetResources().GetVertexBufferCount(), 1u);

    GetResources().ReleaseVertexBuffer(vertices);
    EXPECT_EQ(vertices, NullHandle);
    EXPECT_EQ(GetResources().GetVertexBufferCount(), 0u);
    EXPECT_NE(GetResources().GetVertexFormat(format), nullptr);
    EXPECT_NE(GetResources().GetIndexBuffer(indices), nullptr);

    GetResources().ReleaseVertexFormat(format);
    GetResources().ReleaseIndexBuffer(indices);
    EXPECT_EQ(GetResources().GetVertexFormatCount(), 0u);
    EXPECT_EQ(GetResources().GetIndexBufferCount(), 0u);
}

TEST_F(ResourceManagerTest, CountsRenderTargets)
{
    Handle<RenderTarget> target = GetResources().CreateRenderTarget(1, PF_A8R8G8B8, 4u, 4u, true, false, PF_NONE);
    EXPECT_EQ(GetResources().GetRenderTargetCount(), 1u);
    EXPECT_TRUE(GetResources().GetRenderTarget(target)->HasMipmaps());
    EXPECT_FALSE(GetResources().GetRenderTarget(target)->HasDepthBuffer());
    GetResources().ReleaseRenderTarget(target);
    EXPECT_EQ(target, NullHandle);
    EXPECT_EQ(GetResources().GetRenderTargetCount(), 0u);

    target = GetResources().CreateRenderTarget(1, PF_A8R8G8B8, 4u, 4u, false, true, PF_D24S8);
    EXPECT_FALSE(GetResources().GetRenderTarget(target)->HasMipmaps());
    EXPECT_TRUE(GetResources().GetRenderTarget(target)->HasDepthBuffer());
}

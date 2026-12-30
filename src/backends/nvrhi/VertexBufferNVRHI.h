#pragma once

#include <Synesthesia3D/ResourceData.h>

#include <nvrhi/nvrhi.h>

#include <Synesthesia3D/VertexBuffer.h>

namespace Synesthesia3D
{
    class VertexFormatNVRHI;
    class IndexBufferNVRHI;

    class VertexBufferNVRHI : public VertexBuffer
    {
    public:
        void Enable(const unsigned int offset = 0) override;
        void Disable() override;
        void Lock(const BufferLocking lockMode) override;
        void Unlock() override;
        void Update() override;

        void Bind() override;
        void Unbind() override;

        nvrhi::IBuffer* const GetBufferNVRHI() const { return m_pVertexBuffer; }

    private:
        VertexBufferNVRHI(
            VertexFormatNVRHI* const vertexFormat, const unsigned int vertexCount,
            IndexBufferNVRHI* const indexBuffer = nullptr, const BufferUsage usage = BU_STATIC);
        ~VertexBufferNVRHI();

        nvrhi::BufferHandle m_pVertexBuffer;

        friend class ResourceManagerNVRHI;
    };
}

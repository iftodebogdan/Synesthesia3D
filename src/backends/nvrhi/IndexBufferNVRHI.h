#pragma once

#include <Synesthesia3D/ResourceData.h>

#include <nvrhi/nvrhi.h>

#include <Synesthesia3D/IndexBuffer.h>

namespace Synesthesia3D
{
    class IndexBufferNVRHI : public IndexBuffer
    {
    public:
        void Enable() override;
        void Disable() override;
        void Lock(const BufferLocking lockMode) override;
        void Unlock() override;
        void Update() override;

        void Bind() override;
        void Unbind() override;

        nvrhi::IBuffer* const GetBufferNVRHI() const { return m_pIndexBuffer; }
        const nvrhi::Format GetFormatNVRHI() const;

    private:
        IndexBufferNVRHI(
            const unsigned int indexCount, const IndexBufferFormat indexFormat,
            const BufferUsage usage = BU_STATIC);
        ~IndexBufferNVRHI();

        nvrhi::BufferHandle m_pIndexBuffer;

        friend class ResourceManagerNVRHI;
    };
}

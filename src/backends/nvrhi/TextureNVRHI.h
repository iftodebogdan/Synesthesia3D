#pragma once

#include <Synesthesia3D/ResourceData.h>

#include <nvrhi/nvrhi.h>

#include <Synesthesia3D/Texture.h>
#include "MappingsNVRHI.h"

namespace Synesthesia3D
{
    class TextureNVRHI : public Texture
    {
    public:
        void Enable(const unsigned int texUnit) const override;
        void Disable(const unsigned int texUnit) const override;
        const bool Lock(const unsigned int mipmapLevel, const BufferLocking lockMode) override;
        const bool Lock(const CubeFace cubeFace, const unsigned int mipmapLevel, const BufferLocking lockMode) override;
        void Unlock() override;
        void Update() override;

        void Bind() override;
        void Unbind() override;

        const unsigned int GetCubeFaceIndex(const CubeFace cubeFace) const override { return CubeFaceIndexNVRHI[cubeFace]; }

        nvrhi::ITexture* const GetTextureNVRHI() const { return m_pTexture; }

        // Format used for shader resource views (sRGB variant if requested and available)
        const nvrhi::Format GetFormatNVRHI(const bool srgb) const;

        // Unique identifier of the underlying GPU resource (changes every time the resource is recreated)
        const unsigned long long GetResourceId() const { return m_nResourceId; }

        // Render targets with mips have their mip chain regenerated after being rendered to (D3D9's auto generated mipmaps)
        void SetMipsDirty() { m_bMipsDirty = m_nMipCount > 1 && IsRenderTarget(); }
        const bool AreMipsDirty() const { return m_bMipsDirty; }

    private:
        TextureNVRHI(
            const PixelFormat pixelFormat, const TextureType texType,
            const unsigned int sizeX, const unsigned int sizeY = 1, const unsigned int sizeZ = 1,
            const unsigned int mipCount = 0, const BufferUsage usage = BU_TEXTURE);
        ~TextureNVRHI();

        void UploadMip(nvrhi::ICommandList* const commandList, const CubeFace face, const unsigned int mip);

        nvrhi::TextureHandle m_pTexture;
        unsigned long long m_nResourceId;
        bool m_bMipsDirty;

        // Mip generation resources (one per destination mip)
        std::vector<nvrhi::FramebufferHandle> m_arrMipGenFramebuffers;
        std::vector<nvrhi::BindingSetHandle> m_arrMipGenBindingSets;

        friend class ResourceManagerNVRHI;
        friend class RendererNVRHI;
    };
}

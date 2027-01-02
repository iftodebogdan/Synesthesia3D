#include "stdafx.h"

#include <iostream>

#include <Synesthesia3D/ResourceData.h>
#include <Synesthesia3D/Renderer.h>
#include <Synesthesia3D/ResourceManager.h>
#include <Synesthesia3D/VertexFormat.h>
#include <Synesthesia3D/VertexBuffer.h>
#include <Synesthesia3D/IndexBuffer.h>
#include <Synesthesia3D/Texture.h>

namespace Synesthesia3D
{
    // The numbers in a file can be wrong, even if its checksum is right. Every operator checks those that it reads before it uses
    // them, and sets the stream's fail bit if one is impossible. Nothing is read from the stream after that.
    namespace
    {
        void Check(std::istream& s_in, const bool isValid)
        {
            if (!isValid)
                s_in.setstate(std::ios::failbit);
        }

        template <typename T>
        void Read(std::istream& s_in, T& value)
        {
            s_in.read((char*)&value, sizeof(T));
        }

        void Read(std::istream& s_in, bool& value)
        {
            s3dByte byte = 0;
            Read(s_in, byte);
            value = byte != 0;
        }

        template <typename T>
        void ReadEnum(std::istream& s_in, T& value, const T first, const T last)
        {
            int number = 0;
            Read(s_in, number);
            Check(s_in, number >= first && number <= last);
            if (s_in)
                value = (T)number;
        }

        // Reads how many bytes or objects follow. Each object takes at least one byte.
        unsigned int ReadCount(std::istream& s_in)
        {
            unsigned int count = 0;
            Read(s_in, count);
            const std::streamoff position = s_in.tellg();
            s_in.seekg(0, std::ios::end);
            const std::streamoff end = s_in.tellg();
            s_in.seekg(position);
            Check(s_in, count <= end - position);
            return s_in ? count : 0;
        }

        void Read(std::istream& s_in, std::string& value)
        {
            value.resize(ReadCount(s_in));
            s_in.read(value.data(), value.size());
        }
    }

    std::ostream& operator<<(std::ostream& output_out, const Model& model_in)
    {
        // model name size
        unsigned int modelNameSize = (unsigned int)model_in.szName.size();
        output_out.write((const char*)&modelNameSize, sizeof(unsigned int));

        // model name
        output_out.write(model_in.szName.c_str(), modelNameSize);

        // mesh count
        unsigned int meshCount = (unsigned int)model_in.arrMesh.size();
        output_out.write((const char*)&meshCount, sizeof(unsigned int));

        // meshes
        for (unsigned int mesh = 0; mesh < meshCount; mesh++)
            output_out << *model_in.arrMesh[mesh];

        // material count
        unsigned int matCount = (unsigned int)model_in.arrMaterial.size();
        output_out.write((const char*)&matCount, sizeof(unsigned int));

        // materials
        for (unsigned int mat = 0; mat < matCount; mat++)
            output_out << *model_in.arrMaterial[mat];

        return output_out;
    }

    std::istream& operator>>(std::istream& s_in, Model& model_out)
    {
        Read(s_in, model_out.szName);

        const unsigned int meshCount = ReadCount(s_in);
        for (unsigned int mesh = 0; mesh < meshCount && s_in; mesh++)
        {
            model_out.arrMesh.push_back(new Model::Mesh);
            s_in >> *model_out.arrMesh.back();
        }

        const unsigned int matCount = ReadCount(s_in);
        for (unsigned int mat = 0; mat < matCount && s_in; mat++)
        {
            model_out.arrMaterial.push_back(new Model::Material);
            s_in >> *model_out.arrMaterial.back();
        }

        for (const Model::Mesh* const mesh : model_out.arrMesh)
            Check(s_in, mesh->nMaterialIdx < matCount);

        return s_in;
    }

    std::ostream & operator<<(std::ostream & output_out, const VertexElement & ve_in)
    {
        output_out.write((const char*)&ve_in.nOffset, sizeof(unsigned int));
        output_out.write((const char*)&ve_in.eType, sizeof(VertexAttributeType));
        output_out.write((const char*)&ve_in.eSemantic, sizeof(VertexAttributeSemantic));
        output_out.write((const char*)&ve_in.nSemanticIdx, sizeof(unsigned int));

        return output_out;
    }

    std::istream & operator>>(std::istream & s_in, VertexElement & ve_out)
    {
        Read(s_in, ve_out.nOffset);
        ReadEnum(s_in, ve_out.eType, VAT_FLOAT1, VAT_SHORT4);
        ReadEnum(s_in, ve_out.eSemantic, VAS_POSITION, VAS_PSIZE);
        Read(s_in, ve_out.nSemanticIdx);
        Check(s_in, ve_out.nSemanticIdx < (ve_out.eSemantic == VAS_TEXCOORD ? VF_MAX_TCOORD_UNITS : ve_out.eSemantic == VAS_COLOR ? VF_MAX_COLOR_UNITS : 1u));

        return s_in;
    }

    std::ostream &operator<<(std::ostream &output_out, VertexFormat &vf_in)
    {
        output_out.write((const char*)&vf_in.m_nAttributeCount, sizeof(unsigned int));
        for (unsigned int i = 0; i < vf_in.m_nAttributeCount; i++)
            output_out << vf_in.m_pElements[i];
        output_out.write((const char*)&vf_in.m_nStride, sizeof(unsigned int));

        return output_out;
    }

    std::istream &operator>>(std::istream &s_in, VertexFormat &vf_out)
    {
        unsigned int attributeCount = 0;
        Read(s_in, attributeCount);
        Check(s_in, attributeCount > 0 && attributeCount <= VF_MAX_ATTRIBUTES);
        if (!s_in)
            return s_in;

        delete[] vf_out.m_pElements;
        vf_out.m_nAttributeCount = attributeCount;
        vf_out.m_pElements = new VertexElement[attributeCount]();
        for (unsigned int i = 0; i < attributeCount; i++)
            s_in >> vf_out.m_pElements[i];

        Read(s_in, vf_out.m_nStride);
        for (unsigned int i = 0; i < attributeCount && s_in; i++)
            Check(s_in, (unsigned long long)vf_out.m_pElements[i].nOffset + VertexFormat::GetAttributeTypeSize(vf_out.m_pElements[i].eType) <= vf_out.m_nStride);

        return s_in;
    }

    std::ostream& operator<<(std::ostream& output_out, VertexBuffer& vb_in)
    {
        output_out << *(Buffer*)&vb_in;

        return output_out;
    }

    std::istream& operator>>(std::istream& s_in, VertexBuffer& vb_out)
    {
        s_in >> *(Buffer*)&vb_out;
        Check(s_in, vb_out.m_nElementSize == vb_out.m_pVertexFormat->GetStride());
        Check(s_in, (unsigned long long)vb_out.m_nElementCount * vb_out.m_nElementSize == vb_out.m_nSize);

        return s_in;
    }

    std::ostream& operator<<(std::ostream& output_out, IndexBuffer& ib_in)
    {
        output_out << *(Buffer*)&ib_in;
        output_out.write((const char*)&ib_in.m_eIndexFormat, sizeof(IndexBufferFormat));

        return output_out;
    }

    std::istream& operator>>(std::istream& s_in, IndexBuffer& ib_out)
    {
        s_in >> *(Buffer*)&ib_out;
        ReadEnum(s_in, ib_out.m_eIndexFormat, IBF_INDEX16, IBF_INDEX32);
        Check(s_in, ib_out.m_nElementSize == (ib_out.m_eIndexFormat == IBF_INDEX16 ? 2u : 4u));
        Check(s_in, (unsigned long long)ib_out.m_nElementCount * ib_out.m_nElementSize == ib_out.m_nSize);

        return s_in;
    }

    std::ostream& operator<<(std::ostream& output_out, Buffer& buf_in)
    {
        output_out.write((const char*)&buf_in.m_nElementCount, sizeof(unsigned int));
        output_out.write((const char*)&buf_in.m_nElementSize, sizeof(unsigned int));
        output_out.write((const char*)&buf_in.m_eBufferUsage, sizeof(BufferUsage));
        output_out.write((const char*)&buf_in.m_nSize, sizeof(unsigned int));
        output_out.write((const char*)buf_in.m_pData, buf_in.m_nSize);

        return output_out;
    }

    std::istream& operator>>(std::istream& s_in, Buffer& buf_out)
    {
        Read(s_in, buf_out.m_nElementCount);
        Read(s_in, buf_out.m_nElementSize);
        ReadEnum(s_in, buf_out.m_eBufferUsage, BU_STATIC, BU_TEXTURE);
        Check(s_in, buf_out.m_eBufferUsage != BU_RENDERTAGET && buf_out.m_eBufferUsage != BU_DEPTHSTENCIL); // they have no data
        buf_out.m_nSize = ReadCount(s_in);
        Check(s_in, buf_out.m_nSize > 0);
        if (!s_in)
            return s_in;

        delete[] buf_out.m_pData;
        buf_out.m_pData = new s3dByte[buf_out.m_nSize];
        s_in.read((char*)buf_out.m_pData, buf_out.m_nSize);

        return s_in;
    }

    std::ostream& operator<<(std::ostream& output_out, const Model::Mesh& mesh_in)
    {
        // mesh name size
        unsigned int meshNameSize = (unsigned int)mesh_in.szName.size();
        output_out.write((const char*)&meshNameSize, sizeof(unsigned int));

        // mesh name
        output_out.write(mesh_in.szName.c_str(), meshNameSize);

        // vertex format data
        output_out << *(mesh_in.pVertexFormat);

        // index buffer data
        output_out << *(mesh_in.pIndexBuffer);

        // vertex buffer data
        output_out << *(mesh_in.pVertexBuffer);

        // material index
        output_out.write((const char*)&mesh_in.nMaterialIdx, sizeof(unsigned int));

        return output_out;
    }

    std::istream& operator>>(std::istream& s_in, Model::Mesh& mesh_out)
    {
        ResourceManager* resMan = Renderer::GetInstance()->GetResourceManager();
        if (!resMan)
            return s_in;

        Read(s_in, mesh_out.szName);

        mesh_out.hVertexFormat = resMan->CreateVertexFormat(1);
        mesh_out.pVertexFormat = resMan->GetVertexFormat(mesh_out.hVertexFormat);
        s_in >> *(mesh_out.pVertexFormat);

        mesh_out.hIndexBuffer = resMan->CreateIndexBuffer(0);
        mesh_out.pIndexBuffer = resMan->GetIndexBuffer(mesh_out.hIndexBuffer);
        s_in >> *(mesh_out.pIndexBuffer);

        mesh_out.hVertexBuffer = resMan->CreateVertexBuffer(
            mesh_out.pVertexFormat,
            0,
            mesh_out.pIndexBuffer);
        mesh_out.pVertexBuffer = resMan->GetVertexBuffer(mesh_out.hVertexBuffer);
        s_in >> *(mesh_out.pVertexBuffer);

        Read(s_in, mesh_out.nMaterialIdx);

        for (unsigned int i = 0; s_in && i < mesh_out.pIndexBuffer->GetElementCount(); i++)
            Check(s_in, mesh_out.pIndexBuffer->GetIndex(i) < mesh_out.pVertexBuffer->GetElementCount());

        if (s_in)
        {
            mesh_out.pVertexFormat->Bind();
            mesh_out.pIndexBuffer->Bind();
            mesh_out.pVertexBuffer->Bind();
        }

        return s_in;
    }

    std::ostream& operator<<(std::ostream& output_out, const Model::Material& mat_in)
    {
        // material name size
        unsigned int matNameSize = (unsigned int)mat_in.szName.size();
        output_out.write((const char*)&matNameSize, sizeof(unsigned int));

        // material name
        output_out.write(mat_in.szName.c_str(), matNameSize);

        // culling
        output_out.write((const char*)&mat_in.bTwoSided, sizeof(bool));

        // shading model
        output_out.write((const char*)&mat_in.eShadingModel, sizeof(Model::Material::ShadingModel));

        // wireframe
        output_out.write((const char*)&mat_in.bEnableWireframe, sizeof(bool));

        // blend mode
        output_out.write((const char*)&mat_in.eBlendMode, sizeof(Model::Material::BlendMode));

        // opacity
        output_out.write((const char*)&mat_in.fOpacity, sizeof(float));

        // alpha mode
        output_out.write((const char*)&mat_in.eAlphaMode, sizeof(Model::Material::AlphaMode));

        // alpha cutoff
        output_out.write((const char*)&mat_in.fAlphaCutoff, sizeof(float));

        // metalness
        output_out.write((const char*)&mat_in.fMetalness, sizeof(float));

        // roughness
        output_out.write((const char*)&mat_in.fRoughness, sizeof(float));

        // bump scaling
        output_out.write((const char*)&mat_in.fBumpScaling, sizeof(float));

        // shininess
        output_out.write((const char*)&mat_in.fShininess, sizeof(float));

        // reflectivity
        output_out.write((const char*)&mat_in.fReflectivity, sizeof(float));

        // shininess strength
        output_out.write((const char*)&mat_in.fShininessStrength, sizeof(float));

        // refraction index
        output_out.write((const char*)&mat_in.fRefractIndex, sizeof(float));

        // diffuse base color
        output_out.write((const char*)&mat_in.vColorDiffuse, sizeof(glm::vec3));

        // ambient base color
        output_out.write((const char*)&mat_in.vColorAmbient, sizeof(glm::vec3));

        // specular base color
        output_out.write((const char*)&mat_in.vColorSpecular, sizeof(glm::vec3));

        // emissive base color
        output_out.write((const char*)&mat_in.vColorEmissive, sizeof(glm::vec3));

        // transparency base color
        output_out.write((const char*)&mat_in.vColorTransparent, sizeof(glm::vec3));

        // reflection base color
        output_out.write((const char*)&mat_in.vColorReflective, sizeof(glm::vec3));

        // number of associated textures
        unsigned int texCount = (unsigned int)mat_in.arrTexture.size();
        output_out.write((const char*)&texCount, sizeof(unsigned int));

        // texture descriptors
        for (unsigned int tex = 0; tex < texCount; tex++)
            output_out << *mat_in.arrTexture[tex];

        return output_out;
    }

    std::istream& operator>>(std::istream& s_in, Model::Material& mat_out)
    {
        Read(s_in, mat_out.szName);
        Read(s_in, mat_out.bTwoSided);
        ReadEnum(s_in, mat_out.eShadingModel, Model::Material::SM_FLAT, Model::Material::SM_PBR);
        Read(s_in, mat_out.bEnableWireframe);
        ReadEnum(s_in, mat_out.eBlendMode, Model::Material::BM_DEFAULT, Model::Material::BM_ADDITIVE);
        Read(s_in, mat_out.fOpacity);
        ReadEnum(s_in, mat_out.eAlphaMode, Model::Material::AM_OPAQUE, Model::Material::AM_BLEND);
        Read(s_in, mat_out.fAlphaCutoff);
        Read(s_in, mat_out.fMetalness);
        Read(s_in, mat_out.fRoughness);
        Read(s_in, mat_out.fBumpScaling);
        Read(s_in, mat_out.fShininess);
        Read(s_in, mat_out.fReflectivity);
        Read(s_in, mat_out.fShininessStrength);
        Read(s_in, mat_out.fRefractIndex);
        Read(s_in, mat_out.vColorDiffuse);
        Read(s_in, mat_out.vColorAmbient);
        Read(s_in, mat_out.vColorSpecular);
        Read(s_in, mat_out.vColorEmissive);
        Read(s_in, mat_out.vColorTransparent);
        Read(s_in, mat_out.vColorReflective);

        const unsigned int texCount = ReadCount(s_in);
        for (unsigned int tex = 0; tex < texCount && s_in; tex++)
        {
            mat_out.arrTexture.push_back(new Model::TextureDesc);
            s_in >> *mat_out.arrTexture.back();
        }

        return s_in;
    }

    std::ostream& operator<<(std::ostream& output_out, const Model::TextureDesc& tex_in)
    {
        // file path size
        unsigned int filePathSize = (unsigned int)tex_in.szFilePath.size();
        output_out.write((const char*)&filePathSize, sizeof(unsigned int));

        // file path
        output_out.write(tex_in.szFilePath.c_str(), filePathSize);

        // texture type
        output_out.write((const char*)&tex_in.eTexType, sizeof(Model::TextureDesc::TextureType));

        // texture channel
        output_out.write((const char*)&tex_in.eChannel, sizeof(Model::TextureDesc::TextureChannel));

        // texture index
        output_out.write((const char*)&tex_in.nTexIndex, sizeof(unsigned int));

        // UV channel
        output_out.write((const char*)&tex_in.nUVChannel, sizeof(unsigned int));

        // texture blend operation
        output_out.write((const char*)&tex_in.eTexOp, sizeof(Model::TextureDesc::TextureOp));

        // texture mapping
        output_out.write((const char*)&tex_in.eTexMapping, sizeof(Model::TextureDesc::TextureMapping));

        // texture blend factor
        output_out.write((const char*)&tex_in.fTexBlend, sizeof(float));

        // texture mapping mode on U
        output_out.write((const char*)&tex_in.eTexMapModeU, sizeof(Model::TextureDesc::TextureMappingMode));

        // texture mapping mode on V
        output_out.write((const char*)&tex_in.eTexMapModeV, sizeof(Model::TextureDesc::TextureMappingMode));

        return output_out;
    }

    std::istream& operator>>(std::istream& s_in, Model::TextureDesc& tex_out)
    {
        Read(s_in, tex_out.szFilePath);
        ReadEnum(s_in, tex_out.eTexType, Model::TextureDesc::TT_NONE, Model::TextureDesc::TT_UNKNOWN);
        ReadEnum(s_in, tex_out.eChannel, Model::TextureDesc::TC_ALL, Model::TextureDesc::TC_ALPHA);
        Read(s_in, tex_out.nTexIndex);
        Read(s_in, tex_out.nUVChannel);
        ReadEnum(s_in, tex_out.eTexOp, Model::TextureDesc::TO_MULTIPLY, Model::TextureDesc::TO_SIGNEDADD);
        ReadEnum(s_in, tex_out.eTexMapping, Model::TextureDesc::TM_UV, Model::TextureDesc::TM_OTHER);
        Read(s_in, tex_out.fTexBlend);
        ReadEnum(s_in, tex_out.eTexMapModeU, Model::TextureDesc::TMM_WRAP, Model::TextureDesc::TMM_DECAL);
        ReadEnum(s_in, tex_out.eTexMapModeV, Model::TextureDesc::TMM_WRAP, Model::TextureDesc::TMM_DECAL);

        return s_in;
    }

    Model::Mesh::~Mesh()
    {
        if (Renderer::GetInstance())
        {
            ResourceManager* resMan = Renderer::GetInstance()->GetResourceManager();
            if (resMan)
            {
                resMan->ReleaseVertexBuffer(hVertexBuffer);
                resMan->ReleaseIndexBuffer(hIndexBuffer);
                resMan->ReleaseVertexFormat(hVertexFormat);
                pVertexFormat = nullptr;
                pIndexBuffer = nullptr;
                pVertexBuffer = nullptr;
            }
        }
    }

    Model::Material::~Material()
    {
        for (unsigned int tex = 0; tex < arrTexture.size(); tex++)
        {
            if (arrTexture[tex] != nullptr)
            {
                delete arrTexture[tex];
                arrTexture[tex] = nullptr;
            }
        }
    }

    Model::~Model()
    {
        for (unsigned int mesh = 0; mesh < arrMesh.size(); mesh++)
        {
            if (arrMesh[mesh] != nullptr)
            {
                delete arrMesh[mesh];
                arrMesh[mesh] = nullptr;
            }
        }

        for (unsigned int mat = 0; mat < arrMaterial.size(); mat++)
        {
            if (arrMaterial[mat] != nullptr)
            {
                delete arrMaterial[mat];
                arrMaterial[mat] = nullptr;
            }
        }
    }

    std::ostream& operator<<(std::ostream& output_out, Texture& tex_in)
    {
        output_out << *(Buffer*)&tex_in;

        output_out.write((char*)&tex_in.m_ePixelFormat, sizeof(PixelFormat));
        output_out.write((char*)&tex_in.m_eTexType, sizeof(TextureType));
        output_out.write((char*)&tex_in.m_nMipCount, sizeof(unsigned int));

        output_out.write((char*)&tex_in.m_nDimensionCount, sizeof(unsigned int));
        for (unsigned int i = 0; i < tex_in.m_nMipCount; i++)
            output_out.write((char*)&tex_in.m_nDimension[i], sizeof(glm::uvec3));
        for (unsigned int i = 0; i < tex_in.m_nMipCount; i++)
            output_out.write((char*)&tex_in.m_nMipSizeBytes[i], sizeof(unsigned int));
        for (unsigned int i = 0; i < tex_in.m_nMipCount; i++)
            output_out.write((char*)&tex_in.m_nMipOffset[i], sizeof(unsigned int));

        return output_out;
    }

    std::istream& operator>>(std::istream& s_in, Texture& tex_out)
    {
        s_in >> *(Buffer*)&tex_out;
        const unsigned int size = tex_out.m_nSize, elementCount = tex_out.m_nElementCount, elementSize = tex_out.m_nElementSize;

        unsigned int mipCount = 0, dimensionCount = 0;
        ReadEnum(s_in, tex_out.m_ePixelFormat, PF_R5G6B5, PF_INTZ);
        ReadEnum(s_in, tex_out.m_eTexType, TT_1D, TT_CUBE);
        Read(s_in, mipCount);
        Read(s_in, dimensionCount);
        Check(s_in, mipCount > 0 && mipCount <= TEX_MAX_MIPMAP_LEVELS);
        if (!s_in)
            return s_in;

        std::vector<glm::uvec3> dimensions(mipCount);
        std::vector<unsigned int> mipSizes(mipCount), mipOffsets(mipCount);
        for (glm::uvec3& dimension : dimensions)
            Read(s_in, dimension);
        for (unsigned int& mipSize : mipSizes)
            Read(s_in, mipSize);
        for (unsigned int& mipOffset : mipOffsets)
            Read(s_in, mipOffset);

        // The first mip has to fit into the data, so that the calculation below cannot overflow
        const glm::u64vec3 firstMip = dimensions[0];
        const unsigned int maxDimension = 1u << (TEX_MAX_MIPMAP_LEVELS - 1);
        Check(s_in, firstMip.x > 0 && firstMip.y > 0 && firstMip.z > 0);
        Check(s_in, firstMip.x <= maxDimension && firstMip.y <= maxDimension && firstMip.z <= maxDimension);
        Check(s_in, firstMip.x * firstMip.y * firstMip.z / (tex_out.IsCompressed() ? 16 : 1) * Texture::GetBytesPerPixel(tex_out.m_ePixelFormat)
            * (tex_out.m_eTexType == TT_CUBE ? FACE_MAX : 1) <= size);
        if (!s_in)
            return s_in;

        // Everything else follows from the first mip
        tex_out.m_nMipCount = mipCount;
        tex_out.m_nElementCount = 0;
        tex_out.ComputeTextureProperties(dimensions[0]);
        Check(s_in, tex_out.m_nMipCount == mipCount && tex_out.m_nDimensionCount == dimensionCount);
        Check(s_in, tex_out.m_nSize == size && tex_out.m_nElementCount == elementCount && tex_out.m_nElementSize == elementSize);
        for (unsigned int i = 0; i < mipCount && s_in; i++)
            Check(s_in, tex_out.m_nDimension[i] == dimensions[i] && tex_out.m_nMipSizeBytes[i] == mipSizes[i] && tex_out.m_nMipOffset[i] == mipOffsets[i]);

        if (s_in)
            tex_out.Bind();

        return s_in;
    }
}

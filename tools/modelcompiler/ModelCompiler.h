#pragma once

#include <Synesthesia3D/ResourceData.h>
using namespace Synesthesia3D;

namespace Synesthesia3DTools
{
    class ModelCompiler
    {
        struct MeshInstance
        {
            unsigned int nMeshIdx;
            aiMatrix4x4 tTransform;
        };

        static void FindMeshes(const aiNode& node, const aiMatrix4x4& parentTransform, std::vector<MeshInstance>& instances);
        static void ApplyTransform(const aiMatrix4x4& transform, VertexBuffer& vertices, IndexBuffer& indices);
        static Model::TextureDesc* FindTexture(const Model::Material& material, const Model::TextureDesc::TextureType type, const char* const path = nullptr);
        static void CompleteMaterial(const aiMaterial& source, Model::Material& material);
        static Model::TextureDesc::TextureType GetTextureType(aiTextureType type);
        static const char* GetEnumString(Model::Material::ShadingModel val);
        static const char* GetEnumString(Model::Material::BlendMode val);
        static const char* GetEnumString(Model::Material::AlphaMode val);
        static const char* GetEnumString(Model::TextureDesc::TextureType val);
        static const char* GetEnumString(Model::TextureDesc::TextureOp val);
        static const char* GetEnumString(Model::TextureDesc::TextureMapping val);
        static const char* GetEnumString(Model::TextureDesc::TextureMappingMode val);

    public:
        bool Run(int argc, char* argv[]);
    };
}

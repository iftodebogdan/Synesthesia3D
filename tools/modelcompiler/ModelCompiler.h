#pragma once

#include <Synesthesia3D/ResourceData.h>
using namespace Synesthesia3D;

namespace Synesthesia3DTools
{
    class ModelCompiler
    {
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

#include "stdafx.h"
#include "RendererTest.h"

using namespace Synesthesia3D;

#include "utils/AssetFile.h"

namespace
{
    // A file's contents before they are compressed
    struct Contents
    {
        std::ostringstream stream;
        std::vector<size_t> arrNumbers; // the positions of those that have to be checked

        void WriteUnchecked(const unsigned int number) { stream.write((const char*)&number, sizeof(number)); }
        void WriteUnchecked(const float number) { stream.write((const char*)&number, sizeof(number)); }

        void Write(const unsigned int number)
        {
            arrNumbers.push_back((size_t)stream.tellp());
            WriteUnchecked(number);
        }

        void Write(const std::string& text)
        {
            Write((unsigned int)text.size());
            stream << text;
        }

        // What is written by an operator. The data of a buffer can have any value.
        void AddNumbers(const size_t position, const size_t count)
        {
            for (size_t i = 0; i < count; i++)
                arrNumbers.push_back(position + i * sizeof(unsigned int));
        }
    };

    // In Debug, each damaged file takes a process of its own, because of the assert
#ifdef _DEBUG
    const size_t MAX_DAMAGED_FILES = 4;
#else
    const size_t MAX_DAMAGED_FILES = 150;
#endif

    size_t GetStep(const size_t count)
    {
        return std::max<size_t>(1, count / MAX_DAMAGED_FILES);
    }
}

class FileTest : public NullRendererTest
{
protected:
    void SetUp() override
    {
        NullRendererTest::SetUp();

        // A test for an assert runs again in a process of its own, which never gets to TearDown(): it uses the same file
        char path[MAX_PATH] = {};
        m_bOwnsFile = !GetEnvironmentVariableA("S3D_TEST_FILE", path, MAX_PATH);
        m_szPath = m_bOwnsFile ? CreateTemporaryFile() : path;
        SetEnvironmentVariableA("S3D_TEST_FILE", m_szPath.c_str());
    }

    void TearDown() override
    {
        if (m_bOwnsFile)
        {
            DeleteFileA(m_szPath.c_str());
            SetEnvironmentVariableA("S3D_TEST_FILE", nullptr);
        }
        NullRendererTest::TearDown();
    }

    static std::string_view GetTextureSignature() { return { S3D_TEXTURE_FILE_HEADER, S3D_TEXTURE_FILE_HEADER_SIZE }; }
    static std::string_view GetModelSignature() { return { S3D_MODEL_FILE_HEADER, S3D_MODEL_FILE_HEADER_SIZE }; }

    void WriteTexture(const std::string& contents) const
    {
        ASSERT_TRUE(WriteAssetFile(m_szPath, GetTextureSignature(), S3D_TEXTURE_FILE_VERSION, contents));
    }

    void WriteModel(const std::string& contents) const
    {
        ASSERT_TRUE(WriteAssetFile(m_szPath, GetModelSignature(), S3D_MODEL_FILE_VERSION, contents));
    }

    // A texture with different bytes everywhere
    Contents CreateTextureContents() const
    {
        Texture& texture = *GetResources().GetTexture(GetResources().CreateTexture(PF_A8R8G8B8, TT_2D, 16, 8));
        for (unsigned int mip = 0; mip < texture.GetMipCount(); mip++)
            for (unsigned int i = 0; i < texture.GetMipSizeBytes(mip); i++)
                texture.GetMipData(mip)[i] = (s3dByte)(i * 7 + mip * 31);

        Contents contents;
        contents.stream << texture;
        contents.AddNumbers(0, 4);
        contents.AddNumbers(16 + texture.GetSize(), 4 + texture.GetMipCount() * 5);
        return contents;
    }

    // A model with one triangle
    Contents CreateModelContents() const
    {
        VertexFormat* const format = GetResources().GetVertexFormat(GetResources().CreateVertexFormat(1, VAS_POSITION, VAT_FLOAT3, 0));
        IndexBuffer* const indices = GetResources().GetIndexBuffer(GetResources().CreateIndexBuffer(3));
        VertexBuffer* const vertices = GetResources().GetVertexBuffer(GetResources().CreateVertexBuffer(format, 3, indices));
        for (unsigned int i = 0; i < 3; i++)
        {
            indices->SetIndex(i, 2 - i);
            vertices->Position<glm::vec3>(i) = glm::vec3((float)i, 5.f, -1.f);
        }

        Contents contents;
        contents.Write("model");
        contents.Write(1); // meshes
        contents.Write("mesh");

        contents.AddNumbers((size_t)contents.stream.tellp(), 6);
        contents.stream << *format;
        contents.AddNumbers((size_t)contents.stream.tellp(), 5); // the indices are numbers as well
        contents.stream << *indices;
        contents.AddNumbers((size_t)contents.stream.tellp() - 4, 5);
        contents.stream << *vertices;
        contents.Write(0); // material of the mesh

        contents.Write(1); // materials
        contents.Write("material");
        contents.stream.put(0); // two-sided
        contents.Write(Model::Material::SM_PBR);
        contents.stream.put(1); // wireframe
        contents.Write(Model::Material::BM_ADDITIVE);
        contents.WriteUnchecked(1.f); // opacity
        contents.Write(Model::Material::AM_MASK);
        contents.WriteUnchecked(0.25f); // alpha cutoff
        contents.WriteUnchecked(0.5f); // metalness
        contents.WriteUnchecked(0.75f); // roughness
        for (unsigned int i = 0; i < 5 + 6 * 3; i++) // other floats, and colors
            contents.WriteUnchecked(1.f);

        contents.Write(1); // textures
        contents.Write("texture.tga");
        contents.Write(Model::TextureDesc::TT_NORMALS);
        contents.Write(Model::TextureDesc::TC_ALPHA);
        contents.WriteUnchecked(0u); // index
        contents.WriteUnchecked(~0u); // UV channel
        contents.Write(Model::TextureDesc::TO_ADD);
        contents.Write(Model::TextureDesc::TM_UV);
        contents.WriteUnchecked(1.f); // blend factor
        contents.Write(Model::TextureDesc::TMM_MIRROR);
        contents.Write(Model::TextureDesc::TMM_CLAMP);
        return contents;
    }

    // Changes the file that has just been written
    void ExpectDamageIsReported(const std::function<bool()>& load) const
    {
        std::ostringstream stream;
        stream << std::ifstream(m_szPath, std::ios::binary).rdbuf();
        const std::string intact = stream.str();
        const auto check = [&](const std::string& name, const std::string& file)
        {
            SCOPED_TRACE(name);
            std::ofstream(m_szPath, std::ios::binary) << file;
            EXPECT_DEBUG_DEATH(EXPECT_FALSE(load()), "Assertion failed");
        };

        check("empty", "");
        check("one more byte", intact + '\0');
        for (size_t i = 0; i < intact.size(); i += GetStep(intact.size()))
        {
            check("cut off after " + std::to_string(i) + " bytes", intact.substr(0, i));
            std::string changed = intact;
            changed[i] ^= 1 << i % 8;
            check("one bit of byte " + std::to_string(i), changed);
        }
    }

    // The checksum of these files is right, because somebody has changed the contents on purpose
    void ExpectImpossibleNumbersAreReported(const Contents& intact, const std::function<void(const std::string&)>& write, const std::function<bool()>& load) const
    {
        const std::string contents = intact.stream.str();
        const auto check = [&](const std::string& name, const std::string& file)
        {
            SCOPED_TRACE(name);
            write(file);
            EXPECT_DEBUG_DEATH(EXPECT_FALSE(load()), "Assertion failed");
        };

        for (size_t i = 0; i < intact.arrNumbers.size(); i += GetStep(intact.arrNumbers.size()))
        {
            const size_t position = intact.arrNumbers[i];
            std::string changed = contents;
            changed.replace(position, 4, "\xFF\xFF\xFF\xFF");
            check("number at " + std::to_string(position), changed);
        }
        for (size_t i = 1; i < contents.size(); i += GetStep(contents.size()))
            check("ends after " + std::to_string(i) + " bytes", contents.substr(0, i));

        EXPECT_EQ(GetResources().GetModelCount(), 0u);
    }

    std::string m_szPath;
    bool m_bOwnsFile = false;
};

TEST_F(FileTest, LoadsTexture)
{
    WriteTexture(CreateTextureContents().stream.str());
    const Texture* const original = GetResources().GetTexture(GetResources().FindTexture("", false));
    Texture* const loaded = GetResources().GetTexture(GetResources().CreateTexture(m_szPath.c_str()));
    ASSERT_NE(loaded, nullptr);
    EXPECT_NE(loaded, original);
    EXPECT_EQ(loaded->GetPixelFormat(), PF_A8R8G8B8);
    EXPECT_EQ(loaded->GetTextureType(), TT_2D);
    EXPECT_EQ(loaded->GetMipCount(), 5u);
    EXPECT_EQ(loaded->GetWidth(1), 8u);
    EXPECT_EQ(loaded->GetHeight(1), 4u);
    EXPECT_EQ(loaded->GetMipData(0)[10], 70);
    EXPECT_EQ(loaded->GetMipData(4)[3], (s3dByte)(3 * 7 + 4 * 31));
    EXPECT_EQ(GetResources().GetTexture(GetResources().FindTexture(m_szPath.c_str())), loaded);
}

TEST_F(FileTest, LoadsModel)
{
    WriteModel(CreateModelContents().stream.str());
    const Model* const model = GetResources().GetModel(GetResources().CreateModel(m_szPath.c_str()));
    ASSERT_NE(model, nullptr);
    EXPECT_EQ(model->szName, "model");
    ASSERT_EQ(model->arrMesh.size(), 1u);
    EXPECT_EQ(model->arrMesh[0]->szName, "mesh");
    EXPECT_EQ(model->arrMesh[0]->pVertexFormat->GetStride(), 12u);
    EXPECT_EQ(model->arrMesh[0]->pIndexBuffer->GetElementCount(), 3u);
    EXPECT_EQ(model->arrMesh[0]->pVertexBuffer->GetElementCount(), 3u);
    EXPECT_EQ(model->arrMesh[0]->pVertexBuffer->Position<glm::vec3>(2), glm::vec3(2.f, 5.f, -1.f));
    ASSERT_EQ(model->arrMaterial.size(), 1u);
    const Model::Material& material = *model->arrMaterial[0];
    EXPECT_EQ(material.szName, "material");
    EXPECT_FALSE(material.bTwoSided);
    EXPECT_TRUE(material.bEnableWireframe);
    EXPECT_EQ(material.eShadingModel, Model::Material::SM_PBR);
    EXPECT_EQ(material.eAlphaMode, Model::Material::AM_MASK);
    EXPECT_EQ(material.fAlphaCutoff, 0.25f);
    EXPECT_EQ(material.fMetalness, 0.5f);
    EXPECT_EQ(material.fRoughness, 0.75f);
    EXPECT_EQ(material.vColorReflective, glm::vec3(1.f));
    ASSERT_EQ(material.arrTexture.size(), 1u);
    EXPECT_EQ(material.arrTexture[0]->szFilePath, "texture.tga");
    EXPECT_EQ(material.arrTexture[0]->eTexType, Model::TextureDesc::TT_NORMALS);
    EXPECT_EQ(material.arrTexture[0]->eChannel, Model::TextureDesc::TC_ALPHA);
    EXPECT_EQ(material.arrTexture[0]->eTexMapModeV, Model::TextureDesc::TMM_CLAMP);
}

TEST_F(FileTest, ReportsDamagedTexture)
{
    WriteTexture(CreateTextureContents().stream.str());
    ExpectDamageIsReported([&] { return (bool)GetResources().CreateTexture(m_szPath.c_str()); });
}

TEST_F(FileTest, ReportsDamagedModel)
{
    WriteModel(CreateModelContents().stream.str());
    ExpectDamageIsReported([&] { return (bool)GetResources().CreateModel(m_szPath.c_str()); });
}

TEST_F(FileTest, ReportsImpossibleNumbersInTexture)
{
    ExpectImpossibleNumbersAreReported(CreateTextureContents(), [&](const std::string& contents) { WriteTexture(contents); },
        [&] { return (bool)GetResources().CreateTexture(m_szPath.c_str()); });
}

TEST_F(FileTest, ReportsImpossibleNumbersInModel)
{
    ExpectImpossibleNumbersAreReported(CreateModelContents(), [&](const std::string& contents) { WriteModel(contents); },
        [&] { return (bool)GetResources().CreateModel(m_szPath.c_str()); });
}

TEST_F(FileTest, ReportsAnotherVersion)
{
    ASSERT_TRUE(WriteAssetFile(m_szPath, GetTextureSignature(), S3D_TEXTURE_FILE_VERSION + 1, CreateTextureContents().stream.str()));
    EXPECT_DEBUG_DEATH(EXPECT_FALSE(GetResources().CreateTexture(m_szPath.c_str())), "Assertion failed");
}

TEST_F(FileTest, MissingFileGivesEmptyHandle)
{
    EXPECT_FALSE(GetResources().CreateTexture((m_szPath + ".missing").c_str()));
    EXPECT_FALSE(GetResources().CreateModel((m_szPath + ".missing").c_str()));
}

#include "stdafx.h"
#include "RendererTest.h"

using namespace Synesthesia3D;

#include <lz4.h>

namespace
{
    // What is stored in front of the compressed data
    struct FileParts
    {
        std::string szHeader;
        unsigned int nVersion;
        unsigned int nPackedSize;
        unsigned int nSize;
        std::string szData;
    };

    void Write(std::ostream& stream, const unsigned int number)
    {
        stream.write((const char*)&number, sizeof(number));
    }

    FileParts Pack(const std::string& header, const unsigned int version, const std::string& contents)
    {
        std::string packed(LZ4_compressBound((int)contents.size()), 0);
        packed.resize(LZ4_compress_default(contents.data(), packed.data(), (int)contents.size(), (int)packed.size()));
        return { header, version, (unsigned int)packed.size(), (unsigned int)contents.size(), packed };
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

    void WriteFile(const FileParts& parts) const
    {
        std::ofstream file(m_szPath, std::ios::binary);
        file.write(parts.szHeader.data(), parts.szHeader.size());
        Write(file, parts.nVersion);
        Write(file, parts.nPackedSize);
        Write(file, parts.nSize);
        file.write(parts.szData.data(), parts.szData.size());
    }

    // A texture with different bytes everywhere
    FileParts PackTexture()
    {
        Texture& texture = *GetResources().GetTexture(GetResources().CreateTexture(PF_A8R8G8B8, TT_2D, 16, 8));
        for (unsigned int mip = 0; mip < texture.GetMipCount(); mip++)
            for (unsigned int i = 0; i < texture.GetMipSizeBytes(mip); i++)
                texture.GetMipData(mip)[i] = (s3dByte)(i * 7 + mip * 31);

        std::ostringstream contents;
        contents << texture;
        return Pack(std::string(S3D_TEXTURE_FILE_HEADER, S3D_TEXTURE_FILE_HEADER_SIZE), S3D_TEXTURE_FILE_VERSION, contents.str());
    }

    // A model with one triangle
    FileParts PackModel()
    {
        std::ostringstream contents;
        const auto writeName = [&](const std::string& name)
        {
            Write(contents, (unsigned int)name.size());
            contents << name;
        };

        VertexFormat* const format = GetResources().GetVertexFormat(GetResources().CreateVertexFormat(1, VAS_POSITION, VAT_FLOAT3, 0));
        IndexBuffer* const indices = GetResources().GetIndexBuffer(GetResources().CreateIndexBuffer(3));
        VertexBuffer* const vertices = GetResources().GetVertexBuffer(GetResources().CreateVertexBuffer(format, 3, indices));
        for (unsigned int i = 0; i < 3; i++)
        {
            indices->SetIndex(i, 2 - i);
            vertices->Position<glm::vec3>(i) = glm::vec3((float)i, 5.f, -1.f);
        }

        writeName("model");
        Write(contents, 1); // meshes
        writeName("mesh");
        contents << *format << *indices << *vertices;
        Write(contents, 0); // material of the mesh
        Write(contents, 0); // materials
        return Pack(std::string(S3D_MODEL_FILE_HEADER, S3D_MODEL_FILE_HEADER_SIZE), S3D_MODEL_FILE_VERSION, contents.str());
    }

    static std::vector<std::pair<std::string, FileParts>> Damage(const FileParts& intact)
    {
        std::vector<std::pair<std::string, FileParts>> files;
        const auto add = [&](const std::string& name, const std::function<void(FileParts&)>& change)
        {
            files.emplace_back(name, intact);
            change(files.back().second);
        };
        add("another header", [](FileParts& file) { file.szHeader[3]++; });
        add("another version", [](FileParts& file) { file.nVersion++; });
        add("no data", [](FileParts& file) { file.nSize = 0; file.szData.clear(); });
        add("stated size too large", [](FileParts& file) { file.nSize += 1000; });
        add("stated size too small", [](FileParts& file) { file.nSize /= 2; });
        add("cut off", [](FileParts& file) { file.szData.resize(file.szData.size() - 1); });
        add("bytes of 255", [](FileParts& file) { file.szData.assign(file.szData.size(), '\xFF'); });
        return files;
    }

    std::string m_szPath;
    bool m_bOwnsFile = false;
};

TEST_F(FileTest, LoadsTexture)
{
    WriteFile(PackTexture());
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
    WriteFile(PackModel());
    const Model* const model = GetResources().GetModel(GetResources().CreateModel(m_szPath.c_str()));
    ASSERT_NE(model, nullptr);
    EXPECT_EQ(model->szName, "model");
    ASSERT_EQ(model->arrMesh.size(), 1u);
    EXPECT_EQ(model->arrMesh[0]->szName, "mesh");
    EXPECT_EQ(model->arrMesh[0]->pVertexFormat->GetStride(), 12u);
    EXPECT_EQ(model->arrMesh[0]->pIndexBuffer->GetElementCount(), 3u);
    EXPECT_EQ(model->arrMesh[0]->pVertexBuffer->GetElementCount(), 3u);
    EXPECT_EQ(model->arrMesh[0]->pVertexBuffer->Position<glm::vec3>(2), glm::vec3(2.f, 5.f, -1.f));
}

TEST_F(FileTest, ReportsDamagedTexture)
{
    for (const auto& file : Damage(PackTexture()))
    {
        SCOPED_TRACE(file.first);
        WriteFile(file.second);
        EXPECT_DEBUG_DEATH(EXPECT_FALSE(GetResources().CreateTexture(m_szPath.c_str())), "Assertion failed");
    }
}

TEST_F(FileTest, ReportsDamagedModel)
{
    for (const auto& file : Damage(PackModel()))
    {
        SCOPED_TRACE(file.first);
        WriteFile(file.second);
        EXPECT_DEBUG_DEATH(EXPECT_FALSE(GetResources().CreateModel(m_szPath.c_str())), "Assertion failed");
    }
}

TEST_F(FileTest, MissingFileGivesEmptyHandle)
{
    EXPECT_FALSE(GetResources().CreateTexture((m_szPath + ".missing").c_str()));
    EXPECT_FALSE(GetResources().CreateModel((m_szPath + ".missing").c_str()));
}

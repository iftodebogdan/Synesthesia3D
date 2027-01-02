#include "stdafx.h"
#include "RendererTest.h"

using namespace Synesthesia3D;

namespace
{
    std::string GetFolder(const std::string& path)
    {
        return path.substr(0, path.find_last_of('\\'));
    }
}

// Runs ModelCompiler and TextureCompiler, which are in the same folder as this program
class AssetToolTest : public NullRendererTest
{
protected:
    void SetUp() override
    {
        NullRendererTest::SetUp();
        m_szFolder = CreateTemporaryFile();
        DeleteFileA(m_szFolder.c_str());
        ASSERT_TRUE(CreateDirectoryA(m_szFolder.c_str(), nullptr));
    }

    void TearDown() override
    {
        std::error_code error;
        std::filesystem::remove_all(m_szFolder, error);
        NullRendererTest::TearDown();
    }

    // Returns the exit code, and what the tool has written to stderr
    std::pair<DWORD, std::string> Run(const std::string& tool, const std::string& options, const std::string& file) const
    {
        char program[MAX_PATH];
        GetModuleFileNameA(nullptr, program, MAX_PATH);
        std::string command = "\"" + GetFolder(program) + "\\" + tool + ".exe\" -q -log \"" + m_szFolder + "\\logs\" -d \"" + m_szFolder + "\\out\" "
            + options + " \"" + m_szFolder + "\\" + file + "\"";

        SECURITY_ATTRIBUTES inherited = { sizeof(inherited), nullptr, TRUE };
        const std::string errorPath = m_szFolder + "\\errors.txt";
        const HANDLE errors = CreateFileA(errorPath.c_str(), GENERIC_WRITE, FILE_SHARE_READ, &inherited, CREATE_ALWAYS, 0, nullptr);
        STARTUPINFOA startup = { sizeof(startup) };
        startup.dwFlags = STARTF_USESTDHANDLES;
        startup.hStdError = errors;
        PROCESS_INFORMATION process = {};
        const BOOL started = CreateProcessA(nullptr, command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process);
        CloseHandle(errors);
        if (!started)
            throw std::runtime_error("Could not start " + command);

        DWORD exitCode = ~0u;
        if (WaitForSingleObject(process.hProcess, 60000) != WAIT_OBJECT_0)
            TerminateProcess(process.hProcess, ~0u);
        GetExitCodeProcess(process.hProcess, &exitCode);
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);

        std::ostringstream text;
        text << std::ifstream(errorPath).rdbuf();
        return { exitCode, text.str() };
    }

    void Write(const std::string& file, const std::string& contents) const
    {
        std::ofstream(m_szFolder + "\\" + file, std::ios::binary) << contents;
    }

    // Uncompressed, 4x2 texels, with blue, green, red and alpha in each
    void WriteImage(const std::string& file, const bool topFirst) const
    {
        const char header[18] = { 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 0, 2, 0, 32, topFirst ? 0x28 : 0x08 };
        std::string contents(header, sizeof(header));
        for (unsigned int y = 0; y < 2; y++)
            for (unsigned int x = 0; x < 4; x++)
                contents += { (char)(x * 10), (char)((topFirst ? y : 1 - y) * 100), (char)200, (char)(255 - x) };
        Write(file, contents);
    }

    Texture* LoadTexture(const std::string& name) const
    {
        return GetResources().GetTexture(GetResources().CreateTexture((m_szFolder + "\\out\\" + name + ".s3dtex").c_str()));
    }

    std::string m_szFolder;
};

TEST_F(AssetToolTest, CompilesTexture)
{
    for (const bool topFirst : { true, false })
    {
        SCOPED_TRACE(topFirst ? "first row at the top" : "first row at the bottom");
        WriteImage("image.tga", topFirst);
        EXPECT_EQ(Run("TextureCompiler", "", "image.tga"), (std::pair<DWORD, std::string>(0, "")));
        Texture* const texture = LoadTexture("image");
        ASSERT_NE(texture, nullptr);
        EXPECT_EQ(texture->GetPixelFormat(), PF_A8R8G8B8);
        EXPECT_EQ(texture->GetTextureType(), TT_2D);
        EXPECT_EQ(texture->GetWidth(), 4u);
        EXPECT_EQ(texture->GetHeight(), 2u);
        ASSERT_EQ(texture->GetMipCount(), 3u);
        for (unsigned int y = 0; y < 2; y++)
            for (unsigned int x = 0; x < 4; x++)
            {
                const s3dByte* const texel = texture->GetMipData(0) + (y * 4 + x) * 4;
                EXPECT_EQ(std::vector<unsigned int>(texel, texel + 4), (std::vector<unsigned int> { x * 10, y * 100, 200, 255 - x })) << "at " << x << ", " << y;
            }
        EXPECT_EQ(texture->GetMipData(2)[2], 200u);
    }
}

TEST_F(AssetToolTest, ConvertsTexture)
{
    WriteImage("image.tga", true);
    EXPECT_EQ(Run("TextureCompiler", "-f A8B8G8R8 -mip 1", "image.tga"), (std::pair<DWORD, std::string>(0, "")));
    Texture* const texture = LoadTexture("image");
    ASSERT_NE(texture, nullptr);
    EXPECT_EQ(texture->GetPixelFormat(), PF_A8B8G8R8);
    EXPECT_EQ(texture->GetMipCount(), 1u);
    const s3dByte* const texel = texture->GetMipData(0) + 7 * 4;
    EXPECT_EQ(std::vector<unsigned int>(texel, texel + 4), (std::vector<unsigned int> { 200, 100, 30, 252 }));
}

TEST_F(AssetToolTest, CompilesModel)
{
    Write("model.mtl", "newmtl Stone\nKd 0.25 0.5 0.75\nNs 20\nillum 2\nmap_Kd -clamp on textures\\stone.tga\n");
    Write("model.obj",
        "mtllib model.mtl\n"
        "v 0 0 1\nv 1 0 1\nv 1 2 1\nv 0 2 1\n"
        "vt 0 0\nvt 1 0\nvt 1 1\nvt 0 1\n"
        "vn 0 0 1\n"
        "usemtl Stone\n"
        "f 1/1/1 2/2/1 3/3/1 4/4/1\n");
    EXPECT_EQ(Run("ModelCompiler", "", "model.obj"), (std::pair<DWORD, std::string>(0, "")));

    const std::string path = m_szFolder + "\\out\\model.s3dmdl";
    const Handle<Model> handle = GetResources().CreateModel(path.c_str());
    ASSERT_TRUE(handle);
    EXPECT_EQ(GetResources().GetModelCount(), 1u);
    EXPECT_EQ(GetResources().FindModel(path.c_str()), handle);
    EXPECT_EQ(GetResources().FindModel("model.s3dmdl", false), handle);
    EXPECT_FALSE(GetResources().FindModel("model.s3dmdl"));

    const Model& model = *GetResources().GetModel(handle);
    ASSERT_EQ(model.arrMesh.size(), 1u);
    const Model::Mesh& mesh = *model.arrMesh[0];
    ASSERT_EQ(mesh.pVertexBuffer->GetElementCount(), 4u);
    EXPECT_EQ(mesh.pIndexBuffer->GetElementCount(), 6u);
    EXPECT_EQ(mesh.pIndexBuffer->GetIndexFormat(), IBF_INDEX16);
    EXPECT_TRUE(mesh.pVertexBuffer->HasNormal() && mesh.pVertexBuffer->HasTangent() && mesh.pVertexBuffer->HasBinormal());
    ASSERT_TRUE(mesh.pVertexBuffer->HasTexCoord(0));

    // The file is right-handed and has the origin of textures at the bottom
    for (unsigned int i = 0; i < 4; i++)
    {
        const glm::vec3 position = mesh.pVertexBuffer->Position<glm::vec3>(i);
        const glm::vec2 texCoord = mesh.pVertexBuffer->TexCoord<glm::vec2>(i, 0);
        EXPECT_EQ(position[2], -1.f);
        EXPECT_EQ(texCoord, glm::vec2(position[0], 1.f - position[1] / 2.f));
        EXPECT_EQ(mesh.pVertexBuffer->Normal<glm::vec3>(i), glm::vec3(0.f, 0.f, -1.f));
    }

    ASSERT_LT(mesh.nMaterialIdx, model.arrMaterial.size());
    const Model::Material& material = *model.arrMaterial[mesh.nMaterialIdx];
    EXPECT_EQ(material.szName, "Stone");
    EXPECT_EQ(material.vColorDiffuse, glm::vec3(0.25f, 0.5f, 0.75f));
    ASSERT_EQ(material.arrTexture.size(), 1u);
    EXPECT_EQ(material.arrTexture[0]->eTexType, Model::TextureDesc::TT_DIFFUSE);
    EXPECT_EQ(material.arrTexture[0]->eChannel, Model::TextureDesc::TC_ALL);
    EXPECT_EQ(material.arrTexture[0]->eTexMapModeU, Model::TextureDesc::TMM_CLAMP);
    EXPECT_EQ(material.arrTexture[0]->eTexMapModeV, Model::TextureDesc::TMM_CLAMP);
    EXPECT_EQ(material.arrTexture[0]->szFilePath, "textures\\stone.tga");
    EXPECT_EQ(material.eShadingModel, Model::Material::SM_PHONG);
    EXPECT_EQ(material.eAlphaMode, Model::Material::AM_OPAQUE);
    EXPECT_EQ(material.fMetalness, 0.f);
    EXPECT_EQ(material.fRoughness, 1.f);

    GetResources().ReleaseModel(handle);
    EXPECT_EQ(GetResources().GetModelCount(), 0u);
    EXPECT_EQ(GetResources().GetVertexBufferCount(), 0u);
    EXPECT_EQ(GetResources().GetIndexBufferCount(), 0u);
    EXPECT_EQ(GetResources().GetVertexFormatCount(), 0u);
}

TEST_F(AssetToolTest, CompilesMaterials)
{
    Write("model.mtl",
        "newmtl Textures\nmap_Kd color.tga\nmap_Pm metalness.tga\nmap_Pr roughness.tga\nnorm normals.tga\nmap_d color.tga\n"
        "newmtl Values\nPm 0.25\nPr 0.5\nmap_d mask.tga\nd 0.9\n"
        "newmtl Both\nPm 0.5\nmap_Pm metalness.tga\n"
        "newmtl Glass\nd 0.5\n");
    std::string object = "mtllib model.mtl\nv 0 0 1\nv 1 0 1\nv 1 2 1\nvt 0 0\nvt 1 0\nvt 1 1\nvn 0 0 1\n";
    for (const char* const material : { "Textures", "Values", "Both", "Glass" })
        object += std::string("usemtl ") + material + "\nf 1/1/1 2/2/1 3/3/1\n";
    Write("model.obj", object);
    EXPECT_EQ(Run("ModelCompiler", "", "model.obj"), (std::pair<DWORD, std::string>(0, "")));
    const Model* const model = GetResources().GetModel(GetResources().CreateModel((m_szFolder + "\\out\\model.s3dmdl").c_str()));
    ASSERT_NE(model, nullptr);

    using Material = Model::Material;
    using TextureDesc = Model::TextureDesc;
    const auto find = [&](const std::string& name) -> const Material&
    {
        for (const Material* const material : model->arrMaterial)
            if (material->szName == name)
                return *material;
        throw std::runtime_error("There is no material " + name);
    };
    using Textures = std::set<std::tuple<TextureDesc::TextureType, std::string, TextureDesc::TextureChannel>>;
    const auto getTextures = [](const Material& material)
    {
        Textures textures;
        for (const TextureDesc* const texture : material.arrTexture)
            textures.emplace(texture->eTexType, texture->szFilePath, texture->eChannel);
        return textures;
    };

    const Material& textures = find("Textures");
    EXPECT_EQ(textures.eShadingModel, Material::SM_PBR);
    EXPECT_EQ(textures.fMetalness, 1.f);
    EXPECT_EQ(textures.fRoughness, 1.f);
    EXPECT_EQ(textures.eAlphaMode, Material::AM_MASK);
    EXPECT_EQ(textures.fAlphaCutoff, 0.5f);
    EXPECT_EQ(getTextures(textures), (Textures {
        { TextureDesc::TT_DIFFUSE, "color.tga", TextureDesc::TC_ALL },
        { TextureDesc::TT_METALNESS, "metalness.tga", TextureDesc::TC_ALL },
        { TextureDesc::TT_ROUGHNESS, "roughness.tga", TextureDesc::TC_ALL },
        { TextureDesc::TT_NORMALS, "normals.tga", TextureDesc::TC_ALL },
        { TextureDesc::TT_OPACITY, "color.tga", TextureDesc::TC_ALPHA } }));

    const Material& values = find("Values");
    EXPECT_EQ(values.eShadingModel, Material::SM_PBR);
    EXPECT_EQ(values.fMetalness, 0.25f);
    EXPECT_EQ(values.fRoughness, 0.5f);
    EXPECT_EQ(values.fOpacity, 0.9f);
    EXPECT_EQ(values.eAlphaMode, Material::AM_MASK);
    EXPECT_EQ(getTextures(values), (Textures { { TextureDesc::TT_OPACITY, "mask.tga", TextureDesc::TC_ALL } }));

    EXPECT_EQ(find("Both").fMetalness, 0.5f);
    EXPECT_NE(find("Glass").eShadingModel, Material::SM_PBR);
    EXPECT_EQ(find("Glass").eAlphaMode, Material::AM_BLEND);
}

TEST_F(AssetToolTest, ReportsUnreadableFiles)
{
    Write("broken.tga", "This is no picture");
    Write("broken.obj", "This is no model");
    const std::pair<const char*, const char*> runs[] = {
        { "TextureCompiler", "missing.tga" }, { "TextureCompiler", "broken.tga" }, { "ModelCompiler", "missing.obj" }, { "ModelCompiler", "broken.obj" } };
    for (const auto& run : runs)
    {
        SCOPED_TRACE(run.second);
        const std::pair<DWORD, std::string> result = Run(run.first, "", run.second);
        EXPECT_EQ(result.first, 1u);
        EXPECT_NE(result.second.find(std::string(run.second) + " : error : "), std::string::npos) << result.second;
    }
    EXPECT_FALSE(std::filesystem::exists(m_szFolder + "\\out"));
}

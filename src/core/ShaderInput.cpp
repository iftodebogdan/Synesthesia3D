#include "stdafx.h"

#include <iostream>

#include <Synesthesia3D/Renderer.h>
#include <Synesthesia3D/ShaderInput.h>
#include <Synesthesia3D/ResourceManager.h>
#include <Synesthesia3D/Texture.h>
#include <Synesthesia3D/ShaderProgram.h>
using namespace Synesthesia3D;

#include <Synesthesia3D/utils/Hash.h>

///////////////////////////////////////////////////////////////////////////////
// Compiler Warning(level 3) C4800                                           //
//                                                                           //
// 'type' : forcing value to bool 'true' or 'false' (performance warning)    //
// This warning is generated when a value that is not bool is assigned or    //
// coerced into type bool.Typically, this message is caused by assigning     //
// int variables to bool variables where the int variable contains only      //
// values true and false, and could be redeclared as type bool.If you cannot //
// rewrite the expression to use type bool, then you can add "!=0" to the    //
// expression, which gives the expression type bool.Casting the expression   //
// to type bool will not disable the warning, which is by design.            //
///////////////////////////////////////////////////////////////////////////////


ShaderInput::ShaderInput(ShaderProgram* const shaderProgram)
    : Buffer(shaderProgram->GetTotalSizeOfInputConstants(), 1u, BU_NONE)
    , m_pShaderProgram(shaderProgram)
{
    assert(shaderProgram);
}

ShaderInput::~ShaderInput()
{}

const bool ShaderInput::GetInputHandleByName(const char* const inputName, unsigned int& inputHandle) const
{
    const unsigned int nNameHash = S3DHASH(inputName);

    for (unsigned int i = 0, n = (unsigned int)m_pShaderProgram->m_arrInputDesc.size(); i < n; i++)
    {
        //if (m_pShaderProgram->m_arrInputDesc[i].szName.compare(inputName) == 0)
        if (m_pShaderProgram->m_arrInputDesc[i].nNameHash == nNameHash)
        {
            inputHandle = i;
            return true;
        }
    }

    inputHandle = ~0u;

#ifdef _DEBUG
    if(Renderer::GetInstance()->GetAPI() != API_NULL)
        std::cout << "Could not find input \"" << inputName << "\" in " <<
            (m_pShaderProgram->GetProgramType() == SPT_VERTEX ? "vertex" : "pixel") <<
            " shader: \"" << m_pShaderProgram->GetFilePath() << "\"\n";
#endif

    return false;
}

const bool ShaderInput::GetInputHandleByNameHash(const unsigned int inputNameHash, unsigned int& inputHandle) const
{
    for (unsigned int i = 0, n = (unsigned int)m_pShaderProgram->m_arrInputDesc.size(); i < n; i++)
    {
        if (m_pShaderProgram->m_arrInputDesc[i].nNameHash == inputNameHash)
        {
            inputHandle = i;
            return true;
        }
    }

    inputHandle = ~0u;

#ifdef _DEBUG
    if (Renderer::GetInstance()->GetAPI() != API_NULL)
        std::cout << "Could not find input with hash value \"" << std::hex << inputNameHash << std::dec << "\" in " <<
        (m_pShaderProgram->GetProgramType() == SPT_VERTEX ? "vertex" : "pixel") <<
        " shader: \"" << m_pShaderProgram->GetFilePath() << "\"\n";
#endif

    return false;
}

void ShaderInput::SetBoolArray(const unsigned int handle, const bool* const data)
{
    assert(handle < m_pShaderProgram->m_arrInputDesc.size());
    const ShaderInputDesc& desc = m_pShaderProgram->m_arrInputDesc[handle];
    
    switch (desc.eRegisterType)
    {
    case RT_BOOL:
        memcpy(
            m_pData + desc.nOffsetInBytes,
            data,
            desc.nRegisterCount
            );
        break;
    case RT_FLOAT4:
        for (unsigned int i = 0; i < desc.nArrayElements; i++)
            for (unsigned int j = 0; j < desc.nColumns; j++)
            {
                float* dest = (float*)(m_pData + desc.nOffsetInBytes);
                unsigned int destRegisterOffset = i * 4u; // 4 floats per register
                
                *(dest + destRegisterOffset + j) = (float)*(data + i * desc.nColumns + j);
                //*(float*)(m_pData + desc.nOffsetInBytes + sizeof(float) * i * 4u + sizeof(float) * j) = (float)*(data + i * desc.nColumns + j);
            }
        break;
    case RT_INT4:
        assert(false);  // This should not happen
    }
}

void ShaderInput::SetBoolArray(const unsigned int handle, const glm::bvec2* const data)
{
    SetBoolArray(handle, (const bool* const)data);
}

void ShaderInput::SetBoolArray(const unsigned int handle, const glm::bvec3* const data)
{
    SetBoolArray(handle, (const bool* const)data);
}

void ShaderInput::SetBoolArray(const unsigned int handle, const glm::bvec4* const data)
{
    SetBoolArray(handle, (const bool* const)data);
}

void ShaderInput::SetBool(const unsigned int handle, const bool data)
{
    SetBoolArray(handle, &data);
}

void ShaderInput::SetBool2(const unsigned int handle, const glm::bvec2 data)
{
    SetBoolArray(handle, glm::value_ptr(data));
}

void ShaderInput::SetBool3(const unsigned int handle, const glm::bvec3 data)
{
    SetBoolArray(handle, glm::value_ptr(data));
}

void ShaderInput::SetBool4(const unsigned int handle, const glm::bvec4 data)
{
    SetBoolArray(handle, glm::value_ptr(data));
}

void ShaderInput::SetFloatArray(const unsigned int handle, const float* const data)
{
    assert(handle < m_pShaderProgram->m_arrInputDesc.size());
    const ShaderInputDesc& desc = m_pShaderProgram->m_arrInputDesc[handle];
    for (unsigned int i = 0; i < desc.nArrayElements; i++)
    {
        memcpy(
            m_pData + desc.nOffsetInBytes + sizeof(float) * 4u * i,
            data + i * desc.nColumns,
            sizeof(float) * desc.nColumns
            );
    }
}

void ShaderInput::SetFloatArray(const unsigned int handle, const glm::vec2* const data)
{
    SetFloatArray(handle, (const float* const)data);
}

void ShaderInput::SetFloatArray(const unsigned int handle, const glm::vec3* const data)
{
    SetFloatArray(handle, (const float* const)data);
}

void ShaderInput::SetFloatArray(const unsigned int handle, const glm::vec4* const data)
{
    SetFloatArray(handle, (const float* const)data);
}

void ShaderInput::SetFloat(const unsigned int handle, const float data)
{
    SetFloatArray(handle, &data);
}

void ShaderInput::SetFloat2(const unsigned int handle, const glm::vec2 data)
{
    SetFloatArray(handle, glm::value_ptr(data));
}

void ShaderInput::SetFloat3(const unsigned int handle, const glm::vec3 data)
{
    SetFloatArray(handle, glm::value_ptr(data));
}

void ShaderInput::SetFloat4(const unsigned int handle, const glm::vec4 data)
{
    SetFloatArray(handle, glm::value_ptr(data));
}

void ShaderInput::SetIntArray(const unsigned int handle, const int* const data)
{
    assert(handle < m_pShaderProgram->m_arrInputDesc.size());
    const ShaderInputDesc& desc = m_pShaderProgram->m_arrInputDesc[handle];

    switch (desc.eRegisterType)
    {
    case RT_INT4:
        for (unsigned int i = 0; i < desc.nArrayElements; i++)
        {
            memcpy(
                m_pData + desc.nOffsetInBytes + sizeof(int) * 4u * i,
                data + i * desc.nColumns,
                sizeof(int) * desc.nColumns
                );
        }
        break;
    case RT_FLOAT4:
        for (unsigned int i = 0; i < desc.nArrayElements; i++)
            for (unsigned int j = 0; j < desc.nColumns; j++)
            {
                float* dest = (float*)(m_pData + desc.nOffsetInBytes);
                unsigned int destRegisterOffset = i * 4u; // 4 floats per register

                *(dest + destRegisterOffset + j) = (float)*(data + i * desc.nColumns + j);
            }
        break;
    case RT_BOOL:
        assert(false);  // This should not happen
    }
}

void ShaderInput::SetIntArray(const unsigned int handle, const glm::ivec2* const data)
{
    SetIntArray(handle, (const int* const)data);
}

void ShaderInput::SetIntArray(const unsigned int handle, const glm::ivec3* const data)
{
    SetIntArray(handle, (const int* const)data);
}

void ShaderInput::SetIntArray(const unsigned int handle, const glm::ivec4* const data)
{
    SetIntArray(handle, (const int* const)data);
}

void ShaderInput::SetInt(const unsigned int handle, const int data)
{
    SetIntArray(handle, &data);
}

void ShaderInput::SetInt2(const unsigned int handle, const glm::ivec2 data)
{
    SetIntArray(handle, glm::value_ptr(data));
}

void ShaderInput::SetInt3(const unsigned int handle, const glm::ivec3 data)
{
    SetIntArray(handle, glm::value_ptr(data));
}

void ShaderInput::SetInt4(const unsigned int handle, const glm::ivec4 data)
{
    SetIntArray(handle, glm::value_ptr(data));
}

const bool ShaderInput::GetBool(const unsigned int handle, const unsigned int idx) const
{
    assert(handle < m_pShaderProgram->m_arrInputDesc.size());
    const ShaderInputDesc& desc = m_pShaderProgram->m_arrInputDesc[handle];
    assert(idx < desc.nArrayElements);
    assert(desc.eInputType == IT_BOOL || desc.eInputType == IT_INT);
    assert(desc.nColumns == 1);
    if (desc.eRegisterType == RT_FLOAT4)
        return (*((float*)(m_pData + desc.nOffsetInBytes) + idx * 4u)) != 0; // see headnote about Compiler Warning(level 3) C4800
    else
        return *((bool*)(m_pData + desc.nOffsetInBytes) + idx);
}

const glm::bvec2 ShaderInput::GetBool2(const unsigned int handle, const unsigned int idx) const
{
    assert(handle < m_pShaderProgram->m_arrInputDesc.size());
    const ShaderInputDesc& desc = m_pShaderProgram->m_arrInputDesc[handle];
    assert(idx < desc.nArrayElements);
    assert(desc.eInputType == IT_BOOL || desc.eInputType == IT_INT);
    assert(desc.nColumns == 2);
    glm::bvec2 retVec;
    if (desc.eRegisterType == RT_FLOAT4)
    {
        retVec[0] = (*(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float))) != 0; // see headnote about Compiler Warning(level 3) C4800
        retVec[1] = (*(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float) + 1u * sizeof(float))) != 0; // see headnote about Compiler Warning(level 3) C4800
    }
    else
    {
        retVec[0] = *(bool*)(m_pData + desc.nOffsetInBytes + idx * desc.nColumns * sizeof(bool));
        retVec[1] = *(bool*)(m_pData + desc.nOffsetInBytes + idx * desc.nColumns * sizeof(bool) + 1u * sizeof(bool));
    }
    return retVec;
}

const glm::bvec3 ShaderInput::GetBool3(const unsigned int handle, const unsigned int idx) const
{
    assert(handle < m_pShaderProgram->m_arrInputDesc.size());
    const ShaderInputDesc& desc = m_pShaderProgram->m_arrInputDesc[handle];
    assert(idx < desc.nArrayElements);
    assert(desc.eInputType == IT_BOOL || desc.eInputType == IT_INT);
    assert(desc.nColumns == 3);
    glm::bvec3 retVec;
    if (desc.eRegisterType == RT_FLOAT4)
    {
        retVec[0] = (*(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float))) != 0; // see headnote about Compiler Warning(level 3) C4800
        retVec[1] = (*(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float) + 1u * sizeof(float))) != 0; // see headnote about Compiler Warning(level 3) C4800
        retVec[2] = (*(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float) + 2u * sizeof(float))) != 0; // see headnote about Compiler Warning(level 3) C4800
    }
    else
    {
        retVec[0] = *(bool*)(m_pData + desc.nOffsetInBytes + idx * desc.nColumns * sizeof(bool));
        retVec[1] = *(bool*)(m_pData + desc.nOffsetInBytes + idx * desc.nColumns * sizeof(bool) + 1u * sizeof(bool));
        retVec[2] = *(bool*)(m_pData + desc.nOffsetInBytes + idx * desc.nColumns * sizeof(bool) + 2u * sizeof(bool));
    }
    return retVec;
}

const glm::bvec4 ShaderInput::GetBool4(const unsigned int handle, const unsigned int idx) const
{
    assert(handle < m_pShaderProgram->m_arrInputDesc.size());
    const ShaderInputDesc& desc = m_pShaderProgram->m_arrInputDesc[handle];
    assert(idx < desc.nArrayElements);
    assert(desc.eInputType == IT_BOOL || desc.eInputType == IT_INT);
    assert(desc.nColumns == 4);
    glm::bvec4 retVec;
    if (desc.eRegisterType == RT_FLOAT4)
    {
        retVec[0] = (*(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float))) != 0; // see headnote about Compiler Warning(level 3) C4800
        retVec[1] = (*(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float) + 1u * sizeof(float))) != 0; // see headnote about Compiler Warning(level 3) C4800
        retVec[2] = (*(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float) + 2u * sizeof(float))) != 0; // see headnote about Compiler Warning(level 3) C4800
        retVec[3] = (*(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float) + 3u * sizeof(float))) != 0; // see headnote about Compiler Warning(level 3) C4800
    }
    else
    {
        retVec[0] = *(bool*)(m_pData + desc.nOffsetInBytes + idx * desc.nColumns * sizeof(bool));
        retVec[1] = *(bool*)(m_pData + desc.nOffsetInBytes + idx * desc.nColumns * sizeof(bool) + 1u * sizeof(bool));
        retVec[2] = *(bool*)(m_pData + desc.nOffsetInBytes + idx * desc.nColumns * sizeof(bool) + 2u * sizeof(bool));
        retVec[3] = *(bool*)(m_pData + desc.nOffsetInBytes + idx * desc.nColumns * sizeof(bool) + 3u * sizeof(bool));
    }
    return retVec;
}

const int ShaderInput::GetInt(const unsigned int handle, const unsigned int idx) const
{
    assert(handle < m_pShaderProgram->m_arrInputDesc.size());
    const ShaderInputDesc& desc = m_pShaderProgram->m_arrInputDesc[handle];
    assert(idx < desc.nArrayElements);
    assert(desc.eInputType == IT_INT);
    assert(desc.nColumns == 1);
    if (desc.eRegisterType == RT_FLOAT4)
        return (int)*((float*)(m_pData + desc.nOffsetInBytes) + idx * 4u);
    else
        return *((int*)(m_pData + desc.nOffsetInBytes) + idx * 4u);
}

const glm::ivec2 ShaderInput::GetInt2(const unsigned int handle, const unsigned int idx) const
{
    assert(handle < m_pShaderProgram->m_arrInputDesc.size());
    const ShaderInputDesc& desc = m_pShaderProgram->m_arrInputDesc[handle];
    assert(idx < desc.nArrayElements);
    assert(desc.eInputType == IT_INT);
    assert(desc.nColumns == 2);
    glm::ivec2 retVec;
    if (desc.eRegisterType == RT_FLOAT4)
    {
        retVec[0] = (int)*(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float));
        retVec[1] = (int)*(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float) + 1u * sizeof(float));
    }
    else
    {
        retVec[0] = *(int*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(int));
        retVec[1] = *(int*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(int) + 1u * sizeof(int));
    }
    return retVec;
}

const glm::ivec3 ShaderInput::GetInt3(const unsigned int handle, const unsigned int idx) const
{
    assert(handle < m_pShaderProgram->m_arrInputDesc.size());
    ShaderInputDesc desc = m_pShaderProgram->m_arrInputDesc[handle];
    assert(idx < desc.nArrayElements);
    assert(desc.eInputType == IT_INT);
    assert(desc.nColumns == 3);
    glm::ivec3 retVec;
    if (desc.eRegisterType == RT_FLOAT4)
    {
        retVec[0] = (int)*(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float));
        retVec[1] = (int)*(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float) + 1u * sizeof(float));
        retVec[2] = (int)*(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float) + 2u * sizeof(float));
    }
    else
    {
        retVec[0] = *(int*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(int));
        retVec[1] = *(int*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(int) + 1u * sizeof(int));
        retVec[2] = *(int*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(int) + 2u * sizeof(int));
    }
    return retVec;
}

const glm::ivec4 ShaderInput::GetInt4(const unsigned int handle, const unsigned int idx) const
{
    assert(handle < m_pShaderProgram->m_arrInputDesc.size());
    ShaderInputDesc desc = m_pShaderProgram->m_arrInputDesc[handle];
    assert(idx < desc.nArrayElements);
    assert(desc.eInputType == IT_INT);
    assert(desc.nColumns == 4);
    glm::ivec4 retVec;
    if (desc.eRegisterType == RT_FLOAT4)
    {
        retVec[0] = (int)*(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float));
        retVec[1] = (int)*(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float) + 1u * sizeof(float));
        retVec[2] = (int)*(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float) + 2u * sizeof(float));
        retVec[3] = (int)*(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float) + 3u * sizeof(float));
    }
    else
    {
        retVec[0] = *(int*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(int));
        retVec[1] = *(int*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(int) + 1u * sizeof(int));
        retVec[2] = *(int*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(int) + 2u * sizeof(int));
        retVec[3] = *(int*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(int) + 3u * sizeof(int));
    }
    return retVec;
}

const float ShaderInput::GetFloat(const unsigned int handle, const unsigned int idx) const
{
    assert(handle < m_pShaderProgram->m_arrInputDesc.size());
    ShaderInputDesc desc = m_pShaderProgram->m_arrInputDesc[handle];
    assert(idx < desc.nArrayElements);
    assert(desc.eInputType == IT_FLOAT);
    assert(desc.nColumns == 1);
    return *((float*)(m_pData + desc.nOffsetInBytes) + idx * 4u);
}

const glm::vec2 ShaderInput::GetFloat2(const unsigned int handle, const unsigned int idx) const
{
    assert(handle < m_pShaderProgram->m_arrInputDesc.size());
    ShaderInputDesc desc = m_pShaderProgram->m_arrInputDesc[handle];
    assert(idx < desc.nArrayElements);
    assert(desc.eInputType == IT_FLOAT);
    assert(desc.nColumns == 2);
    glm::vec2 retVec;
    retVec[0] = *(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float));
    retVec[1] = *(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float) + 1u * sizeof(float));
    return retVec;
}

const glm::vec3 ShaderInput::GetFloat3(const unsigned int handle, const unsigned int idx) const
{
    assert(handle < m_pShaderProgram->m_arrInputDesc.size());
    ShaderInputDesc desc = m_pShaderProgram->m_arrInputDesc[handle];
    assert(idx < desc.nArrayElements);
    assert(desc.eInputType == IT_FLOAT);
    assert(desc.nColumns == 3);
    glm::vec3 retVec;
    retVec[0] = *(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float));
    retVec[1] = *(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float) + 1u * sizeof(float));
    retVec[2] = *(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float) + 2u * sizeof(float));
    return retVec;
}

const glm::vec4 ShaderInput::GetFloat4(const unsigned int handle, const unsigned int idx) const
{
    assert(handle < m_pShaderProgram->m_arrInputDesc.size());
    ShaderInputDesc desc = m_pShaderProgram->m_arrInputDesc[handle];
    assert(idx < desc.nArrayElements);
    assert(desc.eInputType == IT_FLOAT);
    assert(desc.nColumns == 4);
    glm::vec4 retVec;
    retVec[0] = *(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float));
    retVec[1] = *(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float) + 1u * sizeof(float));
    retVec[2] = *(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float) + 2u * sizeof(float));
    retVec[3] = *(float*)(m_pData + desc.nOffsetInBytes + idx * 4u * sizeof(float) + 3u * sizeof(float));
    return retVec;
}

void ShaderInput::SetMatrix3x3(const unsigned int handle, const glm::mat3 data)
{
    SetMatrixArray<float, 3, 3>(handle, &data);
}

void ShaderInput::SetMatrix4x4(const unsigned int handle, const glm::mat4 data)
{
    SetMatrixArray<float, 4, 4>(handle, &data);
}

const glm::mat3 ShaderInput::GetMatrix3x3(const unsigned int handle, const unsigned int idx) const
{
    return GetMatrix<float, 3, 3>(handle, idx);
}

const glm::mat4 ShaderInput::GetMatrix4x4(const unsigned int handle, const unsigned int idx) const
{
    return GetMatrix<float, 4, 4>(handle, idx);
}

Texture* const ShaderInput::GetTexture(const unsigned int handle) const
{
    assert(handle < m_pShaderProgram->m_arrInputDesc.size());
    const ShaderInputDesc& desc = m_pShaderProgram->m_arrInputDesc[handle];
    const Handle<Texture> texture = *(Handle<Texture>*)(m_pData + desc.nOffsetInBytes);
    return Renderer::GetInstance()->GetResourceManager()->GetTexture(texture);
}

void ShaderInput::SetTexture(const unsigned int handle, const Handle<Texture> texture)
{
    assert(handle < m_pShaderProgram->m_arrInputDesc.size());
    const ShaderInputDesc& desc = m_pShaderProgram->m_arrInputDesc[handle];

#ifdef _DEBUG
    const Texture* const tex = Renderer::GetInstance()->GetResourceManager()->GetTexture(texture);
    assert(
        !tex ||
        (desc.eInputType == IT_SAMPLER) ||
        (desc.eInputType == IT_SAMPLER1D && tex->GetTextureType() == TT_1D) ||
        (desc.eInputType == IT_SAMPLER2D && tex->GetTextureType() == TT_2D) ||
        (desc.eInputType == IT_SAMPLER3D && tex->GetTextureType() == TT_3D) ||
        (desc.eInputType == IT_SAMPLERCUBE && tex->GetTextureType() == TT_CUBE)
        );
#endif
    *(Handle<Texture>*)(m_pData + desc.nOffsetInBytes) = texture;
}

const unsigned int ShaderInput::GetInputCount() const
{
    return (unsigned int)m_pShaderProgram->m_arrInputDesc.size();
}

const ShaderInputDesc& ShaderInput::GetInputDesc(const unsigned int handle) const
{
    assert(handle < GetInputCount());
    return m_pShaderProgram->m_arrInputDesc[handle];
}

void ShaderInput::SetStructArray(const unsigned int handle, const void* const data)
{
    assert(handle < m_pShaderProgram->m_arrInputDesc.size());
    const ShaderInputDesc& desc = m_pShaderProgram->m_arrInputDesc[handle];
    assert(desc.eInputType == IT_STRUCT);
    memcpy(
        m_pData + desc.nOffsetInBytes,
        data,
        desc.nBytes
    );
}

ShaderProgram* const ShaderInput::GetAssociatedShaderProgram() const
{
    return m_pShaderProgram;
}

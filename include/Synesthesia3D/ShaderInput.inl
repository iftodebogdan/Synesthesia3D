namespace Synesthesia3D
{
    template < typename T, const glm::length_t ROWS, const glm::length_t COLS >
    inline void ShaderInput::SetMatrix(const unsigned int handle, const glm::mat<COLS, ROWS, T> data)
    {
        SetMatrixArray<T, ROWS, COLS>(handle, &data);
    }

    template < typename T, const glm::length_t ROWS, const glm::length_t COLS >
    inline void ShaderInput::SetMatrixArray(const unsigned int handle, const glm::mat<COLS, ROWS, T>* const data)
    {
        assert(handle < m_pShaderProgram->m_arrInputDesc.size());
        const ShaderInputDesc& desc = m_pShaderProgram->m_arrInputDesc[handle];
        assert(desc.nRows == ROWS && desc.nColumns == COLS);
        assert((desc.eRegisterType == RT_BOOL) == (typeid(T) == typeid(bool)));
        assert((desc.eRegisterType == RT_INT4) == (typeid(T) == typeid(int)));
        assert((desc.eRegisterType == RT_FLOAT4) == (typeid(T) == typeid(float)));
        for (unsigned int i = 0; i < desc.nArrayElements; i++)
        {
            for (unsigned int j = 0; j < desc.nColumns; j++)
            {
                memcpy(
                    m_pData + desc.nOffsetInBytes + desc.nBytes / desc.nArrayElements * i + j * sizeof(float) * 4u,
                    &data[i][j], // a column
                    sizeof(T) * ROWS
                    );
            }
        }
    }

    template < const glm::length_t ROWS, const glm::length_t COLS >
    inline void ShaderInput::SetMatrix(const unsigned int handle, const glm::mat<COLS, ROWS, float> data)
    {
        SetMatrixArray<float, ROWS, COLS>(handle, &data);
    }

    template < const glm::length_t ROWS, const glm::length_t COLS >
    inline void ShaderInput::SetMatrixArray(const unsigned int handle, const glm::mat<COLS, ROWS, float>* const data)
    {
        SetMatrixArray<float, ROWS, COLS>(handle, data);
    }

    template < typename T, const glm::length_t ROWS, const glm::length_t COLS >
    inline const glm::mat<COLS, ROWS, T> ShaderInput::GetMatrix(const unsigned int handle, const unsigned int idx) const
    {
        glm::mat<COLS, ROWS, T> retMat;
        assert(handle < m_pShaderProgram->m_arrInputDesc.size());
        const ShaderInputDesc& desc = m_pShaderProgram->m_arrInputDesc[handle];
        assert(desc.nRows == ROWS && desc.nColumns == COLS);
        assert((desc.eRegisterType == RT_BOOL) == (typeid(T) == typeid(bool)));
        assert((desc.eRegisterType == RT_INT4) == (typeid(T) == typeid(int)));
        assert((desc.eRegisterType == RT_FLOAT4) == (typeid(T) == typeid(float)));
        for (unsigned int i = 0; i < desc.nColumns; i++)
        {
            memcpy(
                &retMat[i], // a column
                m_pData + desc.nOffsetInBytes + desc.nBytes / desc.nArrayElements * idx + i * sizeof(float) * 4u,
                sizeof(T) * ROWS
                );
        }
        return retMat;
    }

    template < const glm::length_t ROWS, const glm::length_t COLS >
    inline const glm::mat<COLS, ROWS, float> ShaderInput::GetMatrix(const unsigned int handle, const unsigned int idx) const
    {
        return GetMatrix<float, ROWS, COLS>(handle, idx);
    }

    template < typename T >
    inline void ShaderInput::SetStruct(const unsigned int handle, const T& data)
    {
        static_assert(!std::is_pointer<T>::value, "[S3D] ShaderInput::SetStruct() - You cannot pass a pointer to structs");
        static_assert(!std::is_array<T>::value, "[S3D] ShaderInput::SetStruct() - You cannot pass an array of structs");
        SetStructArray<T>(handle, &data);
    }

    template < typename T >
    inline void ShaderInput::SetStructArray(const unsigned int handle, const T* const data)
    {
        static_assert(!std::is_pointer<T>::value && !std::is_array<T>::value, "[S3D] ShaderInput::SetStructArray() - You must pass a pointer or an array of structs");
        assert(handle < m_pShaderProgram->m_arrInputDesc.size());
        // unused struct members at the bottom may be optimized away, so <= instead of == is theoretically valid here
        assert(m_pShaderProgram->m_arrInputDesc[handle].nBytes <= sizeof(T) * m_pShaderProgram->m_arrInputDesc[handle].nArrayElements);
        SetStructArray(handle, (void*)data);
    }

    template < typename T >
    inline const T& ShaderInput::GetStruct(const unsigned int handle, const unsigned int idx) const
    {
        assert(handle < m_pShaderProgram->m_arrInputDesc.size());
        const ShaderInputDesc& desc = m_pShaderProgram->m_arrInputDesc[handle];
        assert(desc.eInputType == IT_STRUCT);
        assert(desc.nBytes / desc.nArrayElements == sizeof(T));
        assert(idx < desc.nArrayElements);
        return *(T*)(m_pData + desc.nOffsetInBytes + sizeof(T) * idx);
    }
}

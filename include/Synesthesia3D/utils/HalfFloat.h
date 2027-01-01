#pragma once


namespace Synesthesia3D
{
    /**
     * @brief   Utility class for encoding and decoding 16 bit floating-point numbers.
     */
    class HalfFloat
    {
        unsigned short m_hValue = 0;    /**< @brief 16 bit floating-point value stored in an unsigned short. */

    public:
        /**
         * @brief Constructor
         */
        HalfFloat() = default;

        /**
         * @brief Constructor
         *
         * @param[in]   value   Source 32 bit floating-point value to be encoded. Values beyond the largest 16 bit one (65504) become that one.
         */
        HalfFloat(const float value);

        /**
         * @brief Operator used for converting a 16 bit floating-point value into a 32 bit floating-point value.
         */
        operator    float() const;
    };
}

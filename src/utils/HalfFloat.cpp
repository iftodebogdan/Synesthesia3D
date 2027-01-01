#include "stdafx.h"

#include <Synesthesia3D/utils/HalfFloat.h>
using namespace Synesthesia3D;

HalfFloat::HalfFloat(const float value)
    : m_hValue(glm::packHalf1x16(std::clamp(value, -65504.f, 65504.f)))
{
    static_assert(sizeof(HalfFloat) == sizeof(unsigned short));
}

HalfFloat::operator float() const
{
    return glm::unpackHalf1x16(m_hValue);
}

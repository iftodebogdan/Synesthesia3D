#pragma once

#include <stdint.h>

/**
 * @brief Used for hashing shader input names.
 * @see Synesthesia3D::ShaderInput::GetInputHandleByNameHash()
 */
constexpr uint32_t S3DHASH(const char* text)
{
    uint32_t hash = 0;
    while (*text)
        hash = hash * 65599u + (uint8_t)*text++;
    return hash ^ (hash >> 16);
}

#pragma once

#include <string>
#include <string_view>

namespace Synesthesia3D
{
    // The files of compiled models and textures: a signature, the version of the contents, and the contents as an LZ4 frame,
    // whose checksums find any damage.
    const bool WriteAssetFile(const std::string& path, const std::string_view signature, const unsigned int version, const std::string& contents);

    // Asserts if there is such a file, but it is damaged, of another type or of another version
    const bool ReadAssetFile(const std::string& path, const std::string_view signature, const unsigned int version, std::string& contents);
}

#pragma once

#include <string>

namespace Synesthesia3DTools
{
    // Also creates the directories above it. Returns false if there is no such directory afterwards.
    inline bool CreateDirectories(const std::string& path)
    {
        for (size_t end = path.find_first_of("/\\"); end != std::string::npos; end = path.find_first_of("/\\", end + 1))
            CreateDirectoryA(path.substr(0, end).c_str(), nullptr);
        CreateDirectoryA(path.c_str(), nullptr);

        const DWORD attributes = GetFileAttributesA(path.c_str());
        return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    }
}

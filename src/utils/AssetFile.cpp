#include "stdafx.h"

#include <climits>
#include <fstream>
#include <memory>

#include <lz4frame.h>
#include <lz4hc.h>

#include "utils/AssetFile.h"
#include "utils/Debug.h"

namespace Synesthesia3D
{
    namespace
    {
        const size_t MAX_CONTENTS_SIZE = INT_MAX;

        // The most that one byte of an LZ4 block can stand for
        const unsigned long long MAX_COMPRESSION_RATIO = 255;

        const bool Decompress(const char* data, size_t size, std::string& contents)
        {
            LZ4F_dctx* context = nullptr;
            if (LZ4F_isError(LZ4F_createDecompressionContext(&context, LZ4F_VERSION)))
                return false;
            const std::unique_ptr<LZ4F_dctx, decltype(&LZ4F_freeDecompressionContext)> owner(context, LZ4F_freeDecompressionContext);

            LZ4F_frameInfo_t info = LZ4F_INIT_FRAMEINFO;
            size_t headerSize = size;
            if (LZ4F_isError(LZ4F_getFrameInfo(context, &info, data, &headerSize)))
                return false;
            data += headerSize;
            size -= headerSize;

            if (info.blockChecksumFlag != LZ4F_blockChecksumEnabled ||
                info.contentSize == 0 || info.contentSize > MAX_CONTENTS_SIZE || info.contentSize > size * MAX_COMPRESSION_RATIO)
                return false;
            contents.resize((size_t)info.contentSize);

            LZ4F_decompressOptions_t options = {};
            options.stableDst = 1;
            size_t contentSize = contents.size(), readSize = size;
            const size_t expected = LZ4F_decompress(context, contents.data(), &contentSize, data, &readSize, &options);
            return expected == 0 && contentSize == contents.size() && readSize == size;
        }
    }

    const bool WriteAssetFile(const std::string& path, const std::string_view signature, const unsigned int version, const std::string& contents)
    {
        if (contents.size() > MAX_CONTENTS_SIZE)
            return false;

        LZ4F_preferences_t preferences = LZ4F_INIT_PREFERENCES;
        preferences.frameInfo.blockSizeID = LZ4F_max4MB;
        preferences.frameInfo.blockChecksumFlag = LZ4F_blockChecksumEnabled;
        preferences.frameInfo.contentSize = contents.size();
        preferences.compressionLevel = LZ4HC_CLEVEL_DEFAULT;

        std::string frame(LZ4F_compressFrameBound(contents.size(), &preferences), 0);
        const size_t frameSize = LZ4F_compressFrame(frame.data(), frame.size(), contents.data(), contents.size(), &preferences);
        if (LZ4F_isError(frameSize))
            return false;

        std::ofstream file(path, std::ios::binary);
        file.write(signature.data(), signature.size());
        file.write((const char*)&version, sizeof(version));
        file.write(frame.data(), frameSize);
        file.close();
        return !file.fail();
    }

    const bool ReadAssetFile(const std::string& path, const std::string_view signature, const unsigned int version, std::string& contents)
    {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file.is_open())
            return false;

        const size_t size = (size_t)file.tellg(), headerSize = signature.size() + sizeof(version);
        const std::unique_ptr<char[]> data = std::make_unique_for_overwrite<char[]>(size);
        file.seekg(0);
        file.read(data.get(), size);

        if (!file || size < headerSize || std::string_view(data.get(), signature.size()) != signature)
        {
            S3D_DBGPRINT("Error: File %s is not an asset file of the expected type", path.c_str());
            assert(0);
            return false;
        }

        unsigned int fileVersion = 0;
        memcpy(&fileVersion, data.get() + signature.size(), sizeof(fileVersion));
        if (fileVersion != version)
        {
            S3D_DBGPRINT("Error: File %s is version %u but version %u was expected", path.c_str(), fileVersion, version);
            assert(0);
            return false;
        }

        if (!Decompress(data.get() + headerSize, size - headerSize, contents))
        {
            S3D_DBGPRINT("Error: File %s is damaged", path.c_str());
            assert(0);
            return false;
        }

        S3D_DBGPRINT("Info: Loading %s (compressed size: %.3f KB, decompressed size: %.3f KB, %.2f%% compression ratio)\n",
            path.c_str(), (float)size / 1024.f, (float)contents.size() / 1024.f, (float)size / (float)contents.size() * 100.f);
        return true;
    }
}

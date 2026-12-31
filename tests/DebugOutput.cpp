#include "stdafx.h"
#include "DebugOutput.h"

// Created before Synesthesia3D's MemoryLeakDetector, and destroyed after it
#pragma warning(disable : 4074)
#pragma init_seg(compiler)

namespace
{
    class Capture
    {
    public:
        // The detector runs after main()
        ~Capture()
        {
            m_arrText[m_nLength] = '\0';
            const char* leak = strstr(m_arrText, "[S3D] Memory leaks");
            bool found = false;
            while (leak && (leak = strchr(leak, '\n')) != nullptr && *++leak)
            {
                // A line with the size, then the lines of its call stack
                const char* end = leak;
                do
                    end = strchr(end, '\n') + 1;
                while (*end == ' ');

                // Google Test never frees what it keeps for each thread. The detector leaves out functions whose source
                // files are missing, and Google Test only has them on the PC that has built it, but always its headers.
                const std::string_view text(leak, end - leak);
                if (text.find("testing::internal::ThreadLocal") == text.npos && text.find("testing::ScopedTrace") == text.npos)
                {
                    fprintf(stderr, "Memory leak: %.*s", (int)(end - leak), leak);
                    found = true;
                }
                leak = end - 1;
            }
            if (found)
            {
                fflush(stderr);
                _exit(EXIT_FAILURE);
            }
        }

        void Add(const char* const text, const size_t length)
        {
            const std::lock_guard<std::mutex> lock(m_tMutex);
            const size_t added = std::min(length, sizeof(m_arrText) - 1 - m_nLength);
            memcpy(m_arrText + m_nLength, text, added);
            m_nLength += added;
        }

        std::string Take()
        {
            const std::lock_guard<std::mutex> lock(m_tMutex);
            const std::string text(m_arrText, m_nLength);
            m_nLength = 0;
            return text;
        }

    private:
        std::mutex m_tMutex;
        char m_arrText[1 << 20]; // not on the heap, which the detector watches
        size_t m_nLength = 0;
    };

    Capture s_tCapture;

    LONG CALLBACK OnException(EXCEPTION_POINTERS* const exception)
    {
        // OutputDebugString() raises this, and handles it itself when there is no debugger
        const EXCEPTION_RECORD& record = *exception->ExceptionRecord;
        if (record.ExceptionCode == DBG_PRINTEXCEPTION_C && record.NumberParameters >= 2 && record.ExceptionInformation[0] > 0)
            s_tCapture.Add(reinterpret_cast<const char*>(record.ExceptionInformation[1]), record.ExceptionInformation[0] - 1);

        return EXCEPTION_CONTINUE_SEARCH;
    }
}

void DebugOutput::StartCapture()
{
    AddVectoredExceptionHandler(1, OnException);

    // A failed assertion ends the program. The reason is often in the last messages.
    signal(SIGABRT, [](int)
    {
        const std::vector<std::string> lines = Take();
        for (size_t i = lines.size() - std::min<size_t>(lines.size(), 10); i < lines.size(); i++)
            fprintf(stderr, "%s\n", lines[i].c_str());
    });
}

std::vector<std::string> DebugOutput::Take()
{
    std::vector<std::string> lines;
    std::istringstream stream(s_tCapture.Take());
    for (std::string line; std::getline(stream, line);)
        if (!line.empty())
            lines.push_back(line);
    return lines;
}

void DebugOutput::ExpectNoProblems(const bool ignoreWarnings)
{
    for (const std::string& line : Take())
    {
        // Google Test prints failures there too
        if (line.find(": error: ") != std::string::npos)
            continue;

        // Without a debug layer there is less to find, but nothing is wrong
        if (line.find("layer") != std::string::npos && line.find("is not available") != std::string::npos)
        {
            static std::set<std::string> s_arrMissing;
            if (s_arrMissing.insert(line).second)
                printf("%s\n", line.c_str());
            continue;
        }

        std::string lowercase = line;
        std::transform(line.begin(), line.end(), lowercase.begin(), [](const char c) { return (char)tolower(c); });
        const auto has = [&](const char* const word) { return lowercase.find(word) != std::string::npos; };
        if (has("error") || has("corruption") || (!ignoreWarnings && (has("warning") || has("live "))))
            ADD_FAILURE() << line;
    }

    // What the failures above have printed
    Take();
}

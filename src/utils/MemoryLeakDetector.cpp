#include "stdafx.h"

#if defined(WIN32) && defined(_DEBUG)

#include <crtdbg.h>
#include <DbgHelp.h>
#include <stdio.h>
#include <unordered_map>

#pragma comment(lib, "dbghelp.lib")

// Nothing calls the detector. Renderer.cpp refers to this, so that the linker keeps it.
extern "C" const int S3D_MemoryLeakDetector = 0;

// Created before the program's other static objects, and destroyed after them
#pragma warning(disable : 4073)
#pragma init_seg(lib)

namespace
{
    // For containers that must not use the heap that is being watched
    template <class T>
    struct ProcessHeapAllocator
    {
        typedef T value_type;

        ProcessHeapAllocator() {}
        template <class U> ProcessHeapAllocator(const ProcessHeapAllocator<U>&) {}

        T* allocate(const size_t count) { return (T*)HeapAlloc(GetProcessHeap(), 0, count * sizeof(T)); }
        void deallocate(T* const memory, const size_t) { HeapFree(GetProcessHeap(), 0, memory); }

        template <class U> bool operator==(const ProcessHeapAllocator<U>&) const { return true; }
        template <class U> bool operator!=(const ProcessHeapAllocator<U>&) const { return false; }
    };

    template <class Key, class Value>
    using Map = std::unordered_map<Key, Value, std::hash<Key>, std::equal_to<Key>, ProcessHeapAllocator<std::pair<const Key, Value>>>;

    // Lists memory that was never freed, with the call stacks that allocated it, when the program ends.
    // This covers the whole program: in Debug builds, all modules share the heap of the C runtime.
    class MemoryLeakDetector
    {
    public:
        MemoryLeakDetector()
        {
            _CrtSetAllocHook(OnHeapChange);
        }

        ~MemoryLeakDetector()
        {
            _CrtSetAllocHook(nullptr);
            Report();
        }

    private:
        struct Allocation
        {
            size_t nSize;
            DWORD nStackHash;
            USHORT nFrameCount;
            void* arrFrames[32];
        };

        struct Leak
        {
            size_t nSize;
            size_t nCount;
            const Allocation* pExample;
        };

        // The runtime holds the lock of its heap while it calls this
        static int __cdecl OnHeapChange(int type, void* block, size_t size, int blockType, long number, const unsigned char*, int)
        {
            if (blockType == _CRT_BLOCK)
                return TRUE;

            Map<long, Allocation>& mapAllocations = ms_cInstance.m_mapAllocations;

            long previousNumber = 0;
            if (block && _CrtIsMemoryBlock(block, (unsigned int)_msize_dbg(block, blockType), &previousNumber, nullptr, nullptr))
                mapAllocations.erase(previousNumber);

            if (type != _HOOK_FREE)
            {
                Allocation& allocation = mapAllocations[number];
                allocation.nSize = size;
                allocation.nFrameCount = CaptureStackBackTrace(1, _countof(allocation.arrFrames), allocation.arrFrames, &allocation.nStackHash);
            }

            return TRUE;
        }

        void Report() const
        {
            if (m_mapAllocations.empty())
            {
                Print("[S3D] No memory leaks\n");
                return;
            }

            // One line of code can leak many times
            Map<DWORD, Leak> mapLeaks;
            for (const auto& entry : m_mapAllocations)
            {
                Leak& leak = mapLeaks[entry.second.nStackHash];
                leak.nSize += entry.second.nSize;
                leak.nCount++;
                leak.pExample = &entry.second;
            }

            const HANDLE process = GetCurrentProcess();
            SymSetOptions(SYMOPT_LOAD_LINES | SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS);
            SymInitialize(process, nullptr, TRUE);

            Print("[S3D] Memory leaks from %zu place(s):\n", mapLeaks.size());
            for (const auto& entry : mapLeaks)
            {
                const Leak& leak = entry.second;
                Print("%zu bytes in %zu block(s)\n", leak.nSize, leak.nCount);
                for (USHORT i = 0; i < leak.pExample->nFrameCount; i++)
                    PrintFrame(process, (DWORD64)(DWORD_PTR)leak.pExample->arrFrames[i] - 1);
            }

            SymCleanup(process);
        }

        // Leaves out the runtime and Windows, whose source files are not on this PC.
        // A double click on such a line in Visual Studio's output window opens the file.
        static void PrintFrame(const HANDLE process, const DWORD64 address)
        {
            DWORD column = 0;
            IMAGEHLP_LINE64 line = { sizeof(IMAGEHLP_LINE64) };
            if (!SymGetLineFromAddr64(process, address, &column, &line) || GetFileAttributesA(line.FileName) == INVALID_FILE_ATTRIBUTES)
                return;

            SYMBOL_INFO_PACKAGE symbol = {};
            symbol.si.SizeOfStruct = sizeof(SYMBOL_INFO);
            symbol.si.MaxNameLen = sizeof(symbol.name);
            SymFromAddr(process, address, nullptr, &symbol.si);
            Print("    %s(%lu): %s\n", line.FileName, line.LineNumber, symbol.si.Name);
        }

        static void Print(const char* const format, ...)
        {
            char text[4096];
            va_list args;
            va_start(args, format);
            _vsnprintf_s(text, _TRUNCATE, format, args);
            va_end(args);
            OutputDebugStringA(text);
        }

        Map<long, Allocation> m_mapAllocations; // by the runtime's allocation number

        static MemoryLeakDetector ms_cInstance;
    };

    MemoryLeakDetector MemoryLeakDetector::ms_cInstance;
}

#endif

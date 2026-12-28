#pragma once

#include <crtdbg.h>
#include <stdlib.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <ctime>
using namespace std;

namespace Synesthesia3DTools
{
    class mstream
    {
    public:
        bool m_bVerbose;
        ofstream coss;
        mstream(const char* fileName, unsigned int mode, bool verbose = true)
        {
            m_bVerbose = verbose; coss.open(fileName, mode);
        }
        ~mstream(void)
        {
            if (coss.is_open()) coss.close();
        }
    };

    template <class T>
    mstream& operator<< (mstream& st, T val)
    {
        st.coss << val;
#ifdef _DEBUG
        st.coss.flush();
        std::ostringstream oss;
        oss << val;
        OutputDebugString(oss.str().c_str());
#endif
        if (st.m_bVerbose)
            cout << val;
        return st;
    };

    // Also prints the error when the tool is quiet, in the format that Visual Studio adds to its error list
    inline void LogError(mstream& st, const char* const inputFile, const string& message)
    {
        st << "[ERROR] " << message << "\n";
        cerr << inputFile << " : error : " << message << endl;
    }

    // A failed assert ends the tool with an error. By default, a dialog would hold up the build.
    inline void DisableErrorDialogs()
    {
        _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
        _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
        _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
    }
}

#pragma once

// What Synesthesia3D, the graphics APIs and their debug layers print for Visual Studio's output window
namespace DebugOutput
{
    void StartCapture();

    // The lines since the last call
    std::vector<std::string> Take();

    // Fails the current test if there is an error, or maybe a warning, in the lines since the last call
    void ExpectNoProblems(const bool ignoreWarnings);
}

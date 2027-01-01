// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//

#pragma once

#ifdef WIN32
    // Exclude rarely-used stuff from Windows headers
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
    #include <WinBase.h>
#endif

// TODO: reference additional headers your program requires here

// Include common header files
#include <assert.h>
#include <malloc.h>

#include <algorithm>

#include <glm/glm.hpp>
#include <glm/gtc/packing.hpp>
#include <glm/gtc/type_ptr.hpp>

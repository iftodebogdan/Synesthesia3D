#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <csignal>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <mutex>
#include <numeric>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

#include <Synesthesia3D/Renderer.h>
#include <Synesthesia3D/ResourceManager.h>
#include <Synesthesia3D/IndexBuffer.h>
#include <Synesthesia3D/RenderState.h>
#include <Synesthesia3D/RenderTarget.h>
#include <Synesthesia3D/SamplerState.h>
#include <Synesthesia3D/ShaderInput.h>
#include <Synesthesia3D/ShaderProgram.h>
#include <Synesthesia3D/Texture.h>
#include <Synesthesia3D/VertexBuffer.h>
#include <Synesthesia3D/VertexFormat.h>
#include <Synesthesia3D/utils/ColorUtility.h>
#include <Synesthesia3D/utils/HalfFloat.h>

// The private headers of Synesthesia3D need this
using namespace gmtl;

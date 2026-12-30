#include "stdafx.h"

#include "RendererNULL.h"
#include "ResourceManagerNULL.h"
#include "RenderStateNULL.h"
#include "SamplerStateNULL.h"
#include "ProfilerNULL.h"
using namespace Synesthesia3D;

const Result RendererNULL::Initialize(void* /*hWnd*/)
{
    m_pResourceManager = new ResourceManagerNULL();
    m_pRenderStateManager = new RenderStateNULL();
    m_pSamplerStateManager = new SamplerStateNULL();

    m_pProfiler = new ProfilerNULL();

    m_pSamplerStateManager->Reset();
    m_pRenderStateManager->Reset();

    DeviceCaps::SupportedScreenFormat ssf;
    ssf.nWidth = 800u;
    ssf.nHeight = 600u;
    ssf.ePixelFormat = PF_NONE;
    ssf.nRefreshRate = 60u;
    m_tDeviceCaps.arrSupportedScreenFormats.push_back(ssf);

    return Result::OK;
}

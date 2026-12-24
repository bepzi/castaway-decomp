#include "common/engine/effects/frameeffectsmanager.h"
#include "common/base/e_standard_macros.h"

void FrameEffectsManager::Init()
{
#if defined(EA_PLATFORM_REVOLUTION)
    m_motionBlurObject = new MotionBlurNGC;
    m_bloomObject = new BloomNGC;
    m_depthOfFieldObject = new DepthOfFieldNGC;
#elif defined(EA_PLATFORM_PS2)
    m_motionBlurObject = new MotionBlurPS2;
    m_bloomObject = new BloomPS2;
    m_depthOfFieldObject = new DepthOfFieldPS2;
#else
#error "MotionBlur, Bloom and DepthOfField are not created for this platform, set them to NULL to go without"
#endif
}

void FrameEffectsManager::Shutdown()
{
    SAFE_DELETE(m_motionBlurObject);
    SAFE_DELETE(m_bloomObject);
    SAFE_DELETE(m_depthOfFieldObject);
}

MotionBlur* FrameEffectsManager::MotionBlurObject() { return m_motionBlurObject; }

Bloom* FrameEffectsManager::BloomObject() { return m_bloomObject; }

DepthOfField* FrameEffectsManager::DepthOfFieldObject() { return m_depthOfFieldObject; }

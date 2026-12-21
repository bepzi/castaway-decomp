#include "common/engine/effects/frameeffectsmanager.h"
#include "common/engine/effects/frameeffects.h"
#include "common/engine/effects/ngc/frameeffectsngc.h"
#include "common/base/e_standard_macros.h"

void FrameEffectsManager::Init()
{
    m_motionBlurObject = new MotionBlurNGC;
    m_bloomObject = new BloomNGC;
    m_depthOfFieldObject = new DepthOfFieldNGC;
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

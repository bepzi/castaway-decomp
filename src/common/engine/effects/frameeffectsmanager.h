#ifndef COMMON_ENGINE_EFFECTS_FRAMEEFFECTSMANAGER_H
#define COMMON_ENGINE_EFFECTS_FRAMEEFFECTSMANAGER_H

#include "common/engine/effects/frameeffects.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/engine/effects/ngc/frameeffectsngc.h"
#elif defined(EA_PLATFORM_PS2)
#include "common/engine/effects/ps2/frameeffectsps2.h"
#endif

class FrameEffectsManager
{
public:
    void Init();
    void Shutdown();
    MotionBlur* MotionBlurObject();
    Bloom* BloomObject();
    DepthOfField* DepthOfFieldObject();

private:
    MotionBlur* m_motionBlurObject;
    Bloom* m_bloomObject;
    DepthOfField* m_depthOfFieldObject;
};

#endif

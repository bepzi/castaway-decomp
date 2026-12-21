#ifndef COMMON_ENGINE_EFFECTS_FRAMEEFFECTSMANAGER_H
#define COMMON_ENGINE_EFFECTS_FRAMEEFFECTSMANAGER_H

#include "common/engine/effects/frameeffects.h"

class Bloom;
class DepthOfField;
class MotionBlur;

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

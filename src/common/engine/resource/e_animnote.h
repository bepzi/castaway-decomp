#ifndef COMMON_ENGINE_RESOURCE_E_ANIMNOTE_H
#define COMMON_ENGINE_RESOURCE_E_ANIMNOTE_H

#include "common/base/core/e_string.h"

namespace anim
{
    enum PropKind
    {
        kAnchor = 0,
        kFootstep = 1,
        kInterruptable = 2,
        kLeftHand = 3,
        kRightHand = 4,
        kSound = 5,
        kXEvt = 6,
        kRumble = 7,
        kShadowEvt = 8,
        kSplash = 9,
        kParticle = 10,
        kCameraBloom = 11,
        kCameraBlur = 12,
        kFrameEffectsBloom = 13,
        kFrameEffectsMotionBlur = 14,
        kFrameEffectsDepthOfField = 15,
        kParticleContinual = 16,
        kParticleContinualOn = 17,
        kParticleContinualOff = 18,
        kIKLeftHand = 19,
        kIKRightHand = 20,
        kIKLeftFoot = 21,
        kIKRightFoot = 22
    };
} // namespace anim

struct EAnimNote
{
    int m_time;
    int m_kind;
    EString m_value;
};

#endif

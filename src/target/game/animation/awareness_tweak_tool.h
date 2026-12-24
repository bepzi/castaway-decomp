#ifndef TARGET_GAME_ANIMATION_AWARENESS_TWEAK_TOOL_H
#define TARGET_GAME_ANIMATION_AWARENESS_TWEAK_TOOL_H

#include "common/base/core/e_vec3.h"

class AwarenessTweakTool
{
public:
    static const float kAwarenessAngleTurnRate;
    static const float kAwarenessLookupDelay;
    static const float kInfluenceTileDistance;
    static const float kAwarenessMaxAllowableAngle;
    static const float kAwarenessMaxAllowablePetAngle;
    static const float kAwarenessMaxAllowableLookupAngle;
    static const float kAwarenessMaxAllowablePetLookupAngle;
    static const float kMaxLookupAngle;
    static const float kTimeBetweenHungerAnims;
    static const float kTotalAngleTurn;

public:
    virtual ~AwarenessTweakTool();
    AwarenessTweakTool();
    static EVec3 kMaxHeadNodeAwarenessAngle();
    static EVec3 kMaxTorsoNodeAwarenessAngle();
    static EVec3 kMaxPetHeadNodeAwarenessAngle();
};

#endif

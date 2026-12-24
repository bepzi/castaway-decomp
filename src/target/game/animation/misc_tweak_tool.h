#ifndef TARGET_GAME_ANIMATION_MISC_TWEAK_TOOL_H
#define TARGET_GAME_ANIMATION_MISC_TWEAK_TOOL_H

class MiscTweakTool
{
public:
    static const int kReselectIdleCount;
    static const int kIdleOverlayChance;
    static const int kIdleOverlayOneChance;
    static const int kIdleOverlayTwoChance;
    static const int kIdleOverlayThreeChance;
    static const int kIdleOverlayFourChance;
    static const int kIdleOverlayFiveChance;
    static const float kLowMotiveValue;
    static const float kImpatientWaitTime;
    static const float kTrackScale;
    static const float kTrackScaleVelocityFactor;
    static const float kTrackScaleTurnFactor;
    static const float kSimMoveWalkVelocity;
    static const float kSimMoveRunVelocity;
    static const float kDogMoveWalkVelocity;
    static const float kDogMoveRunVelocity;
    static const float kSmallDogMoveWalkVelocity;
    static const float kSmallDogMoveRunVelocity;
    static const float kCatMoveWalkVelocity;
    static const float kCatMoveRunVelocity;
    static const float kBoarMoveWalkVelocity;
    static const float kBoarMoveRunVelocity;
    static const float kChimpMoveWalkVelocity;
    static const float kChimpMoveRunVelocity;

public:
    virtual ~MiscTweakTool();
    MiscTweakTool();
};

#endif

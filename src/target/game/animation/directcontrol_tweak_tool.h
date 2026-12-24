#ifndef TARGET_GAME_ANIMATION_DIRECTCONTROL_TWEAK_TOOL_H
#define TARGET_GAME_ANIMATION_DIRECTCONTROL_TWEAK_TOOL_H

class DirectControlTweakTool
{
public:
    static const float kFreeMoveRunVelocity;
    static const float kFreeMoveWalkVelocity;
    static const float kFreeMoveStandingTurnRate;
    static const float kFreeMoveMovingTurnRate;
    static const float kRoutingSidestepVelocity;
    static const float kSidestepStartMotionTrackPos;
    static const float kSidestepStopMotionTrackPos;
    static const float kCameraZoomVelocityFactor;
    static const float s_simRadius;

public:
    virtual ~DirectControlTweakTool();
    DirectControlTweakTool();
};

#endif

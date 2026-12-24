#ifndef TARGET_GAME_ANIMATION_BLENDING_TWEAK_TOOL_H
#define TARGET_GAME_ANIMATION_BLENDING_TWEAK_TOOL_H

class BlendingTweakTool
{
public:
    static const float kExitIdleOverlayBlend;
    static const float kDefaultBlendTime;
    static const float kBlendToDefaultIdle;
    static const float kWalkRunBlendTime;
    static const float kTurnToIdleBlendTime;
    static const float kIdleToSkillBlendTime;
    static const float kEarlyExitBlendTime;
    static const float kTurnToTurnBlendTime;
    static const float kOtherToTurnBlendTime;
    static const float kSidestepBlendTime;
    static const float kAwarenessBlendTime;
    static const float kCarryBlendTime;
    static const float kFastRemoveBlendTime;

public:
    virtual ~BlendingTweakTool();
    BlendingTweakTool();
};

#endif

#ifndef TARGET_GAME_ANIMATION_AUTORUN_TWEAK_TOOL_H
#define TARGET_GAME_ANIMATION_AUTORUN_TWEAK_TOOL_H

class AutorunTweakTool
{
public:
    static const float kNpcAutoRunDistance;
    static const float kPlayerAutoRunDistance;

public:
    virtual ~AutorunTweakTool();
    AutorunTweakTool();
};

#endif

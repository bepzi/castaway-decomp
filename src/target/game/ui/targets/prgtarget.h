#ifndef TARGET_GAME_UI_TARGETS_PRGTARGET_H
#define TARGET_GAME_UI_TARGETS_PRGTARGET_H

#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/uibase.h"

class PRGTarget : public UIObjectBase
{
public:
    virtual ~PRGTarget();
    virtual void SetVariable(const char* szCommand, const char* szParams);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    PRGTarget(bool load_flash);
    void OnCancelKeyPressed(const char*, const char*);
    void SetTabState(bool b);
    void Shutdown();

private:
    bool m_bPRGLoaded;
    unsigned int m_ControllerFilterID;
    int m_SkipStats;
    int m_SkipSections;
};

#endif

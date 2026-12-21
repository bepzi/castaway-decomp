#ifndef TARGET_GAME_UI_TARGETS_EALTARGET_H
#define TARGET_GAME_UI_TARGETS_EALTARGET_H

#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/helpdialog.h"
#include "target/game/ui/core/uibase.h"

class EALTarget : public UIObjectBase, public HelpDialogCallback
{
public:
    virtual ~EALTarget();
    virtual void SetVariable(const char* zVarName, const char*);
    virtual char* GetVariable(const char* zVarName);
    virtual unsigned short* GetLocalizable(const char*);
    virtual void Update();
    EALTarget();
    bool IsDone();
    void InstallCurrentLanguageLogoShader();

protected:
    unsigned int m_ControllerFilterID0;
    bool m_bInitialized;
    bool m_bDone;
    int m_buttonCombo;
};

#endif

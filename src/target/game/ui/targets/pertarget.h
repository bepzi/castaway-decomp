
#ifndef TARGET_GAME_UI_TARGETS_PERTARGET_H
#define TARGET_GAME_UI_TARGETS_PERTARGET_H

#include "target/game/statemachine/statemachineflow.h"
#include "target/game/ui/targets/r2ltarget.h"
#include "target/game/ui/targets/prgtarget.h"
#include "target/game/ui/targets/csptarget.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/targets/uisimulatorsupport.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/targets/uisimulatorsupport.h"

class CSPTarget;
class PRGTarget;
class R2LTarget;


class PERTarget : public UIObjectBase
{
public:
    virtual ~PERTarget();
    virtual void SetVariable(const char* szCommand, const char* szParams);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char*);
    virtual void Update();
    PERTarget();
    static void tutorial_dialog_callback(int);
    void SelectTab(unsigned int whichTab);
    static bool FlashScreenReady();

    static unsigned int m_lastTab;
    static UISimulatorSupport::TutorialGUIManager::TutorialUnlockIndex m_HelpIndex;
    static unsigned int m_HelpSubIndex;

private:
    bool m_bPERLoaded;
    unsigned int m_ControllerFilterID;
    R2LTarget* m_pR2LTarget;
    CSPTarget* m_pCSPTarget;
    PRGTarget* m_pPRGTarget;
};

#endif

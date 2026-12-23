
#ifndef TARGET_GAME_UI_TARGETS_CLPTARGET_H
#define TARGET_GAME_UI_TARGETS_CLPTARGET_H

#include "target/game/aptauxpceorgl.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/callback.hpp"
#include "common/base/core/e_vec2.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/targets/plntarget.h"
#include "target/game/ui/targets/kfttarget.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/ui/core/uiqd.h"
#include "target/game/gamedata.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/simulator/core/object.h"
#include "target/game/optionsrecon.h"
#include "common/engine/utility/e_vibrate.h"
#include "common/base/core/wcharutil.h"
#include "target/game/appmain.h"
#include <stdlib.h>
#include <string.h>

enum eCLPLaunch
{
    eCLPLaunch_hats = 0,
    eCLPLaunch_shirts = 1,
    eCLPLaunch_pants = 2,
    eCLPLaunch_shoes = 3,
    eCLPLaunch_arm = 4,
    eCLPLaunch_waist = 5,
    eCLPLaunch_jewelry = 6,

    eCLPLaunch_cardinal
};

class CLPTarget : public UIObjectBase
{
public:
    static const int kNumIcons = 7;
    static const size_t kReturnStringSize = 128;

public:
    virtual ~CLPTarget();
    virtual void SetVariable(const char* szVar, const char* zValue);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    CLPTarget();
    static bool FlashScreenReady();

    struct PLNIconData
    {
        int shaderId;
        const char* dbStringName;
        const char* interfaceShaderName;
        eCLPLaunch launch;
    };

    static const PLNIconData CLPIconDataTable[kNumIcons];
    static int CLPLastIndex;

private:
    unsigned int m_filterId;
    int m_currentCell;
    KFTTarget* m_pKFTTarget;
    int m_notifyCompleted;
#if defined(EA_PLATFORM_REVOLUTION)
    InteractorModule::WiiMoteToGridInteractor m_WiiMoteToGridInteractor;
    InteractorModule::CursorMovementTracker m_CursorTracker;
    EVec2 m_CursorPoint;
#endif
};

#endif

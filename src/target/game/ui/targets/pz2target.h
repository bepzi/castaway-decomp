#ifndef TARGET_GAME_UI_TARGETS_PZ2TARGET_H
#define TARGET_GAME_UI_TARGETS_PZ2TARGET_H

#include "target/game/aptauxpceorgl.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/targets/paziteminfo.h"
#include "common/base/core/e_vec2.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/core/uibase.h"

struct PAZItemInfo;

class PAZTarget : public UIObjectBase
{
public:
    static const size_t kLocalizableStringSize = 8192;

public:
    virtual ~PAZTarget();
    virtual void SetVariable(const char* szCommand, const char* szValue);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
#if defined(EA_PLATFORM_REVOLUTION)
    virtual void Update();
#endif
    PAZTarget(bool launchMode);
    static bool FlashScreenReady();

private:
    bool m_bPAZLoaded;
    const PAZItemInfo* m_pItemInfoArray;
    unsigned int m_ControllerFilterID;
    unsigned int m_SelectedItem;
    bool m_launchFromLiveMode;
#if defined(EA_PLATFORM_REVOLUTION)
    InteractorModule::WiiMoteToGridInteractor m_WiiMoteToGridInteractor;
    InteractorModule::CursorMovementTracker m_CursorTracker;
    EVec2 m_CursorPoint;
#endif
};

#endif

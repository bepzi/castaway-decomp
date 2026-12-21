
#ifndef TARGET_GAME_UI_TARGETS_COLTARGET_H
#define TARGET_GAME_UI_TARGETS_COLTARGET_H

#include "target/game/aptviewer.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "common/base/core/e_vec2.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/targets/tsupport.h"
#include "target/game/ui/core/callback.hpp"
#include "target/game/simulator/core/inventory.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/ui/core/uiqd.h"
#include "common/base/core/wcharutil.h"
#include "common/engine/utility/e_vibrate.h"
#include "target/game/optionsrecon.h"
#include "target/game/statemachine/statemachineflow.h"
#include "common/engine/manager/e_ctrlmanager.h"


class COLTarget : public UIObjectBase
{
public:
    static const int kNumTreasureMapPieces = 9;

    static const int kNumHieroglyphs = 9;

public:
    virtual ~COLTarget();
    virtual void SetVariable(const char* szCommand, const char* szParams);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    COLTarget();
    void ChangeTab(int tab, bool bChangePanels);
    int GetNumberOfPiecesThisTab();
    char* GetCountsString();

    static int m_heiroglyphics_shaders[kNumHieroglyphs];
    static int m_treasure_map_shaders[kNumTreasureMapPieces];

private:
    UIStringGenerator m_shaderNameTable;
    int m_tab;
    unsigned int m_filterId;
#if defined(EA_PLATFORM_REVOLUTION)
    InteractorModule::WiiMoteToGridInteractor m_WiiMoteToGridInteractor;
    InteractorModule::CursorMovementTracker m_CursorTracker;
    EVec2 m_CursorPoint;
#endif
};

#endif


#ifndef TARGET_GAME_UI_TARGETS_SVQTARGET_H
#define TARGET_GAME_UI_TARGETS_SVQTARGET_H

#include "target/game/aptauxpceorgl.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "common/base/core/e_locstring.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/core/uibase.h"
#include <string.h>
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/ui/targets/uisimulatorsupport.h"

class SVQTarget : public UIObjectBase
{
public:
    enum SQVDialogState
    {
        SVQState_NonPlazaRoot = 0,
        SVQState_PlazaRoot = 1,
        SVQState_NeighborhoodRoot = 2,
        SVQState_QuitConfirm = 3,

        SVQState_End
    };
    enum SVQMode
    {
        SVQ_QuitToMainMenu = 0,
        SVQ_QuitToNeighborhoodScreen = 1
    };

public:
    virtual ~SVQTarget();
    virtual void SetVariable(const char*, const char*);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    SVQTarget(SVQTarget::SVQMode mode);
    void Shutdown();
    void SpawnDialogsBegin();
    void SpawnSaveQuitDialogBox(SVQTarget::SQVDialogState state);
    static ELocString GetQuitWithoutSavingString();
    static ELocString GetMemCardQuitWithoutSavingString();
    static ELocString GetWantToSaveString();
    void Setup_MainMenuPetPlazaDialog();
    void Setup_MainMenuStandardLotDialog();
    void Setup_NeighborhoodDialog();
    void Setup_QuitConfirmDialog();
    void Setup_DeathQuitConfirmDialog();
    void OnCancelDialog();
    void OnSaveQuitDialogClose(int result);
    void OnPetPlazaQuitDialogClose(int result);
    void OnNeighborhoodDialogClose(int result);
    void OnQuitConfirmDialogClose(int result);
    void OnDeathQuitConfirmDialogClose(int result);
    void OnSaveGameComplete(bool);

private:
    bool m_bSVQLoaded;
    SVQTarget::SVQMode m_Mode;
    SVQTarget::SQVDialogState m_BackoutState;
    unsigned int m_ControllerFilterID;
    unsigned int m_DialogIconID;
    UIDialog m_QuitDialog;
};

#endif


#ifndef TARGET_GAME_UI_TARGETS_PPCTARGET_H
#define TARGET_GAME_UI_TARGETS_PPCTARGET_H

#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/core/uireflow.h"
#include "target/game/ui/targets/uisimulatorsupport.h"
#include "target/game/simulator/utility/stringbuffer2.h"
#include "target/game/wstringutil.h"


enum PPCSelectionState
{
    PPC_ADJUSTING = 0,
    PPC_CONVERT = 1,
    PPC_DONE = 2,

    PPC_COUNT
};


class PPCTarget : public UIObjectBase
{
public:
    enum PPCArrowState
    {
        PPC_ARROW_DISABLED = 0,
        PPC_ARROW_READY = 1,
        PPC_ARROW_HIT = 2
    };

public:
    virtual ~PPCTarget();
    virtual void SetVariable(const char* szCommand, const char* szValue);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    PPCTarget();
    bool OnDpadUp();
    bool OnDpadDown();
    bool OnDpadLeft();
    bool OnDpadRight();
    void RefreshLocalizables();
    void CapConversionAmount();
    int SimoleonsToConvert();
    bool OnSelect();
    void CommitTransaction();
    void ShowPPCMenu();
    void ShowPPCMenu_Begin();
    void HidePPCMenu();
    void HidePPCMenu_Begin();
    void UpdateSelectionState(int newState);
    void UpdateSwfArrowState(PPCTarget::PPCArrowState leftState, PPCTarget::PPCArrowState rightState, bool openReflow);

private:
    UIReflow m_reflow;
    bool m_PPCLoaded;
    bool m_PPCActive;
    bool m_PPCActiveNext;
    bool m_tweenActive;
    bool m_PPCAllowCancel;
    unsigned int m_ControllerFilterID;
    int m_PetPointsToConvert;
    PPCSelectionState m_SelectionState;
    UISimulatorSupport::NumericalInputSpinner m_InputSpinner;
};

#endif

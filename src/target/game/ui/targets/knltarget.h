#ifndef TARGET_GAME_UI_TARGETS_KNLTARGET_H
#define TARGET_GAME_UI_TARGETS_KNLTARGET_H

#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/core/uireflow.h"
#include "target/game/ui/targets/uisimulatorsupport.h"

enum KNLSelectionState
{
    KNL_ADJUSTING = 0,
    KNL_BOARD = 1,
    KNL_DONE = 2,

    KNL_COUNT
};

class KNLTarget : public UIObjectBase
{
public:
    enum KNLArrowState
    {
        KNL_ARROW_DISABLED = 0,
        KNL_ARROW_READY = 1,
        KNL_ARROW_HIT = 2
    };

    static const int kFadeDurationMS = 250;
    static const int kFontSize = 12;

public:
    virtual ~KNLTarget();
    virtual void SetVariable(const char* szCommand, const char*);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    KNLTarget();
    bool OnDpadUp();
    bool OnDpadDown();
    bool OnDpadLeft();
    bool OnDpadRight();
    void RefreshLocalizables();
    void CapDitchAmount();
    int PetPointsToSpend();
    bool OnSelect();
    void ShowKNLMenu();
    void ShowKNLMenu_Begin();
    void HideKNLMenu();
    void HideKNLMenu_Begin();
    void UpdateSelectionState(int newState);
    void UpdateSwfArrowState(KNLTarget::KNLArrowState leftState, KNLTarget::KNLArrowState rightState, bool openReflow);
    static void SetKennelParameters(int maximumDays, int costPerDay);
    static int GetUserEnteredDays();
    static int GetCostPerDay();

private:
    UIReflow m_reflow;
    bool m_KNLLoaded;
    bool m_KNLActive;
    bool m_KNLActiveNext;
    bool m_tweenActive;
    int m_lastUpdateFrame;
    int m_framesPressed;
    unsigned int m_ControllerFilterID;
    int m_DaysToDitchPet;
    KNLSelectionState m_SelectionState;
    UISimulatorSupport::NumericalInputSpinner m_InputSpinner;

    static int m_sMaximumKennelDays;
    static int m_sCostPerKennelDay;
    static int m_sUserEnteredDays;
};

#endif

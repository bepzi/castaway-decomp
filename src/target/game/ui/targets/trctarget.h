#ifndef TARGET_GAME_UI_TARGETS_TRCTARGET_H
#define TARGET_GAME_UI_TARGETS_TRCTARGET_H

#include "common/base/core/e_vec2.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/engine/wii/e_wiipadinfo.h"
#endif
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/core/uireflow.h"

enum eTRCState
{
    eTRCState_None = 0,
    eTRCState_Visible = 1,
    eTRCState_Loading = 2,
    eTRCState_Unloading = 3
};

class TRCTarget : public UIObjectBase, public UIDialog
{
public:
    static const int kNumButtons = 3;

public:
    virtual void SetVariable(const char* szCommand, const char*);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    virtual ~TRCTarget();
    virtual void SelectionCallback(int);
    virtual void ZeroInputCallback();
    virtual void HideDialog();
    bool IsShowing() { return m_dialogState == eTRCState_Loading || m_dialogState == eTRCState_Visible; }
    TRCTarget();
    void ShowCoreDialog(long);
#if defined(EA_PLATFORM_REVOLUTION)
    void ShowExtensionDialog(_PADDataType type, long);
#endif
    void ShowBatteryLowDialog(long);
    void SpawnDialog();
    void CalculateBackgroundSize();
    float CalculateMaxOptionWidth();
    EVec2 GetOptionTextSize(unsigned short* text, EVec2 vTL, EVec2 vBR);
    void SetupWidgets();
#if defined(EA_PLATFORM_REVOLUTION)
    void HideDialog(_PADDataType, long);
#endif

private:
    eTRCState m_dialogState;
    unsigned int m_aptFilterId;
    unsigned int m_ignoreFilterId;
    unsigned int m_boxHeight;
    unsigned int m_titleHeight;
    unsigned int m_bodyHeight;
    float m_maxOptionWidth;
    EVec2 m_vBackdropPos;
    EVec2 m_vBodyBox;
    EVec2 m_vPictureSize;
    EVec2 m_vBodyPos;
    EVec2 m_vIconPos;
    bool m_TRCSpawned;
    bool m_TRCLoaded;
    bool m_TRCFlashLoaded;
    bool m_tweenActive;
    UIReflow reflow;
};

extern char* TRC_buttonN_Table[TRCTarget::kNumButtons];

#endif

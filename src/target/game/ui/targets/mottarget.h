#ifndef TARGET_GAME_UI_TARGETS_MOTTARGET_H
#define TARGET_GAME_UI_TARGETS_MOTTARGET_H

#include "target/game/ui/core/uibase.h"

class cXPerson;

enum eMotiveState
{
    eMotiveState_None = 0,
    eMotiveState_Increase = 1,
    eMotiveState_Decrease = 2
};

class MOTTarget : public UIObjectBase
{
public:
    static const int kMotiveBarCount = 8;

public:
    virtual ~MOTTarget();
    virtual void SetVariable(const char* szCommand, const char*);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    MOTTarget();
    void SetAlpha(unsigned int value);
    void ShowMotives();
    bool HideMotives();
    void UpdateMotiveBars(bool skip);
    int ReadMotiveBar(int barNumber);
    void ResetRealMotiveValues();
    void SelectedPersonChanged(cXPerson* person);
    void SetTextButtonPressed(bool textButtonPressed);
    int MapMotiveIDFromBar(int bar);
    int CountUnlockedMotives();

private:
    bool m_MOTLoaded;
    bool m_MOTActive;
    bool m_MOTFlashLoaded;
    bool m_textTweenActive;
    bool m_textButtonPressed;
    bool m_textPanelVisible;
    int m_simulatorSetting[kMotiveBarCount];
    int m_displaySetting[kMotiveBarCount];
    int m_lastDisplayFrame[kMotiveBarCount];
    int m_animationCounter[kMotiveBarCount];
    int m_previousMotiveValue[kMotiveBarCount];
    eMotiveState m_motiveState[kMotiveBarCount];
    bool m_tweenActive;
    bool m_displayState;
    cXPerson* m_selectedPerson;
    bool m_selectedPersonChanged;
    UIReflow m_reflow;
    int m_MotiveX;
    int m_MotiveY;
    int m_MotiveWidth;
    int m_Height;
    int m_numberUnlocked;
    bool m_forceUpdatePending;
};

#endif

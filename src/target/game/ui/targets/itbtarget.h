#ifndef TARGET_GAME_UI_TARGETS_ITBTARGET_H
#define TARGET_GAME_UI_TARGETS_ITBTARGET_H

#include "target/game/ui/core/uibase.h"

class BString2;
class UIDialog;

enum eITBShowState
{
    eITBShowState_None = 0,
    eITBShowState_SmallBubble = 1,
    eITBShowState_BigBubble = 2,
    eITBShowState_Text = 3,
    eITBShowState_FinishText = 4
};

class ITBTarget : public UIObjectBase
{
public:
    static const int kTweenTime = 125;

public:
    virtual ~ITBTarget();
    virtual void SetVariable(const char* szCommand, const char*);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    ITBTarget();
    void ShowIntroThoughtBalloon();
    void HideIntroThoughtBalloon();
    void UpdateIntroThoughtBalloon();
    void SpawnIntroThoughtBalloon(UIDialog* pDialog);
    float GetUserReadTime();

private:
    bool m_ITBLoaded;
    bool m_ITBActive;
    BString2* m_text;
    eITBShowState m_showState;
    bool m_tweenActive;
    bool m_displayState;
    float m_userReadTime;
};

#endif

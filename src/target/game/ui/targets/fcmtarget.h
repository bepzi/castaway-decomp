#ifndef TARGET_GAME_UI_TARGETS_FCMTARGET_H
#define TARGET_GAME_UI_TARGETS_FCMTARGET_H

#include "target/game/ui/core/uibase.h"
#include "target/game/ui/core/uireflow.h"

class FCMTarget : public UIObjectBase
{
public:
    static const int kFlameLevel = 96;

public:
    virtual ~FCMTarget();
    virtual void SetVariable(const char* szCommand, const char*);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char*);
    virtual void Update();
    FCMTarget();
    void ShowFireCodeMeter();
    void HideFireCodeMeter();
    void UpdateFireCodeMeter();
    int GetFireCodeMeterLevel();
    void SetMeterHeight(int h);

private:
    bool m_FCMLoaded;
    bool m_FCMActive;
    bool m_tweenActive;
    bool m_displayState;
    bool m_tweenFire;
    bool m_fireActive;
    bool m_tweenZenith;
    int m_newZenith;
    int m_currentZenith;
    UIReflow m_reflow;
};

#endif

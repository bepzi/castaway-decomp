#ifndef TARGET_GAME_UI_TARGETS_MODTARGET_H
#define TARGET_GAME_UI_TARGETS_MODTARGET_H

#include "target/game/ui/core/uibase.h"

class ERC;
struct structDrawCBparams;

class MODTarget : public UIObjectBase
{
public:
    enum eSidePanelIcon
    {
        eSidePanelIcon_None = 0,
        eSidePanelIcon_UpDownArrowsIdle = 1,
        eSidePanelIcon_UpArrow = 2,
        eSidePanelIcon_DownArrow = 3,
        eSidePanelIcon_LeftRightArrowsIdle = 4,
        eSidePanelIcon_LeftArrow = 5,
        eSidePanelIcon_RightArrow = 6,
        eSidePanelIcon_RelationshipSidePanel = 7,
        eSidePanelIcon_Motives = 8,
        eSidePanelIcon_WantsAndFears = 9
    };

public:
    virtual ~MODTarget();
    virtual void SetVariable(const char*, const char*);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    void SetPetMode(bool) {}
    MODTarget();
    int GetMeterDisplayValue();
    void SetMeterValue(float f, bool b);
    bool GetIsCloudy();
    int GetMoonDisplayValue();
    int GetTimeOfDayDisplayValue();
    void DrawMoodHeadCallback(ERC* prc, structDrawCBparams* params);
    void ShowMood();
    void HideMood();
    void UpdateMood();
    bool IsMoodActive();
    void SetWarning(int motiveIndex);
    int MapBarToCatalogRating(int bar);
    void RelationshipChangeOccured();
    void SetDpadIcons(MODTarget::eSidePanelIcon);
    void RestoreLastDPadVisualState();
    void SetTextButtonPressed(bool);

private:
    bool m_MODLoaded;
    bool m_MODActive;
    bool m_MODFLashLoaded;
    MODTarget::eSidePanelIcon m_dpadState;
    MODTarget::eSidePanelIcon m_dpadStateLast;
    int m_soundLockTimer;
    bool m_firstMoodUpdate;
    bool m_updateMoodOnce;
    int m_meterValue;
    int m_warningMotive;
    int m_lastWarningMotive;
};

#endif

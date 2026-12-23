#ifndef TARGET_GAME_UI_TARGETS_PLNTARGET_H
#define TARGET_GAME_UI_TARGETS_PLNTARGET_H

#include "common/base/core/e_vec2.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/targets/kfttarget.h"
#include "target/game/ui/core/uibase.h"

class KFTTarget;

enum ePLNLaunch
{
    ePLNLaunch_shelterPlans = 0,
    ePLNLaunch_clothingPlans = 1,
    ePLNLaunch_toolsPlans = 2,
    ePLNLaunch_wallPlans = 3,
    ePLNLaunch_doorPlans = 4,
    ePLNLaunch_windowPlans = 5,
    ePLNLaunch_roofPlans = 6,
    ePLNLaunch_seatingPlans = 7,
    ePLNLaunch_bedPlans = 8,
    ePLNLaunch_lightingPlans = 9,
    ePLNLaunch_surfacePlans = 10,
    ePLNLaunch_plumbingPlans = 11,
    ePLNLaunch_firepitPlans = 12,
    ePLNLaunch_leisurePlans = 13,
    ePLNLaunch_otherPlans = 14,

    ePLNLaunch_cardinal
};

class PLNTarget : public UIObjectBase
{
public:
    static const int kNumIcons = 15;
    static const int kNumSection0Icons = 10;
    static const int kNumSection1Icons = kNumIcons - kNumSection0Icons;
    static const size_t kReturnStringSize = 128;

    enum NotifyCompleted
    {
        kNotifyNone = 0,
        kNotifyAccepted = 1,
        kNotifyCancelled = 2
    };

public:
    virtual ~PLNTarget();
    virtual void SetVariable(const char* szVar, const char* zValue);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    PLNTarget();
    static bool FlashScreenReady();

    struct PLNIconData
    {
        int shaderId;
        const char* dbStringName;
        const char* interfaceShaderName;
        const char* interfaceUsableName;
        ePLNLaunch launch;
        KFTTarget::eKFTType kftType;
    };

    static const PLNIconData PLNIconDataTable[kNumIcons];
    static int PLNLastIndex;
    static KFTTarget::eKFTType m_object;

private:
    unsigned int m_filterId;
    int m_currentCell;
    KFTTarget* m_pKFTTarget;
    int m_notifyCompleted;
#if defined(EA_PLATFORM_REVOLUTION)
    InteractorModule::WiiMoteToGridInteractor m_WiiMoteToGridInteractor;
    InteractorModule::CursorMovementTracker m_CursorTracker;
    EVec2 m_CursorPoint;
#endif
};

#endif

#ifndef COMMON_ENGINE_MANAGER_E_CTRLMANAGER_H
#define COMMON_ENGINE_MANAGER_E_CTRLMANAGER_H

struct EBtnToCmdAssoc;
#include "common/engine/utility/e_ctrl.h"
#include "common/engine/utility/qtimer.h"
class EController;
class EDatasetManager;
class EEdithTreeSetMan;

struct _E_CtrlToPlayerAssoc
{ unsigned int controllerIndex; };

class EControllerManager
{
public:
#if defined(EA_PLATFORM_PS2)
    static const int kMaxControllers = 2;
#else
    static const int kMaxControllers = 4;
#endif

public:
    virtual ~EControllerManager() {}
    virtual void Update();
    virtual bool Init();
    virtual void Shutdown();
#if defined(EA_PLATFORM_REVOLUTION)
    virtual void ToggleDPD(bool) {}
    virtual bool IsDPDEnabled() { return false; }
#endif
    virtual void Flush();
    int GetControllerCount() { return kMaxControllers; }
    bool GetCmdDownAllCtrl(unsigned int nCommandId, unsigned int* pCtrlIdOut, unsigned int filterId)
    {
        return GetCmdResultAllCtrl(nCommandId, &EController::GetBtnDownMask, &EController::GetBtnDownMask, false,
                                   pCtrlIdOut, filterId);
    }
    bool GetCmdPressedAllCtrl(unsigned int nCommandId, unsigned int* pCtrlIdOut, unsigned int filterId)
    {
        return GetCmdResultAllCtrl(nCommandId, &EController::GetBtnPressedMask, &EController::GetBtnDownMask, false,
                                   pCtrlIdOut, filterId);
    }
    bool GetCmdPressedExclAllCtrl(unsigned int nCommandId, unsigned int* pCtrlIdOut, unsigned int filterId)
    {
        return GetCmdResultAllCtrl(nCommandId, &EController::GetBtnPressedMask, &EController::GetBtnDownMask, true,
                                   pCtrlIdOut, filterId);
    }
    EControllerManager();
    void MapPlayerToController(unsigned int);
    void SwapPlayerControls(unsigned int, unsigned int);
    void UnmapPlayer();
    bool GetPlayerMapped();
    EController* GetController(unsigned int index);
    int GetPlayerControllerIndex();
    EController* GetPlayerController();
    int FindActiveController();
    bool GetCmdResultAllCtrl(unsigned int nCommandId,
                             unsigned int (EController::*getmask1)(unsigned int),
                             unsigned int (EController::*getmask2)(unsigned int),
                             bool excl,
                             unsigned int* pCtrlIdOut,
                             unsigned int filterId);
    void MapControllerCommands(EBtnToCmdAssoc* pMap, int numCommands);

    static EController* _ctrlPads[kMaxControllers];
    static QTimer _ctrlLastActivetime[kMaxControllers];

protected:
    _E_CtrlToPlayerAssoc m_controllerToPlayer;
    bool m_bPlayerMapped;
};

extern EControllerManager* _pCtrlMan;

#endif

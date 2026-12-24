#ifndef COMMON_ENGINE_MANAGER_E_CTRLMANAGER_H
#define COMMON_ENGINE_MANAGER_E_CTRLMANAGER_H

#include "common/engine/utility/e_ctrl.h"
#include "common/engine/utility/qtimer.h"

struct EBtnToCmdAssoc;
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
    bool GetCmdDownExclAllCtrl(unsigned int nCommandId, unsigned int* pCtrlIdOut, unsigned int filterId)
    {
        return GetCmdResultAllCtrl(nCommandId, &EController::GetBtnDownMask, &EController::GetBtnDownMask, true,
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
    bool GetCmdReleasedAllCtrl(unsigned int nCommandId, unsigned int* pCtrlIdOut, unsigned int filterId)
    {
        return GetCmdResultAllCtrl(nCommandId, &EController::GetBtnReleasedMask, &EController::GetBtnUpMask, false,
                                   pCtrlIdOut, filterId);
    }
    bool GetCmdReleasedExclAllCtrl(unsigned int nCommandId, unsigned int* pCtrlIdOut, unsigned int filterId)
    {
        return GetCmdResultAllCtrl(nCommandId, &EController::GetBtnReleasedMask, &EController::GetBtnUpMask, true,
                                   pCtrlIdOut, filterId);
    }
    bool GetCmdUpAllCtrl(unsigned int nCommandId, unsigned int* pCtrlIdOut, unsigned int filterId)
    {
        return GetCmdResultAllCtrl(nCommandId, &EController::GetBtnUpMask, &EController::GetBtnUpMask, false,
                                   pCtrlIdOut, filterId);
    }
    bool GetCmdUpExclAllCtrl(unsigned int nCommandId, unsigned int* pCtrlIdOut, unsigned int filterId)
    {
        return GetCmdResultAllCtrl(nCommandId, &EController::GetBtnUpMask, &EController::GetBtnUpMask, true, pCtrlIdOut,
                                   filterId);
    }
    bool GetCmdRepeatAllCtrl(unsigned int nCommandId, unsigned int* pCtrlIdOut, unsigned int filterId)
    {
        return GetCmdResultAllCtrl(nCommandId, &EController::GetBtnRepeatMask, &EController::GetBtnDownMask, false,
                                   pCtrlIdOut, filterId);
    }
    bool GetCmdRepeatExclAllCtrl(unsigned int nCommandId, unsigned int* pCtrlIdOut, unsigned int filterId)
    {
        return GetCmdResultAllCtrl(nCommandId, &EController::GetBtnRepeatMask, &EController::GetBtnDownMask, true,
                                   pCtrlIdOut, filterId);
    }
    static unsigned int GetControllerMask(int index) { return 1 << index; }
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
    int FindCmdController(unsigned int nCommandId,
                          unsigned int (EController::*getmask1)(unsigned int),
                          unsigned int (EController::*getmask2)(unsigned int),
                          bool excl,
                          unsigned int filterId);
    void MapControllerCommands(EBtnToCmdAssoc* pMap, int numCommands);

    static EController* _ctrlPads[kMaxControllers];
#if defined(EA_PLATFORM_REVOLUTION)
    static QTimer _ctrlLastActivetime[kMaxControllers];
#endif

protected:
    _E_CtrlToPlayerAssoc m_controllerToPlayer;
    bool m_bPlayerMapped;
};

extern EControllerManager* _pCtrlMan;

extern int _lastCtrlUpdate;

#endif

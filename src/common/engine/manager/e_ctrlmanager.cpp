#include "common/engine/utility/e_ctrl.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/utility/qtimer.h"

int _lastCtrlUpdate = 0;
EController* EControllerManager::_ctrlPads[kMaxControllers];
#if defined(EA_PLATFORM_REVOLUTION)
QTimer EControllerManager::_ctrlLastActivetime[kMaxControllers];
#endif

EControllerManager::EControllerManager() : m_bPlayerMapped(false) {}

bool EControllerManager::Init()
{
    m_controllerToPlayer.controllerIndex = 0;
    m_bPlayerMapped = true;
    return true;
}

void EControllerManager::Update()
{
    for (int i = 0; i < kMaxControllers; i++)
    {
        _ctrlPads[i]->Update();
    }
}

void EControllerManager::Shutdown() {}

void EControllerManager::MapPlayerToController(unsigned int p0)
{
    m_controllerToPlayer.controllerIndex = p0;
    m_bPlayerMapped = true;
}

void EControllerManager::SwapPlayerControls(unsigned int, unsigned int) {}

void EControllerManager::UnmapPlayer() { m_bPlayerMapped = false; }

bool EControllerManager::GetPlayerMapped() { return m_bPlayerMapped; }

EController* EControllerManager::GetController(unsigned int index)
{
    EController* pController = NULL;
    if ((int)index < kMaxControllers)
    {
        pController = _ctrlPads[index];
    }
    return pController;
}

int EControllerManager::GetPlayerControllerIndex() { return m_controllerToPlayer.controllerIndex; }

EController* EControllerManager::GetPlayerController()
{
    int index = GetPlayerControllerIndex();
    if (index == -1)
    {
        return NULL;
    }
    return _ctrlPads[index];
}

int EControllerManager::FindActiveController()
{
    int ctrlIndex = -1;
    for (int i = 0; i < kMaxControllers; i++)
    {
        if (_ctrlPads[i]->IsInUse())
        {
            ctrlIndex = i;
            break;
        }
    }
    return ctrlIndex;
}

void EControllerManager::Flush()
{
    for (int i = 0; i < kMaxControllers; i++)
    {
        _ctrlPads[i]->Flush();
    }
}

bool EControllerManager::GetCmdResultAllCtrl(unsigned int nCommandId,
                                             unsigned int (EController::*getmask1)(unsigned int),
                                             unsigned int (EController::*getmask2)(unsigned int),
                                             bool excl,
                                             unsigned int* pCtrlIdOut,
                                             unsigned int filterId)
{
    bool bResult = false;
    for (int i = 0; i < kMaxControllers && !bResult; i++)
    {
        EController* pController = GetController(i);
        bResult = pController->GetCmdResult(nCommandId, (pController->*getmask1)(filterId),
                                            (pController->*getmask2)(filterId), excl);
        if (bResult && pCtrlIdOut)
        {
            *pCtrlIdOut = i;
        }
    }
    return bResult;
}

int EControllerManager::FindCmdController(unsigned int nCommandId,
                                          unsigned int (EController::*getmask1)(unsigned int),
                                          unsigned int (EController::*getmask2)(unsigned int),
                                          bool excl,
                                          unsigned int filterId)
{
    for (int i = 0; i < kMaxControllers; i++)
    {
        EController* pController = GetController(i);
        if (pController->GetCmdResult(nCommandId, (pController->*getmask1)(filterId),
                                      (pController->*getmask2)(filterId), excl))
        {
            return i;
        }
    }
    return -1;
}

void EControllerManager::MapControllerCommands(EBtnToCmdAssoc* pMap, int numCommands)
{
    _ctrlPads[0]->SetCommandMap(pMap, numCommands);
    m_bPlayerMapped = false;
}

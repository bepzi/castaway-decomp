#include "target/game/interactor/interactorinputmanager.h"
#include "common/base/core/e_debug.h"
#include "target/game/compact_map.h"
#include <EASTL/functional.h>
#include <EASTL/iterator.h>
#include <EASTL/utility.h>
#include "common/engine/utility/e_ctrl.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/base/core/e_vec2.h"
#include "interactor.h"
#include "target/game/global.h"
#include "common/base/e_standard_macros.h"

namespace InteractorModule
{
    const char* Debug_GetNameFromCommand(InteractorModule::InteractorInputManager::InteractorCommand cmd)
    {
        const char* psz;
        switch (cmd)
        {
            case InteractorInputManager::EICMD_INVALID:
                psz = "InteractorInputManager::EICMD_INVALID";
                break;
            case InteractorInputManager::EICMD_ACCEPT_1:
                psz = "InteractorInputManager::EICMD_ACCEPT_1";
                break;
            case InteractorInputManager::EICMD_ACCEPT_2:
                psz = "InteractorInputManager::EICMD_ACCEPT_2";
                break;
            case InteractorInputManager::EICMD_CANCEL:
                psz = "InteractorInputManager::EICMD_CANCEL";
                break;
            case InteractorInputManager::EICMD_CURSOR_ROTATE_CW:
                psz = "InteractorInputManager::EICMD_CURSOR_ROTATE_CW";
                break;
            case InteractorInputManager::EICMD_CURSOR_ROTATE_CCW:
                psz = "InteractorInputManager::EICMD_CURSOR_ROTATE_CCW";
                break;
            case InteractorInputManager::EICMD_CURSOR_TRANSLATE_X:
                psz = "InteractorInputManager::EICMD_CURSOR_TRANSLATE_X";
                break;
            case InteractorInputManager::EICMD_CURSOR_TRANSLATE_Y:
                psz = "InteractorInputManager::EICMD_CURSOR_TRANSLATE_Y";
                break;
            case InteractorInputManager::EICMD_CAMERA_ROTATE_CW:
                psz = "InteractorInputManager::EICMD_CAMERA_ROTATE_CW";
                break;
            case InteractorInputManager::EICMD_CAMERA_ROTATE_CCW:
                psz = "InteractorInputManager::EICMD_CAMERA_ROTATE_CCW";
                break;
            case InteractorInputManager::EICMD_CAMERA_TRANSLATE_X:
                psz = "InteractorInputManager::EICMD_CAMERA_TRANSLATE_X";
                break;
            case InteractorInputManager::EICMD_CAMERA_TRANSLATE_Y:
                psz = "InteractorInputManager::EICMD_CAMERA_TRANSLATE_Y";
                break;
#if defined(EA_PLATFORM_REVOLUTION)
            case InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_X:
                psz = "InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_X";
                break;
            case InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_Y:
                psz = "InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_Y";
                break;
#endif
            default:
                psz = "InteractorInputManager::unknown cmd";
                break;
        }
        return psz;
    }
} // namespace InteractorModule

InteractorModule::InteractorInputManager::InstanceData::InstanceData()
    : m_controllerFilterID(EController::kIgnoreFilters), m_pInteractor(NULL), m_initialControlLockoutCounter(0)
{
}

InteractorModule::InteractorInputManager::InstanceData::~InstanceData() { CloseSession(); }

void InteractorModule::InteractorInputManager::InstanceData::AddCommandMapping(
    InteractorModule::InteractorInputManager::InteractorCommand interactorCmd,
    ECTRL_CMD controllerCmd)
{ m_commandMapping.insert(eastl::make_pair(interactorCmd, eastl::make_pair(false, controllerCmd))); }

void InteractorModule::InteractorInputManager::InstanceData::AddCommandMapping(
    InteractorModule::InteractorInputManager::InteractorCommand interactorCmd,
    int nStick,
    int nAxis)
{ m_commandMapping.insert(eastl::make_pair(interactorCmd, eastl::make_pair(true, PackStickCommand(nStick, nAxis)))); }

bool InteractorModule::InteractorInputManager::InstanceData::OpenSession(int nPlayer,
                                                                         InteractorModule::Interactor* pInteractor,
                                                                         int nButtonMapping,
                                                                         const ButtonSemantic* buttonSems,
                                                                         int nStickMappings,
                                                                         const StickSemantic* stickSems,
                                                                         const char* szDebugFilterName,
                                                                         int priority)
{
    m_initialControlLockoutCounter = 0;
    m_pInteractor = pInteractor;

    EController* pCtrl = _pCtrlMan->GetPlayerController();
    m_controllerFilterID =
        pCtrl->AddFilter(0, szDebugFilterName ? szDebugFilterName : "InteractorInputManager(UNKNOWN)", priority);

    for (int n = 0; n < nButtonMapping; n++)
    {
        AddCommandMapping(buttonSems[n].eInteractorCmd, buttonSems[n].eCntrCmd);
        pCtrl->AddCmdToFilter(m_controllerFilterID, buttonSems[n].eCntrCmd);
    }
    E_ASSERT(m_commandMapping.size() == nButtonMapping);

    for (int n = 0; n < nStickMappings; n++)
    {
        AddCommandMapping(stickSems[n].eInteractorCmd, stickSems[n].nStick, stickSems[n].nAxis);
        // POTENTIAL RETAIL BUG: should be AddBtnToFilter
        pCtrl->AddCmdToFilter(m_controllerFilterID, stickSems[n].nStick == 0 ? E_BTN_LSTICK_MASK : E_BTN_RSTICK_MASK);
    }
    E_ASSERT(m_commandMapping.size() == nButtonMapping + nStickMappings);

    return true;
}

void InteractorModule::InteractorInputManager::InstanceData::CloseSession()
{
    if (m_controllerFilterID != (int)EController::kIgnoreFilters)
    {
        EController* pCtrl = _pCtrlMan->GetPlayerController();
        pCtrl->RemoveFilter(m_controllerFilterID);
        m_controllerFilterID = EController::kIgnoreFilters;
    }

    m_commandMapping.clear();
    m_pInteractor = NULL;
}

unsigned int InteractorModule::InteractorInputManager::InstanceData::GetControllerFilterId() const
{ return m_controllerFilterID; }

static const int kInitialLockoutFrames = 15;
static const float kStickDeadZone = 0.1f;

void InteractorModule::InteractorInputManager::InstanceData::Update(float delta)
{
    EController* pCtrl;
    eastl::pair<InteractorCommand, eastl::pair<bool, ECTRL_CMD> >* it;

    if (!m_pInteractor)
    {
        return;
    }
    if (m_initialControlLockoutCounter++ < kInitialLockoutFrames)
    {
        return;
    }

    pCtrl = _pCtrlMan->GetPlayerController();
    for (it = m_commandMapping.begin(); it != m_commandMapping.end(); it++)
    {
        ECTRL_CMD controllerCmd = it->second.second;
        InteractorCommand interactorCmd = it->first;

        if (it->second.first)
        {
            int nWhichStick;
            int nWhichAxis;
            UnpackStickCommand(controllerCmd, &nWhichStick, &nWhichAxis);

            float lastVal = pCtrl->GetLastStick(nWhichStick, nWhichAxis, m_controllerFilterID);
            float val = pCtrl->GetStick(nWhichStick, nWhichAxis, m_controllerFilterID);
            float delta = fabsf(lastVal - val);
            if (delta > kStickDeadZone)
            {
                if (fabsf(val) <= kStickDeadZone)
                {
                    m_pInteractor->OnCommandReleased(interactorCmd);
                }
                else if (fabsf(lastVal) > kStickDeadZone)
                {
                    m_pInteractor->OnCommandUpdate(interactorCmd, val);
                }
                else
                {
                    m_pInteractor->OnCommandPressed(interactorCmd, val);
                }
            }
            else if (fabsf(val) > kStickDeadZone)
            {
                m_pInteractor->OnCommandUpdate(interactorCmd, val);
            }
            else
            {
                m_pInteractor->OnCommandReleased(interactorCmd);
            }
        }
#if defined(EA_PLATFORM_REVOLUTION)
        else if (controllerCmd == ECTRL_CMD_CONTROLLER_CURSOR_X || controllerCmd == ECTRL_CMD_CONTROLLER_CURSOR_Y)
        {
            EVec2 controllerCursor;
            pCtrl->GetControllerCursorPosition(&controllerCursor);
            float val = controllerCmd == ECTRL_CMD_CONTROLLER_CURSOR_X ? controllerCursor.x : controllerCursor.y;
            m_pInteractor->OnCommandUpdate(interactorCmd, val);
        }
        else if (controllerCmd == ECTRL_CMD_VIEW_ACTION_TEXT)
        {
            static bool cButtonCmdUp = true;
            if (!cButtonCmdUp)
            {
                cButtonCmdUp = pCtrl->GetCmdUp(ECTRL_CMD_VIEW_ACTION_TEXT, m_controllerFilterID);
            }

            if (pCtrl->GetCmdPressed(controllerCmd, m_controllerFilterID) && cButtonCmdUp)
            {
                m_pInteractor->OnCommandPressed(interactorCmd, 1.0f);
                cButtonCmdUp = false;
            }
            else if (pCtrl->GetCmdReleased(controllerCmd, m_controllerFilterID))
            {
                m_pInteractor->OnCommandReleased(interactorCmd);
                cButtonCmdUp = true;
            }
        }
#endif
        else if (pCtrl->GetCmdPressed(controllerCmd, m_controllerFilterID))
        {
            m_pInteractor->OnCommandPressed(interactorCmd, 1.0f);
        }
        else if (pCtrl->GetCmdReleased(controllerCmd, m_controllerFilterID))
        {
            m_pInteractor->OnCommandReleased(interactorCmd);
        }
        else if (pCtrl->GetCmdRepeat(controllerCmd, m_controllerFilterID))
        {
            m_pInteractor->OnCommandRepeated(interactorCmd, 1.0f);
        }
    }

    if (!_globals.Cheats.m_debugSequenceLots &&
        (pCtrl->StickMoved(E_STICK_LEFT, kStickDeadZone, EController::kIgnoreFilters) ||
         pCtrl->StickMoved(E_STICK_RIGHT, kStickDeadZone, EController::kIgnoreFilters) ||
         pCtrl->GetBtnDownAny(E_BTN_ALL_MASK, EController::kIgnoreFilters)))
    {
        m_pInteractor->ResetIdleTime();
    }
    else
    {
        m_pInteractor->AddIdleTime(delta);
    }
}

InteractorModule::InteractorInputManager::InteractorInputManager(int nActivePlayers)
{
    m_pInstanceData = NULL;
    m_nActivePlayers = nActivePlayers;
    m_pInstanceData = new InstanceData[nActivePlayers];
}

InteractorModule::InteractorInputManager::~InteractorInputManager() { SAFE_DELETE_ARR(m_pInstanceData); }

void InteractorModule::InteractorInputManager::Update(float delta)
{
    for (int n = 0; n < m_nActivePlayers; n++)
    {
        m_pInstanceData[n].Update(delta);
    }
}

bool InteractorModule::InteractorInputManager::OpenSession(int nPlayer,
                                                           InteractorModule::Interactor* pInteractor,
                                                           int nButtonMapping,
                                                           const ButtonSemantic* buttonSems,
                                                           int nStickMappings,
                                                           const StickSemantic* stickSems,
                                                           const char* szDebugFilterName,
                                                           int priority)
{
    return m_pInstanceData[nPlayer].OpenSession(nPlayer, pInteractor, nButtonMapping, buttonSems, nStickMappings,
                                                stickSems, szDebugFilterName, priority);
}

void InteractorModule::InteractorInputManager::CloseSession(int nPlayer) { m_pInstanceData[nPlayer].CloseSession(); }

InteractorModule::InteractorInputManager::InstanceData* InteractorModule::InteractorInputManager::GetSessionData(
    int nPlayer)
{
    if (m_pInstanceData == NULL)
    {
        return NULL;
    }
    return &m_pInstanceData[nPlayer];
}

#include "common/engine/manager/e_resourceman.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/gamedata.h"
#include "target/game/global.h"
#include "common/engine/resource/e_rtexture.h"
#include "common/engine/utility/e_memorycard.h"
#include "target/game/interactor/interactormanager.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/ui/targets/acttarget.h"
#include <EASTL/list.h>
#include "target/game/ui/core/callback.hpp"
#include <EASTL/iterator.h>
#include "target/game/ui/core/uireflow.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/targets/castarget_tsc6_enums.h"
#include "target/game/simulator/core/interaction.h"
#include "target/game/simulator/core/person.h"
#include "target/game/ui/core/uiaudio.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "target/game/cas/ezodiac.h"
#include "target/game/simulator/core/motivecurvemap.h"

static const char* const AQU = "AQU";
static const char* const AQU_exists = "AQU_exists";
static const char* const AQU_show_callback = "AQU_show_callback";
static const char* const AQU_hide_callback = "AQU_hide_callback";
static const char* const AQU_item_tween0 = "AQU_item_tween0";
static const char* const AQU_item_tween1 = "AQU_item_tween1";
static const char* const AQU_item_tween2 = "AQU_item_tween2";
static const char* const AQU_item_tween3 = "AQU_item_tween3";
static const char* const AQU_item_tween4 = "AQU_item_tween4";
static const char* const AQU_item_tween5 = "AQU_item_tween5";
static const char* const AQU_item_tween6 = "AQU_item_tween6";
static const char* const AQU_item_tween7 = "AQU_item_tween7";
static const char* const AQU_item_tween8 = "AQU_item_tween8";
static const char* const AQU_item_tween9 = "AQU_item_tween9";
static const char* const AQU_item_tween10 = "AQU_item_tween10";
static const char* const AQU_item_tween11 = "AQU_item_tween11";
static const char* const AQU_item_tween12 = "AQU_item_tween12";
static const char* const AQU_item_tween13 = "AQU_item_tween13";
static const char* const AQU_item_tween14 = "AQU_item_tween14";
static const char* const AQU_item_tween15 = "AQU_item_tween15";
static const char* const AQU_item_tween16 = "AQU_item_tween16";
static const char* const AQU_item_tween17 = "AQU_item_tween17";
static const char* const AQU_frame0 = "AQU_frame0";
static const char* const AQU_frame1 = "AQU_frame1";
static const char* const AQU_frame2 = "AQU_frame2";
static const char* const AQU_frame3 = "AQU_frame3";
static const char* const AQU_frame4 = "AQU_frame4";
static const char* const AQU_frame5 = "AQU_frame5";
static const char* const AQU_frame6 = "AQU_frame6";
static const char* const AQU_frame7 = "AQU_frame7";
static const char* const AQU_frame8 = "AQU_frame8";
static const char* const AQU_frame9 = "AQU_frame9";
static const char* const AQU_frame10 = "AQU_frame10";
static const char* const AQU_frame11 = "AQU_frame11";
static const char* const AQU_frame12 = "AQU_frame12";
static const char* const AQU_frame13 = "AQU_frame13";
static const char* const AQU_frame14 = "AQU_frame14";
static const char* const AQU_frame15 = "AQU_frame15";
static const char* const AQU_frame16 = "AQU_frame16";
static const char* const AQU_frame17 = "AQU_frame17";
static const char* const AQU_shdr0 = "AQU_shdr0";
static const char* const AQU_shdr1 = "AQU_shdr1";
static const char* const AQU_shdr2 = "AQU_shdr2";
static const char* const AQU_shdr3 = "AQU_shdr3";
static const char* const AQU_shdr4 = "AQU_shdr4";
static const char* const AQU_shdr5 = "AQU_shdr5";
static const char* const AQU_shdr6 = "AQU_shdr6";
static const char* const AQU_shdr7 = "AQU_shdr7";
static const char* const AQU_shdr8 = "AQU_shdr8";
static const char* const AQU_shdr9 = "AQU_shdr9";
static const char* const AQU_shdr10 = "AQU_shdr10";
static const char* const AQU_shdr11 = "AQU_shdr11";
static const char* const AQU_shdr12 = "AQU_shdr12";
static const char* const AQU_shdr13 = "AQU_shdr13";
static const char* const AQU_shdr14 = "AQU_shdr14";
static const char* const AQU_shdr15 = "AQU_shdr15";
static const char* const AQU_shdr16 = "AQU_shdr16";
static const char* const AQU_shdr17 = "AQU_shdr17";
static const char* const AQU_item0 = "AQU_item0";
static const char* const AQU_item1 = "AQU_item1";
static const char* const AQU_item2 = "AQU_item2";
static const char* const AQU_item3 = "AQU_item3";
static const char* const AQU_item4 = "AQU_item4";
static const char* const AQU_item5 = "AQU_item5";
static const char* const AQU_item6 = "AQU_item6";
static const char* const AQU_item7 = "AQU_item7";
static const char* const AQU_item8 = "AQU_item8";
static const char* const AQU_item9 = "AQU_item9";
static const char* const AQU_item10 = "AQU_item10";
static const char* const AQU_item11 = "AQU_item11";
static const char* const AQU_item12 = "AQU_item12";
static const char* const AQU_item13 = "AQU_item13";
static const char* const AQU_item14 = "AQU_item14";
static const char* const AQU_item15 = "AQU_item15";
static const char* const AQU_item16 = "AQU_item16";
static const char* const AQU_item17 = "AQU_item17";

#define SET_ITEM_NAMES(INDEX)                              \
    m_items[INDEX].containerName = (char*)AQU_item##INDEX; \
    m_items[INDEX].shaderName = (char*)AQU_shdr##INDEX;    \
    m_items[INDEX].frameName = (char*)AQU_frame##INDEX;    \
    m_items[INDEX].callbackName = (char*)AQU_item_tween##INDEX

ACTTarget::ACTTarget()
    : m_ACTLoaded(false)
    , m_ACTActive(false)
    , m_tweenActive(false)
    , m_displayState(false)
    , m_head(NULL)
    , m_tail(NULL)
    , m_cancelModeEnabled(false)
    , m_selectedCancelModeItem(NULL)
    , m_previousCancelModeItem(NULL)
{
    UI_OBJECT_BASE_INIT(ACTTarget, "ACTTarget");
    InstallUpdate(UIUpdateTable::eHighPriority);

    InstallGetVariableCommand(AQU_exists);

    InstallSetVariableCommand(AQU_show_callback);
    InstallSetVariableCommand(AQU_hide_callback);
    InstallSetVariableCommand(AQU_item_tween0);
    InstallSetVariableCommand(AQU_item_tween1);
    InstallSetVariableCommand(AQU_item_tween2);
    InstallSetVariableCommand(AQU_item_tween3);
    InstallSetVariableCommand(AQU_item_tween4);
    InstallSetVariableCommand(AQU_item_tween5);
    InstallSetVariableCommand(AQU_item_tween6);
    InstallSetVariableCommand(AQU_item_tween7);
    InstallSetVariableCommand(AQU_item_tween8);
    InstallSetVariableCommand(AQU_item_tween9);
    InstallSetVariableCommand(AQU_item_tween10);
    InstallSetVariableCommand(AQU_item_tween11);
    InstallSetVariableCommand(AQU_item_tween12);
    InstallSetVariableCommand(AQU_item_tween13);
    InstallSetVariableCommand(AQU_item_tween14);
    InstallSetVariableCommand(AQU_item_tween15);
    InstallSetVariableCommand(AQU_item_tween16);
    InstallSetVariableCommand(AQU_item_tween17);

    Install2DObject(AQU_frame0, kShader_action_backdrop, 0);
    Install2DObject(AQU_frame1, kShader_action_backdrop, 0);
    Install2DObject(AQU_frame2, kShader_action_backdrop, 0);
    Install2DObject(AQU_frame3, kShader_action_backdrop, 0);
    Install2DObject(AQU_frame4, kShader_action_backdrop, 0);
    Install2DObject(AQU_frame5, kShader_action_backdrop, 0);
    Install2DObject(AQU_frame6, kShader_action_backdrop, 0);
    Install2DObject(AQU_frame7, kShader_action_backdrop, 0);
    Install2DObject(AQU_frame8, kShader_action_backdrop, 0);
    Install2DObject(AQU_frame9, kShader_action_backdrop, 0);
    Install2DObject(AQU_frame10, kShader_action_backdrop, 0);
    Install2DObject(AQU_frame11, kShader_action_backdrop, 0);
    Install2DObject(AQU_frame12, kShader_action_backdrop, 0);
    Install2DObject(AQU_frame13, kShader_action_backdrop, 0);
    Install2DObject(AQU_frame14, kShader_action_backdrop, 0);
    Install2DObject(AQU_frame15, kShader_action_backdrop, 0);
    Install2DObject(AQU_frame16, kShader_action_backdrop, 0);
    Install2DObject(AQU_frame17, kShader_action_backdrop, 0);

    Install2DObject(AQU_shdr0, kShader_empty, 0);
    Install2DObject(AQU_shdr1, kShader_empty, 0);
    Install2DObject(AQU_shdr2, kShader_empty, 0);
    Install2DObject(AQU_shdr3, kShader_empty, 0);
    Install2DObject(AQU_shdr4, kShader_empty, 0);
    Install2DObject(AQU_shdr5, kShader_empty, 0);
    Install2DObject(AQU_shdr6, kShader_empty, 0);
    Install2DObject(AQU_shdr7, kShader_empty, 0);
    Install2DObject(AQU_shdr8, kShader_empty, 0);
    Install2DObject(AQU_shdr9, kShader_empty, 0);
    Install2DObject(AQU_shdr10, kShader_empty, 0);
    Install2DObject(AQU_shdr11, kShader_empty, 0);
    Install2DObject(AQU_shdr12, kShader_empty, 0);
    Install2DObject(AQU_shdr13, kShader_empty, 0);
    Install2DObject(AQU_shdr14, kShader_empty, 0);
    Install2DObject(AQU_shdr15, kShader_empty, 0);
    Install2DObject(AQU_shdr16, kShader_empty, 0);
    Install2DObject(AQU_shdr17, kShader_empty, 0);

    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_ActionQueue);

    SET_ITEM_NAMES(0);
    SET_ITEM_NAMES(1);
    SET_ITEM_NAMES(2);
    SET_ITEM_NAMES(3);
    SET_ITEM_NAMES(4);
    SET_ITEM_NAMES(5);
    SET_ITEM_NAMES(6);
    SET_ITEM_NAMES(7);
    SET_ITEM_NAMES(8);
    SET_ITEM_NAMES(9);
    SET_ITEM_NAMES(10);
    SET_ITEM_NAMES(11);
    SET_ITEM_NAMES(12);
    SET_ITEM_NAMES(13);
    SET_ITEM_NAMES(14);
    SET_ITEM_NAMES(15);
    SET_ITEM_NAMES(16);
    SET_ITEM_NAMES(17);

    for (int i = 0; i < kNumPositions; i++)
    {
        m_pos[i].x = kItemSize / 2 + i * kItemSize;
        m_pos[i].y = kItemSize / 2;
    }

    for (int i = 0; i < kMaxItems; i++)
    {
        m_items[i].active = false;
        m_items[i].exiting = false;
        m_items[i].needsToExit = false;
        m_items[i].post = -1;
        m_items[i].x = 0;
        m_items[i].y = 0;
        m_items[i].tweenx = 0;
        m_items[i].tweeny = 0;
        m_items[i].tweenActive = false;
        m_items[i].next = NULL;
        m_items[i].prev = NULL;
    }
}

ACTTarget::~ACTTarget()
{
    while (m_list.size() != 0)
    {
        eastl::list<ACTTarget::iqRecord*, eastl::allocator>::iterator it = m_list.begin();
        iqRecord* iqRec = *it;
        m_list.erase(it);
        delete iqRec;
    }

    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_ActionQueue);
    UIObjectBaseClean();
}

void ACTTarget::SetVariable(const char* szCommand, const char*)
{
    if (strncmp("AQU_item_tween", szCommand, 14) == 0)
    {
        int item = 0;
        Sscanf(szCommand + 14, "%d", &item);
        if (item >= 0 && item < kMaxItems)
        {
            m_items[item].tweenActive = false;
            if (m_items[item].exiting)
            {
                m_items[item].active = false;
                m_items[item].exiting = false;
                m_items[item].needsToExit = false;
            }
        }
    }
    else if (strcmp(AQU_show_callback, szCommand) == 0)
    {
        m_tweenActive = false;
    }
    else if (strcmp(AQU_hide_callback, szCommand) == 0)
    {
        m_tweenActive = false;
        UIReflow reflow;
        reflow.ResetVisibility(AQU, false);
        m_ACTActive = false;
    }
}

char* ACTTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(kReturnStringSize);
    retStr[0] = 0;
    if (strcmp(AQU_exists, szVar) == 0)
    {
        m_ACTLoaded = true;
        strcpy(retStr, "loaded");
    }
    E_ASSERT(strlen(retStr) < kReturnStringSize);
    return retStr;
}

void ACTTarget::Update()
{
    if (!m_ACTLoaded)
    {
        return;
    }

    InteractorModule::InteractorManager* interactorManager = InteractorModule::InteractorManager::GetSingleton();
    bool interactorInitialized = interactorManager->IsInitialized();
    if (interactorInitialized)
    {
        if (!m_ACTActive)
        {
            ShowActionQueue();
        }
    }
    else
    {
        HideActionQueue();
    }

    if (m_displayState && _gd.m_pH2DTarget->ShouldH2DBeVisible() != true)
    {
        HideActionQueue();
    }

    if (!m_tweenActive)
    {
        if (m_displayState && !m_ACTActive)
        {
            UIReflow reflow;
            reflow.ResetVisibility(AQU, true);
            reflow.OpenTweenBlock(AQU, 275, 0, AQU_show_callback);
            reflow.Tween_X(0);
            reflow.Tween_Y(0);
            reflow.Tween_Alpha(255);
            reflow.SubmitTweenBlock();

            m_ACTActive = true;
            m_tweenActive = true;
        }
        else if (!m_displayState && m_ACTActive)
        {
            UIReflow reflow;
            reflow.OpenTweenBlock(AQU, 200, 0, AQU_hide_callback);
            reflow.Tween_X(0);
            reflow.Tween_Y(128);
            reflow.Tween_Alpha(0);
            reflow.SubmitTweenBlock();

            m_tweenActive = true;
        }
    }

    if (m_list.size() != 0)
    {
        ACTRecord* rec;
        do
        {
            eastl::list<ACTTarget::iqRecord*, eastl::allocator>::iterator it = m_list.begin();
            rec = GetRecord();
            if (rec)
            {
                iqRecord* iqRec = *it;
                m_list.erase(it);

                if (_globals._pSelectedSim == iqRec->person)
                {
                    PlaceItem(rec, iqRec->pAction, iqRec->actionID, iqRec->person, iqRec->strName, iqRec->shaderID,
                              iqRec->pShader, iqRec->insertGUID);
                }

                delete iqRec;
            }
        } while (m_list.size() != 0 && rec);
    }
}

void ACTTarget::ShowActionQueue() { m_displayState = true; }

void ACTTarget::HideActionQueue() { m_displayState = false; }

void ACTTarget::AddAction(const Interaction* pAction,
                          const BString2& strName,
                          unsigned int shaderID,
                          ERShader* pShader,
                          unsigned int insertGUID)
{
    if (!pAction->HasID())
    {
        return;
    }
    if (_globals._pSelectedSim != pAction->GetPerson())
    {
        return;
    }

    bool found = false;
    eastl::list<ACTTarget::iqRecord*, eastl::allocator>::iterator it = m_list.begin();
    while (it != m_list.end() && !found)
    {
        iqRecord* iqRec = *it;
        if (iqRec->actionID == pAction->GetID() && iqRec->person == pAction->GetPerson())
        {
            found = true;
        }
        it++;
    }
    if (found)
    {
        return;
    }

    for (ACTRecord* recLoop = m_head; recLoop != NULL; recLoop = recLoop->next)
    {
        if (recLoop->actionID == pAction->GetID())
        {
            return;
        }
    }

    iqRecord* pqRec =
        new iqRecord(pAction, pAction->GetID(), pAction->GetPerson(), strName, shaderID, pShader, insertGUID);
    m_list.push_back(pqRec);
    if (pShader)
    {
        pShader->AddRef();
    }
}

void ACTTarget::PlaceItem(ACTTarget::ACTRecord* rec,
                          const Interaction* pAction,
                          int actionID,
                          cXPerson* person,
                          const BString2& name,
                          unsigned int shaderID,
                          ERShader* pShader,
                          unsigned int insertGUID)
{
    rec->action = pAction;
    rec->actionID = actionID;
    rec->person = person;

    if (pShader)
    {
        Install2DObject(rec->shaderName, pShader, 0);
    }
    else
    {
        Install2DObject(rec->shaderName, shaderID, 0);
    }
    Install2DObject(rec->frameName, kShader_action_backdrop, 0);

    bool insertOccured = false;
    if (m_head == NULL)
    {
        m_head = rec;
        insertOccured = true;
        m_tail = rec;
        rec->next = NULL;
        rec->prev = NULL;
        DebugListValidation();
    }
    else if (insertGUID != 0)
    {
        ACTRecord* irec = m_head;
        do
        {
            if (irec->actionID == (int)insertGUID)
            {
                insertOccured = true;
                rec->prev = irec->prev;
                rec->next = irec;

                if (irec->prev)
                {
                    irec->prev->next = rec;
                }
                else
                {
                    m_head = rec;
                }
                irec->prev = rec;
                DebugListValidation();
            }
            irec = irec->next;
        } while (irec != NULL && !insertOccured);
    }

    if (!insertOccured)
    {
        m_tail->next = rec;
        rec->prev = m_tail;
        m_tail = rec;
        rec->next = NULL;
        DebugListValidation();
    }

    rec->active = true;
    rec->exiting = false;
    rec->needsToExit = false;
    rec->post = -1;
    ReOrderActionQueue();

    UIReflow reflow;
    reflow.OpenReflowBlock();
    reflow.Reflow_Id(rec->containerName);
    rec->tweenx = rec->x + 128;
    rec->tweeny = rec->y;
    reflow.Reflow_X(rec->tweenx);
    reflow.Reflow_Y(rec->tweeny);
    reflow.Reflow_Alpha(0);
    reflow.Reflow_Visibility(true);

    reflow.Reflow_Id(rec->frameName);
    reflow.Reflow_ColorOnlyOverride(0xffffff);
    reflow.SubmitReflowBlock();

    reflow.OpenTweenBlock(rec->containerName, 250, 0, rec->callbackName);
    reflow.Tween_X(rec->x);
    reflow.Tween_Y(rec->y);
    reflow.Tween_Alpha(255);
    reflow.SubmitTweenBlock();

    rec->tweenActive = true;
    rec->tweenx = rec->x;
    rec->tweeny = rec->y;
}

void ACTTarget::RemoveAction(const Interaction* pAction)
{
    if (m_list.size() != 0)
    {
        bool found = false;
        eastl::list<ACTTarget::iqRecord*, eastl::allocator>::iterator it = m_list.begin();
        do
        {
            iqRecord* iqRec = *it;
            if (iqRec->actionID == pAction->GetID() && iqRec->person == pAction->GetPerson())
            {
                found = true;
                m_list.erase(it);
                delete iqRec;
            }
            // POTENTIAL RETAIL BUG: increments erased iterator
        } while (++it != m_list.end() && !found);

        if (found)
        {
            return;
        }
    }

    bool done = false;
    ACTRecord* rec = m_head;
    if (rec == NULL)
    {
        return;
    }

    do
    {
        if (rec->actionID == pAction->GetID() && rec->person == pAction->GetPerson())
        {
            if (rec->prev == NULL)
            {
                m_head = rec->next;
                if (m_head)
                {
                    m_head->prev = NULL;
                }
                else
                {
                    m_tail = NULL;
                }
            }
            else
            {
                rec->prev->next = rec->next;
                if (rec->next)
                {
                    rec->next->prev = rec->prev;
                }
                if (rec == m_tail)
                {
                    m_tail = rec->prev;
                }
            }

            done = true;
            if (m_selectedCancelModeItem == rec)
            {
                if (m_selectedCancelModeItem->next)
                {
                    m_previousCancelModeItem = NULL;
                    m_selectedCancelModeItem = m_selectedCancelModeItem->next;
                    UpdateCancelModeWidgets();
                }
                else
                {
                    ExitCancelMode();
                }
            }

            DebugListValidation();

            rec->y = (int)m_pos[rec->post].y + 128;
            rec->needsToExit = true;
            if (rec->post == 0)
            {
                Install2DObject(rec->frameName, kShader_action_backdrop, 0);
            }

            ReOrderActionQueue();
        }
        else
        {
            rec = rec->next;
        }
    } while (!done && rec != NULL);
}

void ACTTarget::RemoveAllActions()
{
    for (int i = 0; i < kMaxItems; i++)
    {
        if (m_items[i].active)
        {
            m_items[i].action = GetInteractionFromID(m_items[i].actionID);
            if (m_items[i].action)
            {
                RemoveAction(m_items[i].action);
            }
        }
    }

    if (m_selectedCancelModeItem)
    {
        ExitCancelMode();
    }
}

bool ACTTarget::IsActionQueueAvailable() const { return true; }

ACTTarget::ACTRecord* ACTTarget::GetRecord()
{
    bool found = false;
    int i = 0;
    do
    {
        if (!m_items[i].active)
        {
            found = true;
        }
        else
        {
            i++;
        }
    } while ((i < kMaxItems) & !found);

    if (!found)
    {
        return NULL;
    }
    return &m_items[i];
}

void ACTTarget::ReOrderActionQueue()
{
    int pos = 0;
    for (ACTRecord* rec = m_head; rec; rec = rec->next)
    {
        if (rec->exiting || rec->needsToExit)
        {
            continue;
        }

        if (rec->post != pos)
        {
            if (pos == 0)
            {
                Install2DObject(rec->frameName, kShader_action_backdrop_first, 0);
            }
            else if (rec->post == 0)
            {
                Install2DObject(rec->frameName, kShader_action_backdrop, 0);
            }

            rec->post = pos;
            rec->x = m_pos[pos].x;
            rec->y = m_pos[pos].y;
        }

        pos++;
        if (pos >= kNumPositions)
        {
            pos = kNumPositions - 1;
        }
    }
}

void ACTTarget::DebugListValidation() const {}

const Interaction* ACTTarget::GetInteractionFromID(int id) const
{
    cXPerson* pPerson = _globals._pSelectedSim;
    int count = pPerson->CountActions(true);
    for (int i = 0; i < count; i++)
    {
        const Interaction* action = pPerson->GetIndAction(i, true);
        if (action->GetID() == id)
        {
            return action;
        }
    }
    return NULL;
}

void ACTTarget::EnterCancelMode()
{
    if (!m_head)
    {
        return;
    }

    m_cancelModeEnabled = true;
    m_previousCancelModeItem = NULL;
    m_selectedCancelModeItem = m_head;
    UpdateCancelModeWidgets();

    UIReflow reflow;
    reflow.ResetAlpha("AQU_SelectorIcon", 0);
    reflow.OpenTweenBlock("AQU_SelectorIcon", 250, 0, "NO_CALLBACK");
    reflow.Tween_Alpha(255);
    reflow.SubmitTweenBlock();

    UIAUDIO::Instance()->PlaySound(kSample_ui_select);
}

void ACTTarget::CancelCurrentObject()
{
    if (!m_selectedCancelModeItem)
    {
        return;
    }
    if (m_selectedCancelModeItem->exiting)
    {
        return;
    }
    if (m_selectedCancelModeItem->needsToExit)
    {
        return;
    }

    m_selectedCancelModeItem->action = GetInteractionFromID(m_selectedCancelModeItem->actionID);
    if (!m_selectedCancelModeItem->action)
    {
        return;
    }

    ACTRecord* rec;
    cXPerson* pPerson = m_selectedCancelModeItem->action->GetPerson();
    if (!m_selectedCancelModeItem->action->GetCancelled())
    {
        rec = m_selectedCancelModeItem;
        pPerson->RemoveAction(rec->actionID);
        UIAUDIO::Instance()->PlaySound(kSample_ui_select);

        if (!m_cancelModeEnabled)
        {
            return;
        }

        if (rec && rec->next && rec->next->nth < kNumPositions)
        {
            m_previousCancelModeItem = NULL;
            m_selectedCancelModeItem = rec->next;
            UpdateCancelModeWidgets();
        }
        else if (rec && rec->prev)
        {
            m_previousCancelModeItem = NULL;
            m_selectedCancelModeItem = rec->prev;
            UpdateCancelModeWidgets();
        }
        else
        {
            ExitCancelMode();
        }
    }
    else
    {
        UIAUDIO::Instance()->PlaySound(kSample_ui_cancel);
    }
}

void ACTTarget::UpdateCancelModeWidgets()
{
    if (!m_selectedCancelModeItem && !m_previousCancelModeItem)
    {
        return;
    }

    UIReflow reflow;
    if (m_selectedCancelModeItem)
    {
        reflow.OpenReflowBlock();
        reflow.Reflow_Id("AQU_SelectorIcon");
        reflow.Reflow_Visibility(true);
        reflow.Reflow_X(m_selectedCancelModeItem->x - 18);
        reflow.Reflow_Y(m_selectedCancelModeItem->y - 46);
        reflow.SubmitReflowBlock();

        Install2DObject(m_selectedCancelModeItem->frameName, kShader_action_backdrop_delete, 0);
    }
    if (m_previousCancelModeItem)
    {
        Install2DObject(m_previousCancelModeItem->frameName, kShader_action_backdrop, 0);
    }
}

void ACTTarget::ExitCancelMode()
{
    m_cancelModeEnabled = false;
    m_previousCancelModeItem = m_selectedCancelModeItem;
    m_selectedCancelModeItem = NULL;
    UpdateCancelModeWidgets();

    UIReflow reflow;
    reflow.ResetVisibility("AQU_SelectorIcon", false);
    _gd.m_pH2DTarget->ACTCancelModeExited();
}

void ACTTarget::MoveCancelModeSelection(bool next)
{
    if (!m_cancelModeEnabled || !m_selectedCancelModeItem)
    {
        return;
    }

    ACTRecord* rec = next ? m_selectedCancelModeItem->next : m_selectedCancelModeItem->prev;
    if (rec && rec->nth < kNumPositions)
    {
        m_previousCancelModeItem = m_selectedCancelModeItem;
        m_selectedCancelModeItem = rec;
        UpdateCancelModeWidgets();
    }
}

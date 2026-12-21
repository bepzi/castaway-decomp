#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/ui/targets/acttarget.h"
#include <EASTL/list.h>
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/core/callback.hpp"
#include <EASTL/iterator.h>
#include "target/game/global.h"
#include "target/game/gamedata.h"
#include "target/game/interactor/interactormanager.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/ui/core/uireflow.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/targets/castarget_tsc6_enums.h"
#include "target/game/simulator/core/interaction.h"
#include "target/game/simulator/core/person.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/aptstring.h"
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

ACTTarget::ACTTarget()
{
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &ACTTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &ACTTarget::SetVariable);
    m_getlocFtor =
        makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &UIObjectBase::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &ACTTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);
    m_className = "ACTTarget";
    UIObjectBaseInit();
    for (int i = 0; i < kNumPositions; i++)
    {
        m_pos[i].x = (float)i;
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
    char* retStr = (char*)SimsAptMalloc(0x20);
    retStr[0] = 0;
    if (strcmp(AQU_exists, szVar) == 0)
    {
        m_ACTLoaded = true;
        strcpy(retStr, "loaded");
    }
    strlen(retStr);
    return retStr;
}

void ACTTarget::Update()
{
    if (m_ACTLoaded)
    {
        if (InteractorModule::InteractorManager::GetSingleton()->IsInitialized())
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
        if (m_displayState)
        {
            if (_gd.m_pH2DTarget->ShouldH2DBeVisible() != true)
            {
                HideActionQueue();
            }
        }
        if (!m_tweenActive)
        {
            if (m_displayState && !m_ACTActive)
            {
                UIReflow reflow;
                const char* id = AQU;
                reflow.ResetVisibility(id, true);
                reflow.OpenTweenBlock(id, 0x113, 0, AQU_show_callback);
                reflow.Tween_X(0);
                reflow.Tween_Y(0);
                reflow.Tween_Alpha(0xff);
                reflow.SubmitTweenBlock();
                m_ACTActive = true;
                m_tweenActive = true;
            }
            else if (!m_displayState && m_ACTActive)
            {
                UIReflow reflow;
                reflow.OpenTweenBlock(AQU, 200, 0, AQU_hide_callback);
                reflow.Tween_X(0);
                reflow.Tween_Y(0x80);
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
}

void ACTTarget::ShowActionQueue() { m_displayState = true; }

void ACTTarget::HideActionQueue() { m_displayState = false; }

void ACTTarget::AddAction(const Interaction* pAction,
                          const BString2& strName,
                          unsigned int shaderID,
                          ERShader* pShader,
                          unsigned int insertGUID)
{
    if (pAction->HasID())
    {
        if (_globals._pSelectedSim == pAction->GetPerson())
        {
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
            if (!found)
            {
                ACTRecord* recLoop = m_head;
                while (recLoop != NULL)
                {
                    if (recLoop->actionID == pAction->GetID())
                    {
                        return;
                    }
                    recLoop = recLoop->next;
                }
                iqRecord* pqRec = new iqRecord(pAction, pAction->GetID(), pAction->GetPerson(), strName, shaderID,
                                               pShader, insertGUID);
                m_list.push_back(pqRec);
                if (pShader)
                {
                    pShader->AddRef();
                }
            }
        }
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
    ACTRecord* irec = m_head;
    if (irec == NULL)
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
    rec->tweenx = rec->x + 0x80;
    rec->tweeny = rec->y;
    reflow.Reflow_X(rec->tweenx);
    reflow.Reflow_Y(rec->tweeny);
    reflow.Reflow_Alpha(0);
    reflow.Reflow_Visibility(true);
    reflow.Reflow_Id(rec->frameName);
    reflow.Reflow_ColorOnlyOverride(0xffffff);
    reflow.SubmitReflowBlock();
    reflow.OpenTweenBlock(rec->containerName, 0xfa, 0, rec->callbackName);
    reflow.Tween_X(rec->x);
    reflow.Tween_Y(rec->y);
    reflow.Tween_Alpha(0xff);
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
        } while (++it != m_list.end() && !found);
        if (found)
        {
            return;
        }
    }
    bool done = false;
    ACTRecord* rec = m_head;
    if (rec != NULL)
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
                rec->y = (int)m_pos[rec->post].y + 0x80;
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
    } while ((i < 18) & !found);
    if (found)
    {
        return &m_items[i];
    }
    return NULL;
}

void ACTTarget::ReOrderActionQueue()
{
    int pos = 0;
    ACTRecord* rec = m_head;
    while (rec)
    {
        if (!rec->exiting && !rec->needsToExit)
        {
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
        rec = rec->next;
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
        if (id == action->GetID())
        {
            return action;
        }
    }
    return NULL;
}

void ACTTarget::CancelCurrentObject()
{
    if (m_selectedCancelModeItem)
    {
        if (!m_selectedCancelModeItem->exiting && !m_selectedCancelModeItem->needsToExit)
        {
            m_selectedCancelModeItem->action = GetInteractionFromID(m_selectedCancelModeItem->actionID);
            if (m_selectedCancelModeItem->action)
            {
                ACTRecord* rec;
                cXPerson* pPerson = m_selectedCancelModeItem->action->GetPerson();
                if (!m_selectedCancelModeItem->action->GetCancelled())
                {
                    rec = m_selectedCancelModeItem;
                    pPerson->RemoveAction(rec->actionID);
                    UIAUDIO::Instance()->PlaySound(kSample_ui_select);
                    if (m_cancelModeEnabled)
                    {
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
                }
                else
                {
                    UIAUDIO::Instance()->PlaySound(kSample_ui_cancel);
                }
            }
        }
    }
}

void ACTTarget::UpdateCancelModeWidgets()
{
    if (m_selectedCancelModeItem || m_previousCancelModeItem)
    {
        UIReflow reflow;
        if (m_selectedCancelModeItem)
        {
            reflow.OpenReflowBlock();
            reflow.Reflow_Id("AQU_SelectorIcon");
            reflow.Reflow_Visibility(true);
            reflow.Reflow_X(m_selectedCancelModeItem->x - 0x12);
            reflow.Reflow_Y(m_selectedCancelModeItem->y - 0x2e);
            reflow.SubmitReflowBlock();

            Install2DObject(m_selectedCancelModeItem->frameName, kShader_action_backdrop_delete, 0);
        }
        if (m_previousCancelModeItem)
        {
            Install2DObject(m_previousCancelModeItem->frameName, kShader_action_backdrop, 0);
        }
    }
}

const char* ACTTarget::GetCancelModeCallback() { return "NO_CALLBACK"; }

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

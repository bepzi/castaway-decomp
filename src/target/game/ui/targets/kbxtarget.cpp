#include "target/game/ui/targets/kbxtarget.h"
#include "target/game/ui/targets/k2ytarget.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/helpdialog.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/utility/bstring2.h"
#include "target/game/simulator/core/person.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/ui/core/uiambient.h"
#include "common/base/core/wcharutil.h"
#include "target/game/simulator/core/object.h"
#include <string.h>
#include "target/game/aptauxpceorgl.h"
#include "common/base/core/e_locstring.h"
#include "common/base/e_standard_macros.h"

Neighbor* KBXTarget::m_spNeighbor;
static const char* const KBXTargetName = "KBXTarget";

KBXTarget::KBXTarget()
{
    m_ControllerFilterID0 = 0;
    m_bInitialized = false;
    m_pK2YTarget = NULL;
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &KBXTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &KBXTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &KBXTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &KBXTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);
    m_className = KBXTargetName;
    UIObjectBaseInit();
    InstallSetVariableCommand("K2Y_done");
    m_ControllerFilterID0 = pushAptButtonFilterALL(KBXTargetName);
    InstallUpdate(UIUpdateTable::eHighPriority);
    CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "KBXTarget::KBXTarget");
    m_pK2YTarget = new K2YTarget();
    LaunchKeyboard();
}

KBXTarget::~KBXTarget()
{
    UIObjectBaseClean();
    popAptButtonFilter(m_ControllerFilterID0);
    SAFE_DELETE(m_pK2YTarget);
    CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "KBXTarget::~KBXTarget");
    m_spNeighbor = NULL;
}

void KBXTarget::SetVariable(const char* zCommand, const char* zValue)
{
    if (varcmp("K2Y_done", zCommand))
    {
        DestroyKeyboard();
        if (varcmp("next", zValue))
        {
            if (m_spNeighbor)
            {
                m_spNeighbor->GetSelector()->SetUserName(BString2(m_InputBufferFirstName));
                m_spNeighbor->GetSelector()->SetUserLastName(BString2((const unsigned short*)L""));
            }
            EndDialog(true);
        }
        else
        {
            EndDialog(false);
        }
    }
}

char* KBXTarget::GetVariable(const char*)
{
    char* pResultString = (char*)SimsAptMalloc(0x80);
    memset(pResultString, 0, 0x80);
    strlen(pResultString);
    return pResultString;
}

unsigned short* KBXTarget::GetLocalizable(const char*)
{
    unsigned short widestring[4096] = { 0 };
    return NULL;
}

void KBXTarget::Update() { UIAMBIENT::Instance()->UpdateAmbientSounds(); }

void KBXTarget::SetNeighborToBeNamed(Neighbor* n) { m_spNeighbor = n; }

void KBXTarget::EndDialog(bool b)
{
    cXObject::SetOverrideDialogReturnCode((TreeReturnCode)(b != 0));
    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
}

void KBXTarget::TryQuit()
{
    m_UIDialog.m_cbFtor = makeFunctor((CBFunctor1<int>*)NULL, *this, &KBXTarget::TryQuit_DialogSelectionCallback);
    m_UIDialog.m_cbFtorZeroInputs = makeFunctor((CBFunctor0*)NULL, m_UIDialog, &UIDialog::ZeroInputCallback);
    m_UIDialog.m_cbFtorDialogClosed = makeFunctor((CBFunctor0*)NULL, m_UIDialog, &UIDialog::DialogClosedCallback);
    m_UIDialog.body = _globals.GetNewUIString("cas_confirm_cancel", NULL);
    m_UIDialog.SpawnDialog();
}

void KBXTarget::TryQuit_DialogSelectionCallback(int sel)
{
    if (sel == UIDialog::kSelection1)
    {
        LaunchKeyboard();
    }
    else
    {
        EndDialog(false);
    }
}

void KBXTarget::DestroyKeyboard() {}

void KBXTarget::LaunchKeyboard()
{
    if (m_pK2YTarget)
    {
        K2YTarget::KeyboardWorkOrder KeyboardWorkorder[1];
        KeyboardWorkorder[0].m_TitleLookup = "enter_chimp_name";
        if (ewcscmp(m_spNeighbor->GetSelector()->GetUserName().c_str(),
                    _globals.GetNewUIString("default_player1_first_name", NULL)) == 0)
        {
            if (m_spNeighbor->GetPerson()->IsMale())
            {
                KeyboardWorkorder[0].m_DefaultText = _globals.GetNewUIString("default_pet_name_male", NULL);
            }
            else
            {
                KeyboardWorkorder[0].m_DefaultText = _globals.GetNewUIString("default_pet_name_female", NULL);
            }
        }
        else
        {
            KeyboardWorkorder[0].m_DefaultText = m_spNeighbor->GetSelector()->GetUserName().c_str();
        }
        KeyboardWorkorder[0].m_DestinationString = m_InputBufferFirstName;
        m_pK2YTarget->StartUp(KeyboardWorkorder, 1, K2YTarget::K2Y_PET_NAME);
        m_pK2YTarget->SetRouterCompletionString("K2Y_done");
    }
}

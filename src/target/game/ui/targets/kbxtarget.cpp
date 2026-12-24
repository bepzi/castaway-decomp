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

Neighbor* KBXTarget::m_spNeighbor = NULL;
static const char* const KBXTargetName = "KBXTarget";

KBXTarget::KBXTarget()
{
    m_ControllerFilterID0 = 0;
    m_bInitialized = false;
    m_pK2YTarget = NULL;

    UI_OBJECT_BASE_INIT(KBXTarget, KBXTargetName);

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
    if (!varcmp("K2Y_done", zCommand))
    {
        return;
    }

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

char* KBXTarget::GetVariable(const char*)
{
    char* pResultString = (char*)SimsAptMalloc(kReturnStringSize);
    memset(pResultString, 0, 128);
    E_ASSERT(strlen(pResultString) < kReturnStringSize);
    return pResultString;
}

unsigned short* KBXTarget::GetLocalizable(const char*)
{
    unsigned short widestring[kLocalizableStringSize] = { 0 };
    return NULL;
}

void KBXTarget::Update() { UIAMBIENT::Instance()->UpdateAmbientSounds(); }

void KBXTarget::SetNeighborToBeNamed(Neighbor* n) { m_spNeighbor = n; }

void KBXTarget::EndDialog(bool b)
{
    cXObject::SetOverrideDialogReturnCode(b ? kTrueComplete : kFalseComplete);
    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
}

void KBXTarget::TryQuit()
{
#if !defined(EA_PLATFORM_REVOLUTION)
    m_UIDialog.title = _globals.GetNewUIString("store_pet_purveyor", NULL);
#endif
    m_UIDialog.body = _globals.GetNewUIString("cas_confirm_cancel", NULL);
    m_UIDialog.number_of_selections = 2;
    m_UIDialog.selection0 = _globals.GetNewUIString("yes", NULL);
    m_UIDialog.selection1 = _globals.GetNewUIString("no", NULL);
    m_UIDialog.preselected = UIDialog::kSelection0;
    m_UIDialog.m_cbFtor = makeFunctor((CBFunctor1<int>*)NULL, *this, &KBXTarget::TryQuit_DialogSelectionCallback);
    m_UIDialog.m_cbFtorZeroInputs = makeFunctor((CBFunctor0*)NULL, m_UIDialog, &UIDialog::ZeroInputCallback);
    m_UIDialog.m_cbFtorDialogClosed = makeFunctor((CBFunctor0*)NULL, m_UIDialog, &UIDialog::DialogClosedCallback);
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

static const int kNumPetNameWorkOrders = 1;

void KBXTarget::LaunchKeyboard()
{
    if (!m_pK2YTarget)
    {
        return;
    }

    K2YTarget::KeyboardWorkOrder KeyboardWorkorder[kNumPetNameWorkOrders];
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
    m_pK2YTarget->StartUp(KeyboardWorkorder, kNumPetNameWorkOrders, K2YTarget::K2Y_PET_NAME);
    m_pK2YTarget->SetRouterCompletionString("K2Y_done");
}

void KBXTarget::SetLastName(const unsigned short* lastName) { ewcscpy(m_InputBufferLastName, lastName); }

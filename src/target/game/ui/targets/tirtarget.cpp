#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/targets/tirtarget.h"
#include "target/game/aptviewer.h"
#include <string.h>

static const char* const TIR_exists = "TIR_exists";
static const char* const TIR_TransInDone = "TIR_TransInDone";
static const char* const TIR_TransOutDone = "TIR_TransOutDone";
static const char* const TIR_Loaded = "TIR_Loaded";
static const char* const TIR_TransInProgress = "TIR_TransInProgress";

TIRTarget::TIRTarget()
    : m_transInDone(false), m_transOutDone(false), m_transInProgress(false), m_isLoaded(false), m_transPending(false)
{
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &TIRTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &TIRTarget::SetVariable);
    m_getlocFtor =
        makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &UIObjectBase::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &UIObjectBase::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);
    m_className = "TIRTarget";
    UIObjectBaseInit();

    InstallGetVariableCommand(TIR_exists);
    InstallSetVariableCommand(TIR_TransInDone);
    InstallSetVariableCommand(TIR_TransOutDone);
    InstallSetVariableCommand(TIR_Loaded);
    InstallSetVariableCommand(TIR_TransInProgress);

    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_TIR);
}

TIRTarget::~TIRTarget()
{
    UIScreenManager* pUISM = _globals.m_pUIScreenManager;
    if (pUISM->IsScreenManaged(UIScreenID_TIR) && !pUISM->IsUIScreenMarkedForUnloading(UIScreenID_TIR))
    {
        pUISM->UnloadUIScreen(UIScreenID_TIR);
    }
    UIObjectBaseClean();
}

bool TIRTarget::IsLoaded() { return m_isLoaded; }

void TIRTarget::SetVariable(const char* szCommand, const char*)
{
    if (varcmp(TIR_TransInDone, szCommand))
    {
        m_transInDone = true;
        m_transInProgress = false;
        m_transPending = false;
    }
    else if (varcmp(TIR_TransOutDone, szCommand))
    {
        m_transOutDone = true;
        m_transInProgress = false;
        m_transPending = false;
    }
    else if (varcmp(TIR_TransInProgress, szCommand))
    {
        m_transInProgress = true;
    }
    else if (varcmp(TIR_Loaded, szCommand))
    {
        m_isLoaded = true;
    }
}

char* TIRTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(32);
    retStr[0] = 0;
    if (varcmp(TIR_exists, szVar))
    {
        strcpy(retStr, "loaded");
    }
    strlen(retStr);
    return retStr;
}

void TIRTarget::TransitionIn()
{
    if (m_transPending)
    {
        return;
    }

    _globals._pAptViewer->NewCallFunction("tirTransitionIn", NULL, NULL, 0);
    m_transInDone = false;
    m_transPending = true;
}

void TIRTarget::TransitionOut()
{
    if (m_transPending)
    {
        return;
    }

    _globals._pAptViewer->NewCallFunction("tirTransitionOut", NULL, NULL, 0);
    m_transOutDone = false;
    m_transPending = true;
}

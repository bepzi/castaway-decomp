#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/targets/celtarget.h"

static const char* const CEL_exists = "CEL_exists";

CELTarget::CELTarget() : m_IsLoaded(false)
{
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &CELTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &CELTarget::SetVariable);
    m_getlocFtor =
        makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &UIObjectBase::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &UIObjectBase::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);
    m_className = "CELTarget";
    UIObjectBaseInit();
    InstallGetVariableCommand(CEL_exists);
    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_CEL);
}

CELTarget::~CELTarget()
{
    UIScreenManager* pUISM = _globals.m_pUIScreenManager;
    if (pUISM->IsScreenManaged(UIScreenID_CEL) && !pUISM->IsUIScreenMarkedForUnloading(UIScreenID_CEL))
    {
        pUISM->UnloadUIScreen(UIScreenID_CEL);
    }
    UIObjectBaseClean();
}

void CELTarget::SetVariable(const char*, const char*) {}

char* CELTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(32);
    *retStr = 0;
    if (UIObjectBase::varcmp(CEL_exists, szVar))
    {
        strcpy(retStr, "loaded");
        m_IsLoaded = true;
    }
    strlen(retStr);
    return retStr;
}

bool CELTarget::IsLoaded() { return m_IsLoaded; }

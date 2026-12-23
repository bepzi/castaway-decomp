#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/targets/celtarget.h"

static const char* const CEL_exists = "CEL_exists";

CELTarget::CELTarget() : m_IsLoaded(false)
{
    UI_OBJECT_BASE_INIT(CELTarget, "CELTarget");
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
    char* retStr = (char*)SimsAptMalloc(kReturnStringSize);
    *retStr = 0;
    if (UIObjectBase::varcmp(CEL_exists, szVar))
    {
        strcpy(retStr, "loaded");
        m_IsLoaded = true;
    }
    E_ASSERT(strlen(retStr) < kReturnStringSize);
    return retStr;
}

bool CELTarget::IsLoaded() { return m_IsLoaded; }

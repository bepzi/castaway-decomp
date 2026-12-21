#include "target/game/ui/core/uirouter.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/aptviewer.h"
#include "target/game/global.h"
#include "target/game/ui/core/uicore.h"
#include <string.h>

UIRouter::UIRouter()
{
    m_pGVCTable = GetVariableCommandTable::Instance();
    m_pSVCTable = SetVariableCommandTable::Instance();
    _globals._pAptViewer->NewSetMessageHandler(this);
}

UIRouter::~UIRouter() { _globals._pAptViewer->NewRemoveMessageHandler(this); }

char* UIRouter::GetVariable(const char* szVar)
{
    char useString[64];

    int len = strlen(szVar);
    if (len == 0)
    {
        return NULL;
    }
    len = (len < 64) ? len : 63;
    strncpy(useString, szVar, len + 1);
    if (len == 63)
    {
        useString[63] = 0;
    }
    if (strncmp("qd:", szVar, 3) == 0)
    {
        strcpy(useString, "qd:");
    }
    else if (strncmp("uidb:", szVar, 5) == 0)
    {
        strcpy(useString, "uidb:");
    }
    return m_pGVCTable->ExecuteCommand(useString, szVar);
}

void UIRouter::SetVariable(const char* szCommand, const char* szParams)
{
    char useString[64];

    int len = strlen(szCommand);
    if (len == 0)
    {
        return;
    }
    len = (len < 64) ? len : 63;
    strncpy(useString, szCommand, len + 1);
    if (len == 63)
    {
        useString[63] = 0;
    }
    if (strncmp("uidb:", szCommand, 4) == 0)
    {
        strcpy(useString, "uidb:");
    }
    else if (strncmp("audio:", szCommand, 6) == 0)
    {
        strcpy(useString, "audio:");
    }
    m_pSVCTable->ExecuteCommand(useString, szCommand, szParams);
}

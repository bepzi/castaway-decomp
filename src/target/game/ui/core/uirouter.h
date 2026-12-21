#ifndef TARGET_GAME_UI_CORE_UIROUTER_H
#define TARGET_GAME_UI_CORE_UIROUTER_H

#include "target/game/ui/core/uibase.h"
#include "target/game/aptviewer.h"
#include "target/game/global.h"

class GetVariableCommandTable;
class SetVariableCommandTable;

class UIRouter : public UIObjectBase
{
public:
    virtual ~UIRouter();
    virtual void SetVariable(const char* szCommand, const char* szParams);
    virtual char* GetVariable(const char* szVar);
    UIRouter();

    GetVariableCommandTable* m_pGVCTable;
    SetVariableCommandTable* m_pSVCTable;
};

#endif

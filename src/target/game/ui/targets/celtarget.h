#ifndef TARGET_GAME_UI_TARGETS_CELTARGET_H
#define TARGET_GAME_UI_TARGETS_CELTARGET_H

#include "target/game/ui/core/uibase.h"

class CELTarget : public UIObjectBase
{
public:
    virtual ~CELTarget();
    virtual void SetVariable(const char*, const char*);
    virtual char* GetVariable(const char* szVar);
    CELTarget();
    bool IsLoaded();

private:
    bool m_IsLoaded;
};

#endif

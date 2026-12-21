#ifndef TARGET_GAME_UI_CORE_UIQD_H
#define TARGET_GAME_UI_CORE_UIQD_H

#include "target/game/ui/core/uibase.h"

class UIQDTarget : public UIObjectBase
{
public:
    static void MakeString(const char* p);
    static void AppendRectTags(char* pChar);
    virtual ~UIQDTarget();
    virtual char* GetVariable(const char* szVar);
    UIQDTarget();
    static unsigned short* GetQuickdataText(const char* szVar);
    static bool UIQDSubstitutionStrings(unsigned short* szString);
};

#endif

#ifndef TARGET_GAME_UI_CORE_UIQD_H
#define TARGET_GAME_UI_CORE_UIQD_H

#include "target/game/ui/core/uibase.h"

class UIQDTarget : public UIObjectBase
{
public:
    static const int kTableNameSize = 128;
    static const int kUnknownPartSize = 128;
    static const int kRowNameSize = 128;
    static const int kMinVariableLength = 7;

    enum NamePart
    {
        kNamePartTable = 1,
        kNamePartUnknown2 = 2,
        kNamePartRow = 3
    };

public:
    virtual ~UIQDTarget();
    virtual char* GetVariable(const char* szVar);
    UIQDTarget();
    static unsigned short* GetQuickdataText(const char* szVar);
    static bool UIQDSubstitutionStrings(unsigned short* szString);
    static bool UIQDReplaceTag(unsigned short* szString,
                               const unsigned short* szTag,
                               const unsigned short* szReplacement);
};

#endif

#ifndef TARGET_GAME_UI_CORE_UIDB_H
#define TARGET_GAME_UI_CORE_UIDB_H

#include "target/game/ui/core/uibase.h"

#include "target/game/uidbdata.h"

class UIDB
{
public:
    static const int kNumUIDBRecords = 49;
    static const int kStringSize = 64;

public:
    static void UIDBInit();
    static void UIDBShutdown();
    static int UIDBGetInt(const char* nameString);
    static float UIDBGetFloat(const char* nameString);
    static unsigned short* UIDBGetString(const char* nameString);
    static bool UIDBSetInt(const char* nameString, int value);
    static bool UIDBSetFloat(const char* nameString, float value);
    static bool UIDBSetString(const char* nameString, const unsigned short* dataString);
    static UIDBData* UIDBFindRecord(const char* nameString, UIDBData::eUIDBDataType type);

    static bool s_UIDBInitialized;
};

class UIDBTarget : public UIObjectBase
{
public:
    static const int kTypeSize = 128;
    static const int kNameSize = 128;

    enum NamePart
    {
        kNamePartType = 1,
        kNamePartName = 2
    };

public:
    virtual ~UIDBTarget();
    virtual void SetVariable(const char* szVar, const char* szValue);
    virtual char* GetVariable(const char* szVar);
    UIDBTarget();
};

#endif

#ifndef TARGET_GAME_UI_CORE_WIDGETSUPPORT_H
#define TARGET_GAME_UI_CORE_WIDGETSUPPORT_H

#include "common/base/e_standard_heap.h"

enum ValidationReturnType
{
    ValidationReturnType_None = 0,
    ValidationReturnType_Success = 1,
    ValidationReturnType_Failure = 2
};

enum WidgetLayoutValidationType
{
    WidgetLayoutValidationType_None = 0,
    WidgetLayoutValidationType_X = 1,
    WidgetLayoutValidationType_Y = 2,
    WidgetLayoutValidationType_Z = 3,
    WidgetLayoutValidationType_H = 4,
    WidgetLayoutValidationType_W = 5,
    WidgetLayoutValidationType_Bool = 6,
    WidgetLayoutValidationType_Id = 7,
    WidgetLayoutValidationType_StringVar = 8,
    WidgetLayoutValidationType_ButtonName = 9,
    WidgetLayoutValidationType_ShaderType = 10,
    WidgetLayoutValidationType_Color = 11,
    WidgetLayoutValidationType_Alpha = 12,
    WidgetLayoutValidationType_Font = 13,
    WidgetLayoutValidationType_Swf = 14,
    WidgetLayoutValidationType_Mask = 15,
    WidgetLayoutValidationType_Trans = 16,
    WidgetLayoutValidationType_TextAlign = 17,
    WidgetLayoutValidationType_TextStyle = 18,
    WidgetLayoutValidationType_SetVarSupport = 19,
    WidgetLayoutValidationType_SwfFileSupport = 20,
    WidgetLayoutValidationType_ScreenSupport = 21,
    WidgetLayoutValidationType_SwfSupport = 22,
    WidgetLayoutValidationType_ShaderSupport = 23,
    WidgetLayoutValidationType_GetVarSupport = 24,
    WidgetLayoutValidationType_ButtonSound = 25,
};

struct TagsAndTests
{
    const char* tagString;
    WidgetLayoutValidationType testType;
};

class WidgetScreenFormat
{
public:
    enum IterationType
    {
        IterationType_StructureTest = 0,
        IterationType_DataTest = 1,
        IterationType_Size = 2,
        IterationType_Output = 3
    };

public:
    WidgetScreenFormat();
    ~WidgetScreenFormat();
    void LaunchWidgetScreenLayout(const char** ppLayout);
    bool IterateScreenLayout(const char** ppLayout, WidgetScreenFormat::IterationType iterationType);
    void IterateTags(WidgetScreenFormat::IterationType iterationType);
    const char* GetNextTag(WidgetScreenFormat::IterationType iterationType);
    bool IsValidTag(const char* tag) const;
    bool IsDataValid(const char* tag) const;

private:
    ValidationReturnType m_validationReturn;
    const char** m_ppTags;
    const char* m_data;
    unsigned int m_sizeAccumulator;
    char* m_pOutputBlock;
    char* m_pOutput;
    const char* m_lastStartTag;
};

extern const TagsAndTests ValidTagsAndTests[];

extern char* Widget_ActionQueue[];
extern char* Widget_TutorialHide[];
extern char* Widget_BuildBuyHUD[];
extern char* Widget_Credits[];
extern char* Widget_FireCodeMeter[];
extern char* Widget_G2D[];
extern char* Widget_H2D[];
extern char* Widget_IntroThoughtBalloon[];
extern char* Widget_LotSelectMap[];
extern char* Widget_M2M[];

#endif

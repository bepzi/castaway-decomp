#ifndef TARGET_GAME_UI_CORE_WIDGETSUPPORT_H
#define TARGET_GAME_UI_CORE_WIDGETSUPPORT_H

#include "common/base/e_standard_heap.h"

enum ValidationReturnType
{
    ValidationReturnType_None = 0,
    ValidationReturnType_Success = 1,
    ValidationReturnType_Failure = 2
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

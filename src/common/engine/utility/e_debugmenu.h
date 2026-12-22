#ifndef COMMON_ENGINE_UTILITY_E_DEBUGMENU_H
#define COMMON_ENGINE_UTILITY_E_DEBUGMENU_H

#include <stddef.h>
#include "target/game/cheats_enums.h"
#include "common/base/core/e_linkedlist.h"

class HeightFade;
class LineFade;
class PyramidFade;
class TrapezoidFade;

class EDebugMenuItem
{
public:
    virtual void GetDescription(char* s, int) { *s = 0; }
    virtual void GetValue(char* s) { *s = 0; }
    virtual void ButtonPress(EDebugMenuButton) {}
    virtual void ButtonPress(EDebugMenuButton, float) {}
    EDebugMenuItem();

    EDebugMenuItem* m_pLast;
    EDebugMenuItem* m_pNext;
};

class EControllerManager;

class EDebugMenu
{
public:
    static void GetDefaultScales(float* pValues);
    static void SelectedItemInput(EDebugMenuItem* pItem, EDebugMenuButton button, float fAmount, char* pText);
    static bool GetCmdPressed(EControllerManager* pManager, unsigned int nCommandId, unsigned int* pCtrlIdOut);
    EDebugMenu()
    {
        m_enable = true;
        m_maxWidthNeedsComputing = true;
        m_count = 0;
        m_cSel = 0;
    }

protected:
    bool m_enable;
    float m_maxWidth;
    bool m_maxWidthNeedsComputing;
    TLinkedList<EDebugMenuItem, offsetof(EDebugMenuItem, m_pLast), offsetof(EDebugMenuItem, m_pNext)> m_itemList;
    int m_cSel;
    int m_count;
};

extern EDebugMenu _debugmenu;
extern char _profStatPrintBuff[32];
extern TrapezoidFade _interestFade;
extern PyramidFade g_pyramidFade;
extern LineFade g_lineFade;
extern HeightFade g_heightFade;

#endif

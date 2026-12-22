#ifndef COMMON_ENGINE_UTILITY_E_CHEATMENU_H
#define COMMON_ENGINE_UTILITY_E_CHEATMENU_H

#include <stddef.h>
#include "common/base/core/e_linkedlist.h"
#include "common/engine/utility/e_debugmenu.h"
class EDebugMenuItem;

class CheatMenuParams
{
public:
    CheatMenuParams() : m_cheatCount(0) {}
    ~CheatMenuParams();
    void Add(EDebugMenuItem& item);
    void Remove(EDebugMenuItem& item);

    static CheatMenuParams s_cheatMenuParams;

private:
    TLinkedList<EDebugMenuItem, offsetof(EDebugMenuItem, m_pLast), offsetof(EDebugMenuItem, m_pNext)> m_cheatList;
    unsigned int m_cheatCount;
};

#endif

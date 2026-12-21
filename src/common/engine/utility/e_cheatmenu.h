#ifndef COMMON_ENGINE_UTILITY_E_CHEATMENU_H
#define COMMON_ENGINE_UTILITY_E_CHEATMENU_H

#include "common/base/core/e_linkedlist.h"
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
    TLinkedList<EDebugMenuItem, 4, 8> m_cheatList;
    unsigned int m_cheatCount;
};

#endif

#include "common/base/e_standard_heap.h"
#include "common/engine/utility/e_cheatmenu.h"
#include "common/engine/utility/e_debugmenu.h"

CheatMenuParams CheatMenuParams::s_cheatMenuParams;

CheatMenuParams::CheatMenuParams() : m_cheatCount(0) {}

CheatMenuParams::~CheatMenuParams() {}

void CheatMenuParams::Add(EDebugMenuItem& item)
{
    m_cheatList.AddTail(&item);
    m_cheatCount++;
}

void CheatMenuParams::Remove(EDebugMenuItem& item)
{
    if (m_cheatCount)
    {
        m_cheatList.Remove(&item);
        m_cheatCount--;
    }
}

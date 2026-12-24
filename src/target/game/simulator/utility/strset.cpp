#include "target/game/simulator/core/chainresfile.h"
#include "target/game/simulator/utility/strset.h"
#include "target/game/simulator/utility/strsetimpl.h"

unsigned short* QuickStringSet::s_nullPointer = NULL;

StringSet* QuickStringSet::CreateInstance() { return new QuickStringSet; }

StringSet* QuickStringSet::CreateLocInstance() { return new QuickStringSet; }

StringSet* StringSet::CreateInstance() { return new QuickStringSet; }

StringSet* StringSet::CreateLocInstance() { return new QuickStringSet; }

void StringSet::DestroyInstance(StringSet* p) { delete p; }

QuickStringSet::QuickStringSet()
{
    mRefCount = 0;
    m_pWStringSet = NULL;
    m_pStringSet = NULL;
    m_defLocString.SetPtr(&s_nullPointer);
}

QuickStringSet::~QuickStringSet() {}

#ifndef TARGET_GAME_SIMULATOR_CORE_PROPTABLEIMPL_H
#define TARGET_GAME_SIMULATOR_CORE_PROPTABLEIMPL_H

#include "target/game/simulator/core/proptable.h"

class PropTableImpl : public PropTable
{
public:
    virtual ~PropTableImpl();
    virtual int Load(unsigned int fileID, short resID);
    virtual signed short GetID();
    virtual PropRef* GetEntry(int entryNum);
    virtual char* GetEntryName(int);
    virtual int CountEntries() const;
    PropTableImpl();

    const PropRefTable* m_pPropRefTable;
};

#endif

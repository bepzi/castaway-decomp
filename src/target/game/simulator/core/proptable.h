#ifndef TARGET_GAME_SIMULATOR_CORE_PROPTABLE_H
#define TARGET_GAME_SIMULATOR_CORE_PROPTABLE_H

#include "common/base/core/e_vector.h"

struct PropRef;

struct PropRefTable : public VECTOR<PropRef*>
{ signed short resID; };

class PropTable
{
public:
    virtual ~PropTable() {}
    virtual int Load(unsigned int fileID, short resID) = 0;
    virtual signed short GetID() = 0;
    virtual PropRef* GetEntry(int entryNum) = 0;
    virtual char* GetEntryName(int) = 0;
    virtual int CountEntries() const = 0;
    static PropTable* CreateInstance();
    static void DestroyInstance(PropTable* p);
    PropTable() {}
};

#endif

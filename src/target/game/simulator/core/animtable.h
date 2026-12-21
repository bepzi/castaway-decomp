#ifndef TARGET_GAME_SIMULATOR_CORE_ANIMTABLE_H
#define TARGET_GAME_SIMULATOR_CORE_ANIMTABLE_H

struct AnimRef;
struct AnimRefTable;

class AnimTable
{
public:
    virtual ~AnimTable() {}
    virtual int Load(unsigned int fileID, short resID) = 0;
    virtual signed short GetID() = 0;
    virtual AnimRef* GetEntry(int entryNum) = 0;
    virtual char* GetEntryName(int) = 0;
    virtual int CountEntries() const = 0;
    static AnimTable* CreateInstance();
    static void DestroyInstance(AnimTable* p);
    AnimTable() {}
};

#endif

#ifndef TARGET_GAME_HOUSERECON_H
#define TARGET_GAME_HOUSERECON_H

#include "target/game/simulator/utility/bstring.h"

struct HRSelector;
class HouseRecon;
class ObjSelector;
class ReconBuffer;
class iResFile;

struct HRObject
{
    signed short id;
    HRSelector* pHRSel;
};

struct HRSelector
{
    int guid;
    int initTreeVersion;
    int mainTreeVersion;
    signed short type;
    signed short objectType;
    BString tempStr;
    ObjSelector* pObjSel;
    bool bDiscard;
};

class HouseRecon
{
public:
    static int GetFlagFromTable(int index);
    HouseRecon();
    ~HouseRecon();
    int findHRSelector(int guid) const;
    void LoadHouseData(iResFile* pFile);
    void SaveHouseData(iResFile* pFile, int) const;

    HRObject m_objects[4096];
    int m_iNumObjects;
    HRSelector m_selectors[2048];
    int m_iNumSelectors;
};

#endif

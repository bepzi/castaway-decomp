#ifndef TARGET_GAME_SIMULATOR_CORE_HOUSE_H
#define TARGET_GAME_SIMULATOR_CORE_HOUSE_H

#include "target/game/simulator/utility/bstring.h"
#include "target/game/simulator/core/commander.h"

class Family;
class ReconBuffer;
class cXPerson;
class iResFile;

class House : public Commander
{
public:
    virtual ~House();
    virtual bool DoCommand(short command, int info);
    virtual Family* GetFamily() { return fFamily; }
    virtual bool IsNative(cXPerson* person);
    virtual bool IsResident(cXPerson* person);
    House();
    void Initialize();
    void Destroy();
    void RefreshHouse();
    void SetLotSize(int xSize, int ySize);
    int LoadFile(iResFile* file, int* pVersion);
    void ComputeAndStoreLotData();
    int SaveFile(iResFile* pFile);
    void EnterLiveMode();
    void PrepareForBudgetWindow();
    void DoStream(ReconBuffer* r, int version);
    void SetFamilyToNull() { fFamily = NULL; }

    Family* fFamily;
    BString fHouseDesc;
};

extern short kSimulatorResourceID;
extern short kHouseResourceID;

#endif

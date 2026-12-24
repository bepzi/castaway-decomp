#ifndef TARGET_GAME_EORHOUSE_H
#define TARGET_GAME_EORHOUSE_H

#include "target/game/level/e_rlevel.h"
#include "target/game/eroom.h"
#include "target/game/level/e_instance.h"
#include "common/engine/core/e_ordertabledata.h"
#include "common/base/core/e_vec2.h"
#include "common/base/core/e_vec3.h"

class EIAmbLight;
class EIObjectMan;
class EOrderTableData;
class ERC;
class ERLevel;
class ERModel;
class ERoom;
class EVec2;
namespace Level
{
    struct LightingEntry;
}

class EHouse
{
public:
    const EVec2& GetHouseOff() const { return m_vHouse_off; }
    ERLevel* GetRLevel() { return m_pLevel; }
    ERModel* GetERModel() { return m_pLevelModel; }
    int GetLotNum() const { return m_lotNum; }
    bool IsBuilt() const { return m_bIsBuilt; }
    EWallUpDownStateType GetWallUpDownState() const { return m_wallUpDownState; }
    char* GetHouseName();
    EHouse(const EVec2& vOff, int lot, ERLevel* pLevel, bool bObjects, bool bWalls, bool, bool bForNeighborHoodMode);
    ~EHouse();
    void Init();
    void BuildHouse();
    void SetNextWallMode();
    void Draw(ERC* prc);
    void Update();
    void UpdateRoomAmbient(const Level::LightingEntry& lighting) const;
    void Cleanup();
    void DestroyWalls();
    void ReCalcHouse();
    void UpdateRoomLights();
    void InitRoomLighting();
    EIAmbLight* GetRoomAmbientLight(int room) const;
    void CleanUpRoomLights();
    void InsertHouseObject(EOrderTableData* pData);
    void Refresh() const;
    void InsertCursor(const EVec3& vPos);

    bool m_bForNeighborHoodMode;
    EIObjectMan* m_pObjectMan;
    ERoom* m_pWallMan;
    bool m_binUpdate;
    bool m_forceLightUpdate;

protected:
    bool m_bAmInit;
    bool m_bIsBuilt;
    ERLevel* m_pLevel;
    ERModel* m_pLevelModel;
    EWallUpDownStateType m_wallUpDownState;
    EIAmbLight** m_roomAmbientLights;
    int m_roomCount;
    float m_timeInHours;
    EVec2 m_vHouse_off;
    int m_lotNum;
    unsigned int m_lotdasid;
    float m_fadeAlpha;
    float m_iconAlpha;
    EInstance m_cursorInstance;
    EOrderTableData m_cursorOrderTableData;
    EVec3 m_cursorPosition;
};

enum LotNum
{
    kLotTemp = 0,
    kLotFirstBeach,
    kLotFirstJungle,
    kLotDeepJungle,
    kLotShipwreckLagoon,
    kLotPierBeach,
    kLotCrystalIsland,
    kLotWestBeach,
    kLotAirplaneJungle,
    kLotDarkCave,
    kLotSkullRockJungle,
    kLotWestRiverPlains,
    kLotEastRiverPlains,
    kLotSouthRiverJungle,
    kLotEastBeach,
    kLotPiratesCove,
    kLotHiddenLagoon,
    kLotSouthVolcanoBeach,
    kLotVolcanoJungle,
    kLotGeyserPlains,
    kLotVolcanoOverlook,
    kLotVolcanoSummit,
    kLotTempleExterior,
    kLotTempleInterior,
    kLotAncientTheater,
    kLotTidalPool,
    kLotNorthVolcanoBeach,
    kLotNorthVolcanoJungle,

    kLotCount
};

char* GetHouseNameText(int lot);
void LightLocation(unsigned int loc_, bool, short& loc, short& lightLoc);

#endif

#ifndef TARGET_GAME_SIMULATOR_CORE_WORLD_H
#define TARGET_GAME_SIMULATOR_CORE_WORLD_H

#include "target/game/simulator/core/newarray2d.h"
#include "target/game/simulator/core/tilewallstorage.h"
#include "target/game/simulator/core/tilewalls.h"
#include "target/game/simulator/core/world_enums.h"
#include "target/game/simulator/core/commander.h"

class CFloorArray;
class CTilePt;
class CWallArray;
class FTilePt;
class InfluenceMap;
class PassiveInfluenceMap;
class TileWallStorage;
class cXObject;
class iResFile;

class CFloorArray : public cArray<unsigned char>
{
public:
    CFloorArray(int xSize, int ySize);
};

class CWallArray : public cArray<TileWallStorage>
{
public:
    CWallArray(int xSize, int ySize);
};

class cFixedWorld : public Commander
{
public:
    static const int kMaxWorldSize = 64;

public:
    virtual ~cFixedWorld();
    virtual bool DoCommand(short cmd, int info);
    bool OutOfBounds(const CTilePt& in) const
    {
        if (in.mX < 1 || in.mX >= fXSize - 1 || in.mY < 1 || in.mY >= fYSize - 1)
        {
            return true;
        }
        return false;
    }
    InfluenceMap* GetInfluenceMap() { return m_influenceMap; }
    PassiveInfluenceMap* GetPassiveInfluenceMap() { return m_passiveInfluenceMap; }
    unsigned char GetFlags(const CTilePt& in) const { return (*m_FlagLayer)(in); }
    void SetFlags(const CTilePt& in, unsigned char inFlags) { (*m_FlagLayer)(in) = inFlags; }
    cFixedWorld(int xSize, int ySize);
    bool SetSize(int newXSize, int newYSize, bool bRetainOldData);
    void DeleteArrays();
    int Save(iResFile* file, int);
    int Load(iResFile* file, int);
    TileWalls GetWall(const CTilePt& inPt);
    void SetWall(const CTilePt& inLocation, TileWalls inWalls);
    void ComputeRooms(int inLevel);
    int ComputeArchValue(bool* outValid);
    void OffsetWorld(const CTilePt& inOffset);
    bool OutOfBuildingBounds(const CTilePt& in, bool diagonal) const;
    void ClampToGrid(CTilePt& aPt) const;
    bool OutOfGrid(const CTilePt& in) const;
    int GetXSize() const;
    int GetYSize() const;
    int GetMaxSize() const;
    FloorPattern GetFloor(const CTilePt& in);
    bool IsGrassAt(const CTilePt& in);
    FloorPattern SetFloor(const CTilePt& in, FloorPattern newFloor);
    unsigned short GetRoom(const CTilePt& in);
    void SetRoom(const CTilePt& in, unsigned short inRoom);
    bool IsOutside(const CTilePt& in);
    void SetFlag(int x, int y, int level, unsigned char nFlag, bool bVal);
    void UpdateRoomStyles();
    bool IsAreaClear(const CTilePt& topLeft, int width, int height, const cXObject* pIgnore);
    bool HasWalls(const CTilePt& in);
    TileWallStorage& GetWallStorage(const CTilePt& in);
    void SetWallStorage(const CTilePt& in, const TileWallStorage& inWall);
    bool MayEditTile(const CTilePt& inWhere) const;
    unsigned short GetRoomIdFromPoint(CTilePt& wherePt);
    unsigned short ResolveRoomID(const FTilePt& inPt, int inLevel);
    void PrepareWallUndoBuffer(CWallArray* pWallArray);
    CWallArray* CreateWallUndoBuffer();
    void DestroyWallUndoBuffer(CWallArray* pWallArray);
    void CommitWallChanges();
    void UndoWallChanges();
    void PrepareFloorUndoBuffer();
    void CommitFloorChanges();
    void UndoFloorChanges();
    void DestroyFloorUndoBuffer();
    static void CreateTheWorld();
    static void DestroyTheWorld();
    bool HasRoof(const CTilePt& in) const
    {
        unsigned char tileFlags = GetFlags(in);
        return (tileFlags & kTileFlagHasRoof) != 0;
    }

    bool IsBuildable(const CTilePt& in) const
    {
        unsigned char tileFlags = GetFlags(in);
        return (tileFlags & kTileFlagBuildable) && !(tileFlags & kTileFlagNotEditable) && !(tileFlags & kTileFlagWater);
    }

    bool IsPlaceable(const CTilePt& in) const
    {
        unsigned char tileFlags = GetFlags(in);
        return !(tileFlags & kTileFlagNotEditable) && !(tileFlags & kTileFlagWater);
    }

private:
    int fXSize;
    int fYSize;
    CFloorArray* m_FloorLayer;
    cArray<unsigned short>* m_RoomLayer;
    cArray<unsigned char>* m_FlagLayer;
    CWallArray* m_WallLayer;
    InfluenceMap* m_influenceMap;
    PassiveInfluenceMap* m_passiveInfluenceMap;
    CWallArray* m_WallUndoBuffer;
    CFloorArray* m_FloorUndoBuffer;
};

#endif

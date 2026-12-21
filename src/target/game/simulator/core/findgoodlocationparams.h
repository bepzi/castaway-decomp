#ifndef TARGET_GAME_SIMULATOR_CORE_FINDGOODLOCATIONPARAMS_H
#define TARGET_GAME_SIMULATOR_CORE_FINDGOODLOCATIONPARAMS_H

#include "target/game/simulator/core/tiles.h"

class FTilePt;

class FindGoodLocationParams
{
public:
    void SetStayInRoom(bool b) { fStayInRoom = b; }
    bool GetStayInRoom() const { return fStayInRoom; }
    void SetPreferEmptyTiles(bool b) { fPreferEmptyTiles = b; }
    bool GetPreferEmptyTiles() const { return fPreferEmptyTiles; }
    void SetEditableTilesOnly(bool b) { fEditableOnly = b; }
    bool GetEditableTilesOnly() const { return fEditableOnly; }
    void SetPreferUnderRoof(bool b) { fPreferUnderRoof = b; }
    bool GetPreferUnderRoof() const { return fPreferUnderRoof; }
    FindGoodLocationParams()
        : fHasStart(false)
        , fDirectionVector(-1)
        , fStayInRoom(true)
        , fPreferEmptyTiles(true)
        , fEditableOnly(false)
        , fPreferUnderRoof(false)
    {
    }
    void SetStartLocation(const FTilePt& loc, int level)
    {
        fHasStart = true;
        fLocation = loc;
        fLevel = level;
    }
    bool GetStartLocation(FTilePt* p) const
    {
        if (fHasStart)
        {
            *p = fLocation;
            return true;
        }
        return false;
    }
    int GetLevel() const
    {
        if (fHasStart)
            return fLevel;
        return 1;
    }
    void SetDirectionVector(int v) { fDirectionVector = v; }

    bool GetDirectionVector(int* p) const
    {
        if (fDirectionVector != -1)
        {
            *p = fDirectionVector;
            return true;
        }
        return false;
    }

private:
    bool fHasStart;
    FTilePt fLocation;
    int fLevel;
    int fDirectionVector;
    bool fStayInRoom;
    bool fPreferEmptyTiles;
    bool fEditableOnly;
    bool fPreferUnderRoof;
};

#endif

#ifndef TARGET_GAME_SIMULATOR_CORE_PORTAL_H
#define TARGET_GAME_SIMULATOR_CORE_PORTAL_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/simulator/core/wallstyles_enums.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/mtobject.h"

class FTilePt;
class ObjSelector;
class ObjectModule;
class ReconBuffer;
class cXMTObject;
class cXObject;

class cXPortal : public cXMTObject
{
public:
    virtual ~cXPortal();
    virtual void Initialize();
    virtual void PostLoad(int version, Globs::TransitionType type);
    virtual void Pickup();
    virtual bool CanPlace(const FTilePt& newLoc, int inLevel, cXObject* ontop, int slotNum);
    virtual void Place(const FTilePt& loc, int inLevel, cXObject* ontop, int slotNum);
    virtual void ReconStream(ReconBuffer* r, int version, bool b);
    virtual int ReconType();
    cXPortal(ObjSelector* sel, cXMTObject* leader, ObjectModule* module);
    void SetRouteScore(short routeID, float score);
    void ApplyWallStyle(bool);
    cXPortal* GetOtherSide();
    static signed short FindAvailRouteID(ObjectModule* module);
    static void DirtyAllRoutes(ObjectModule* module);
    static bool InitPortalRoute(ObjectModule* module, cXObject* from, cXObject*);
    float GetDistToPortal(cXPortal* other);
    static void ClearRoute(ObjectModule* module, short routeID, float score);
    static void ClearRouteScores(ObjectModule* module, short routeID);
    static cXPortal* FindBestPortal(ObjectModule* module, cXObject* start, cXObject* goal);
    static void FailedPortalTree(ObjectModule* module, cXObject* from, cXPortal* to);
    static void BeginningPortalTree(ObjectModule* module, cXObject* from, cXPortal* to);
    static void DumpRouteScores(ObjectModule* module, short routeID);
    int GetCustomWallStyleID();
    float GetRouteScore(short routeID)
    {
        if (routeID >= 1 && (unsigned short)routeID <= fRouteScoreTable.size())
        {
            return fRouteScoreTable[routeID - 1];
        }
        return 0.0f;
    }

    WallStyle GetWallStyle() { return (WallStyle)GetDef()->wallStyle; }

    eastl::vector<float, eastl::allocator> fRouteScoreTable;
};

#endif

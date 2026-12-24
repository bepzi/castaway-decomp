#ifndef TARGET_GAME_SIMULATOR_CORE_MTOBJECT_H
#define TARGET_GAME_SIMULATOR_CORE_MTOBJECT_H

#include "target/game/simulator/core/tiles.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/object.h"

class FTilePt;
class ISimInstance;
class ObjSelector;
class ObjectModule;
class ReconBuffer;
class cXObject;

class cXMTObject : public cXObject
{
public:
    virtual ~cXMTObject();
    virtual ISimInstance* GetISimInstance();
    virtual void Initialize();
    virtual void Reset(bool simonce);
    virtual void PostLoad(int version, Globs::TransitionType t);
    virtual void Turn(int notches);
    virtual void Pickup();
    virtual bool CanPlace(const FTilePt& newLoc0, int inLevel, cXObject* ontop, int slotNum);
    virtual void Place(const FTilePt& loc, int inLevel, cXObject* ontop, int slotNum);
    virtual bool IsPartOfMe(cXObject* o);
    virtual bool UserCanPlace(const FTilePt& newLoc, int inLevel, cXObject* ontop, int slotNum);
    virtual void UserPlace(const FTilePt& newLoc, int inLevel, cXObject* ontop, int slotNum);
    virtual bool UserCanPickup();
    virtual void UserPickup(bool b);
    virtual bool UserCanDelete();
    virtual void GetNumTiles(int& xSize, int& ySize);
    virtual void ReconStream(ReconBuffer* r, int version, bool placeHolder);
    virtual int ReconType();
    virtual void AssignOffsets();
    virtual FTilePt GetAverageLocation() const;
    virtual cXMTObject* GetAnchorTile();
    cXMTObject* GetFirstMultiTileObject() { return fLeadObject ? fLeadObject : this; }
    cXMTObject* GetNextMultiTileObject() { return fMultiNext; }
    bool IsLeadObject()
    {
        if (fLeadObject)
        {
            return this == fLeadObject;
        }
        return true;
    }
    ISimInstance* GetISimInstanceBaseVer() { return TreeSim::GetISimInstance(); }
    cXMTObject(ObjSelector* sel, cXMTObject* leader, ObjectModule* module);
    void SetLeader(cXMTObject* leader);
    void RemoveFromChain();
    void MergeDynamic(cXMTObject* mtObject);
    bool IsDynamic();
    void RemoveFromDynamic();
    void UpdateAllAdjacecy();
    void UpdateDynAdjacency();
    void MergeInPlace();

    cXMTObject* fMultiNext;
    cXMTObject* fLeadObject;
    int fNormXOff;
    int fNormYOff;
    int fNormLevelOff;
    int fXOff;
    int fYOff;
    int fLevelOff;
};

#endif

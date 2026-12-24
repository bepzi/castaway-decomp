#ifndef TARGET_GAME_UI_TARGETS_HUTIO_H
#define TARGET_GAME_UI_TARGETS_HUTIO_H

#include "target/game/simulator/core/ctilept.h"
#include "target/game/eroom_enums.h"
#include "target/game/interactor/wallpainter_enums.h"
#include "target/game/simulator/core/world_enums.h"
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/base/core/e_nodelist.h"

class CTilePt;
class HRObjectFloorRecord;
class HRObjectRecord;
class HutRecipe;
class cXMTObject;
class cXObject;

static const int kTreeHutObjectForceCompletion = 0x1FC;

class HRFloorRecord
{
public:
    CTilePt cTilePt;
    FloorPattern pattern;

    virtual ~HRFloorRecord();
};
class HRWallRecord
{
public:
    CTilePt cTilePt;
    TileWallsSegment segment;
    DiagonalSideSelector idws;
    WallPattern iwpat;
    WallPattern owpat;
    FloorPattern ifpat;

    virtual ~HRWallRecord();
};

class HRObjectRecord
{
public:
    CTilePt cTilePt;
    int rotation;
    int guid;

    virtual ~HRObjectRecord() {}
    HRObjectRecord(const CTilePt& in_cTilePt, int in_rotation, int in_guid)
    {
        cTilePt = in_cTilePt;
        rotation = in_rotation;
        guid = in_guid;
    }
};

class HRObjectFloorRecord
{
public:
    CTilePt cTilePt;

    virtual ~HRObjectFloorRecord() {}
    HRObjectFloorRecord(const CTilePt& in_cTilePt) { cTilePt = in_cTilePt; }
};

class HutRecipe
{
public:
    HutRecipe() { m_initialized = false; }
    virtual ~HutRecipe() { ReleaseResources(); }
    void ReleaseResources()
    {
        m_floorList.DeleteAll();
        m_wallList.DeleteAll();
        m_objectList.DeleteAll();
        m_objectFloorList.DeleteAll();
        m_footprintList.clear();
        m_initialized = false;
    }
    bool IsInitialized() { return m_initialized; }

    TNodeList<HRFloorRecord*> m_floorList;
    TNodeList<HRWallRecord*> m_wallList;
    TNodeList<HRObjectRecord*> m_objectList;
    TNodeList<HRObjectFloorRecord*> m_objectFloorList;
    eastl::vector<CTilePt, eastl::allocator> m_footprintList;
    bool m_initialized;
    int m_sizeX;
    int m_sizeY;
};

class HUTIO
{
public:
    static const int kRightAngleDirectionMask = 6;

    HUTIO()
    {
        m_placementObject = NULL;
        m_objInHand = NULL;
    }
    virtual ~HUTIO() {}
    bool ReadHutRecipe(HutRecipe* pHutRecipe, unsigned int hutFileResId);
    bool RotatePoint(CTilePt& in_cTilePt, CTilePt& out_cTilePt, int sizeX, int sizeY, unsigned int direction);
    bool PlaceHut(HutRecipe* pHutRecipe, const CTilePt& in_cOffsetPt, int direction);
    bool PlaceFloors(HutRecipe* pHutRecipe, const CTilePt& in_cOffsetPt);
    bool RemoveObjects(HutRecipe* pHutRecipe, const CTilePt& in_cOffsetPt);
    bool AddObject(const CTilePt& cTilePt, int direction, int guid);
    bool MakeHutPlacementObject(HutRecipe* pHutRecipe);
    bool IsValidFinalHutLocation(HutRecipe* pHutRecipe, const CTilePt& in_cTilePt, int in_direction);
    bool IsHutPlacementObjectInBounds(HutRecipe* pHutRecipe, const CTilePt& in_cTilePt, int in_direction);
    bool PlaceHutPlacementObject(HutRecipe* pHutRecipe, const CTilePt& in_cTilePt, int in_direction);
    void DeleteHutPlacementObject();
    void SetColor(const CTilePt& cPlacePt, cXMTObject* pMTObjectLead, bool bCanPlace);
    void SetObjectInHand(cXObject* pObj) { m_objInHand = pObj; }

private:
    cXMTObject* m_placementObject;
    cXObject* m_objInHand;
};

#endif

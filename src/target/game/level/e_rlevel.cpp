#include "target/game/level/e_rlevel.h"
#include "common/base/core/e_debug.h"
#include "common/engine/core/e_engine.h"
#include "target/game/level/e_bitarray2d.h"
#include "target/game/animation/sanimator2.h"
#include "common/engine/graphics/e_rc.h"
#include "target/game/level/shadowplane.h"
#include "target/game/simulator/core/person.h"
#include "target/game/global.h"
#include "target/game/gamedata.h"
#include "target/game/esim.h"
#include "target/game/eroom.h"
#include "target/game/level/e_istaticmodel.h"
#include "target/game/level/e_instance.h"
#include "target/game/gameeffectsmanager.h"
#include "common/engine/core/e_ordertabledata.h"
#include "common/base/core/fastallocpool.h"
#include <EASTL/vector.h>
#include "target/game/level/wallpost.h"
#include "common/base/core/e_hashtable.h"

#include "common/base/core/e_boundtreenode.h"
#include <EASTL/algorithm.h>
#include "common/engine/effects/effectsmanager.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/engine/ngc/e_ngcgraphics.h"
#include "common/engine/ngc/e_ngcrenderer.h"
#elif defined(EA_PLATFORM_PS2)
#include "common/engine/ps2/e_ps2graphics.h"
#include "common/engine/ps2/e_ps2shader.h"
#endif
#include "common/engine/graphics/e_rendersurface.h"
#include "common/engine/utility/interestfade.h"
#include "target/game/simulator/core/object.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "target/game/camera.h"
#include "target/game/level/e_rleveltuning.h"
#include "target/game/weather/weather_manager.h"
#include "common/base/core/e_vector.h"
#include "target/game/simulator/qdata/levellightingdata.h"
#include "target/game/simulator/core/neighborhood.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec3.h"
#include "target/game/animation/simulation/tree_branch_manager.h"
#include "target/game/animation/simulation/tree_manager.h"
#include "target/game/ifloor.h"
#include "target/game/level/e_midlotinstance.h"
#include "target/game/level/e_istaticsubmodel.h"
#include "target/game/level/pemitter.h"
#include "common/engine/utility/e_debugmenu.h"
#include "common/engine/effects/effectsmath.h"
#include "target/game/level/midlotinstance_factory.h"
#include "target/game/interactor/raypicker.h"
#include "target/game/level/e_igameinstance.h"
#include "common/engine/resource/e_rmodel.h"
#include "common/engine/graphics/e_submodel.h"
#include "common/engine/graphics/e_submodelshader.h"
#include "target/game/eorhouse.h"
#include "target/game/sequencemgr.h"
#include <float.h>
#include "target/game/assets/animations.h"
#include "target/game/assets/characters.h"
#include "target/game/assets/models.h"
#include "target/game/simulator/core/rooms.h"
#include "common/base/e_standard_macros.h"

const unsigned int ERLevel::kMidLotObjectResIDs[EMidLotInstance::kMidLotObjectTypes] = { 37001220,
                                                                                         kModel_ispalmtreetrunk,
                                                                                         kModel_isdatepalmtreetrunk,
                                                                                         kModel_isbananatreetrunk,
                                                                                         kModel_cas_sailboat,
                                                                                         kModel_cas_dock_setting,
                                                                                         kModel_isproptoolfishingpole,
                                                                                         kModel_isproptoolfishingpole,
                                                                                         kModel_isproptoolfishingpole,
                                                                                         37001221,
                                                                                         37001222,
                                                                                         37001223,
                                                                                         37001224,
                                                                                         37001225,
                                                                                         kModel_accessorycoffeegood,
                                                                                         kModel_accessorycoffeegood,
                                                                                         kModel_accessorycoffeegood,
                                                                                         kModel_accessorycoffeegood,
                                                                                         kModel_ispropmicrophone,
                                                                                         kModel_ispapayatreetrunk };
const unsigned int ERLevel::kMidLotObjectSim0CupAnimID;
const unsigned int ERLevel::kMidLotObjectSim3CupAnimID;
const unsigned int ERLevel::kMidLotObjectSim5sCupAnimID;
const unsigned int ERLevel::kMidLotObjectLeftCupAnimID;
const unsigned int ERLevel::kMidLotObjectSim2sPoleAnimID;
const unsigned int ERLevel::kMidLotObjectSim14sPoleAnimID;
const unsigned int ERLevel::kMidLotObjectSim5sPoleAnimID;

float indoorObjectCullDistance = 30.0f;
float indoorObjectCullDistanceSq = indoorObjectCullDistance * indoorObjectCullDistance;

static FastAllocPool g_poolOrderTableDataObjects(
    "ERLevel OrderTableData",
    (void*)(((unsigned int)g_bERLevelOrderTableDataBuffer + kPoolBufferAlign - 1) & ~(kPoolBufferAlign - 1)),
    sizeof(EOrderTableData),
    kOrderTablePoolCount);

enum ELevelVersion
{
    kLevelVersionBoundTree = 0,
    kLevelVersionUnknown1 = 1,
    kLevelVersionInstances = 2,
    kLevelVersionRoofs = 3,
    kLevelVersionWets = 4,
    kLevelVersionSorted = 5,
    kLevelVersionSubModelCounts = 6,
    kLevelVersionCollisions = 7,
    kLevelVersionCurrent = kLevelVersionCollisions
};

static const int kLevelDataVersionMidLotObjects = 39;
static const int kLevelDataVersionTiles = 40;
static const int kLevelDataVersionCurrent = 47;

E_IMPLEMENT_TYPE(ERLevel, kLevelVersionCurrent);

EVec3 s_outsideAmbient;
EVec3 s_outsideDiffuse;
int ERLevel::m_raycastThisFrame = 0;
int ERLevel::m_raycastThreshold = 0;
int ERLevel::m_raycastThrottled = 0;
int ERLevel::m_raycastDelayed = 0;
bool ERLevel::m_drawingOrderTable = false;
bool ERLevel::m_fillingOrderTable = false;
bool gbDrawUI = true;
bool gbUpdateUI = true;
float s_outsidePointLightDimmer;

struct OrderTableSortReference
{
    EOrderTableData* otd;
    float sortOrderValue1;
    float sortOrderValue2;
};

static EOrderTableData* AllocOTD()
{
    EOrderTableData* pData = (EOrderTableData*)g_poolOrderTableDataObjects.Alloc();
    if (!pData)
    {
        pData = (EOrderTableData*)MainHeap()->MallocWrapper(sizeof(*pData), 0);
    }
    return pData;
}

static inline void FreeOTD(EOrderTableData* pOTD)
{
    if (g_poolOrderTableDataObjects.BlockIsInPool(pOTD))
    {
        g_poolOrderTableDataObjects.Free(pOTD);
    }
    else
    {
        MainHeap()->Free(pOTD);
    }
}

static void FreeOTDList(EOrderTableData*& head)
{
    EOrderTableData* pOTD = head;
    while (pOTD)
    {
        EOrderTableData* pNextOTD = pOTD->pNext;
        FreeOTD(pOTD);
        pOTD = pNextOTD;
    }
    head = NULL;
}

static void Outside(unsigned int, bool, short& roomId, short& lightRoomId)
{
    roomId = Room::kOutsideRoomID;
    lightRoomId = Room::kOutsideRoomID;
    RoomManager* roomManager = GetRoomManager();
    if (roomManager && VALIDROOMID(roomId))
    {
        Room* room = roomManager->GetRoom(roomId);
        if (room)
        {
            lightRoomId = room->GetLightingGroup();
        }
    }
}

E_IMPLEMENT_TYPE_STREAMING(ERLevel)

ERLevel::ERLevel()
    : m_sunShadowIntensity(0.0f)
    , m_isFloorLightingCompleted(false)
    , m_numSkySubModels(0)
    , m_numReflectionSubModels(0)
    , m_numFloorSubModels(0)
    , m_numRoofs(0)
    , m_numWets(0)
    , m_numCollisions(0)
    , m_numSorted(0)
    , m_pTilesBuildable(NULL)
    , m_pTilesSimRoutable(NULL)
    , m_pTilesWater(NULL)
    , m_bMidlotInit(false)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_bShadowMapReadyToUse(false)
#endif
    , m_lightList(true)
    , m_storableVersion(0)
    , m_orderTableFar(0.0f)
    , m_orderTableOneOverBucketSize(0.0f)
    , m_orderTableNextNear(0.0f)
    , m_orderTableNextFar(0.0f)
    , m_idmap(237)
    , m_floorPerRoom(NULL)
    , m_floorItemsPerRoom(NULL)
    , m_outsideWallList(true)
    , m_shadowCasterList(true)
    , m_shadowReceiverList(true)
    , m_roomCount(0)
    , m_numInstances(0)
    , m_firstWall(0)
    , m_lastWall(0)
    , m_numouterlotinstances(0)
    , m_numInstancesWatermark(0)
    , m_numVisibleInstances(0)
    , m_houseObjectList(NULL)
    , m_wallState(NO_STATE)
    , m_drawWallShadowsFunc(NULL)
    , m_rainBlend(-1.0f)
    , m_DOFForegroundItems(NULL)
    , m_pDayNightLightTable(NULL)
    , m_fSunriseAdd(0.0f)
    , m_fSunsetAdd(0.0f)
    , m_sunYawOffset(0.0f)
    , m_moonYawOffset(0.0f)
    , m_fPointLightDimmer(0.0f)
    , m_numMidlotInstances(0)
    , m_numVisibleMidlotInstances(0)
    , m_bMidLotObjectsCreated(false)
{
    memset(m_roofs, 0, sizeof(m_roofs));
    memset(m_wets, 0, sizeof(m_wets));
    memset(m_collisions, 0, sizeof(m_collisions));
    memset(m_sorted, 0, sizeof(m_sorted));
    memset(m_instances, 0, sizeof(m_instances));
    memset(m_visibleInstances, 0, sizeof(m_visibleInstances));
    memset(m_pMidlotInstances, 0, sizeof(m_pMidlotInstances));

    m_WallPostCollection.m_pLevel = this;
    m_sun.RegisterThisSideFn(0, Outside);
    m_sunAmbient.RegisterThisSideFn(0, Outside);
    m_moon.RegisterThisSideFn(0, Outside);

    InsertLight(&m_sun);
    InsertLight(&m_sunAmbient);
    InsertLight(&m_moon);
}

ERLevel::~ERLevel()
{
    RemoveLight(&m_sun);
    RemoveLight(&m_sunAmbient);
    RemoveLight(&m_moon);

    Deallocate();
    _pEngine->ClearCurrentLevel(this);

    SAFE_DELETE_ARR(m_floorPerRoom);
    SAFE_DELETE_ARR(m_floorItemsPerRoom);
    SAnimator2::SetWallArrayDirty();
    SAFE_DELETE(m_pTilesBuildable);
    SAFE_DELETE(m_pTilesSimRoutable);
    SAFE_DELETE(m_pTilesWater);
}

void ERLevel::GetSunLight(EVec3& SunAmb, EDirLight& SunDir)
{
    m_lightGrid.GetAmbient(SunAmb, Room::kOutsideRoomID);
    m_lightGrid.GetDirectional(SunDir, Room::kOutsideRoomID);
}

void ERLevel::Write(EStream& s)
{
    EResource::Write(s);
    int empty[3];
    empty[0] = 0;
    empty[1] = 0;
    empty[2] = 0;
    s << kLevelDataVersionCurrent;
    s << empty[0];
    s << empty[1];
    s << empty[2];

    s << m_alwaysUpdatePriorityQueue;
    s << m_numSkySubModels;
    s << m_numWets;
    int i;
    for (i = 0; i < m_numWets; i++)
    {
        s << m_wets[i];
    }

    s << m_numReflectionSubModels;
    s << m_numFloorSubModels;
    s << m_numRoofs;
    for (i = 0; i < m_numRoofs; i++)
    {
        s << m_roofs[i];
    }

    s << m_numCollisions;
    for (i = 0; i < m_numCollisions; i++)
    {
        s << m_collisions[i];
    }

    s << m_numInstances;
    for (int i = 0; i < m_numInstances; i++)
    {
        s << m_instances[i];
    }

    int size = m_midLotObj.size();
    s << size;
    for (int i = 0; i < size; i++)
    {
        MidLotObject midObj = m_midLotObj[i];
        s << midObj.fTransform;
        s << midObj.fRotation;
        s << midObj.fScale;
        s << midObj.charID;
        s << midObj.modelID;
        s << midObj.animID;
        s << midObj.magicCookie;
        s << midObj.searchShaderID;
        s << midObj.replaceShaderID;
    }

    s << *m_pTilesBuildable;
    s << *m_pTilesSimRoutable;
    s << *m_pTilesWater;
}

void ERLevel::AddInstancesFromList(TNodeList<EInstance*>& list)
{
    for (NLIteratorPtrType* i = list.Head(); i; i = ENodeList::Next(i))
    {
        EInstance* pInstance = TNodeList<EInstance*>::GetData(i);
        m_instances[m_numInstances] = pInstance;
        IncrementNumInstances();
    }
}

void ERLevel::AddInstancesFromBoundTree(EStorable* pNode)
{
    if (!pNode)
    {
        return;
    }

    if (EBoundTreeNode::IsBoundTreeNode(pNode))
    {
        EBoundTreeNode* pBTNode = (EBoundTreeNode*)pNode;
        AddInstancesFromBoundTree(pBTNode->m_pChildren[0]);
        AddInstancesFromBoundTree(pBTNode->m_pChildren[1]);
        pNode->SafeDelete();
    }
    else
    {
        EInstance* pInstance = (EInstance*)pNode;
        pInstance->m_pBoundTreeParent = NULL;
        pInstance->m_instanceFlags &= ~E_INSTANCE_INBOUNDTREE;
        m_instances[m_numInstances] = pInstance;
        IncrementNumInstances();
    }
}

void ERLevel::Read(EStream& s)
{
    int version;
    int empty[3];
    int i;

    EResource::Read(s);
    s >> version;
    s >> empty[0];
    s >> empty[1];
    s >> empty[2];

    int readVersion = GetReadVersion();
    switch (readVersion)
    {
        case kLevelVersionBoundTree:
        case kLevelVersionUnknown1:
        {
            EStorable* havokPtr;
            EStorable* staticBoundTreeRoot;
            TNodeList<EInstance*> dynamicList(true);
            TNodeList<EInstance*> dynamicOptimizeList(true);

            s >> staticBoundTreeRoot >> dynamicList >> dynamicOptimizeList >> m_alwaysUpdatePriorityQueue >> havokPtr;
            AddInstancesFromBoundTree(staticBoundTreeRoot);
            AddInstancesFromList(dynamicList);
            AddInstancesFromList(dynamicOptimizeList);
            break;
        }

        case kLevelVersionInstances:
            s >> m_alwaysUpdatePriorityQueue;
            s >> m_numInstances;
            if (m_numInstances > m_numInstancesWatermark)
            {
                m_numInstancesWatermark = m_numInstances;
            }
            for (i = 0; i < m_numInstances; i++)
            {
                s >> m_instances[i];
            }
            break;

        case kLevelVersionRoofs:
            s >> m_alwaysUpdatePriorityQueue;
            s >> m_numRoofs;
            for (i = 0; i < m_numRoofs; i++)
            {
                s >> m_roofs[i];
            }

            s >> m_numInstances;
            if (m_numInstances > m_numInstancesWatermark)
            {
                m_numInstancesWatermark = m_numInstances;
            }
            for (i = 0; i < m_numInstances; i++)
            {
                s >> m_instances[i];
            }
            break;

        case kLevelVersionWets:
            s >> m_alwaysUpdatePriorityQueue;
            s >> m_numWets;
            for (i = 0; i < m_numWets; i++)
            {
                s >> m_wets[i];
            }

            s >> m_numRoofs;
            for (i = 0; i < m_numRoofs; i++)
            {
                s >> m_roofs[i];
            }

            s >> m_numInstances;
            if (m_numInstances > m_numInstancesWatermark)
            {
                m_numInstancesWatermark = m_numInstances;
            }
            for (i = 0; i < m_numInstances; i++)
            {
                s >> m_instances[i];
            }
            break;

        case kLevelVersionSorted:
            s >> m_alwaysUpdatePriorityQueue;
            s >> m_numSorted;
            for (i = 0; i < m_numSorted; i++)
            {
                s >> m_sorted[i];
            }

            s >> m_numWets;
            for (i = 0; i < m_numWets; i++)
            {
                s >> m_wets[i];
            }

            s >> m_numRoofs;
            for (i = 0; i < m_numRoofs; i++)
            {
                s >> m_roofs[i];
            }

            s >> m_numInstances;
            if (m_numInstances > m_numInstancesWatermark)
            {
                m_numInstancesWatermark = m_numInstances;
            }
            for (i = 0; i < m_numInstances; i++)
            {
                s >> m_instances[i];
            }
            break;

        case kLevelVersionSubModelCounts:
        case kLevelVersionCollisions:
            s >> m_alwaysUpdatePriorityQueue;
            s >> m_numSkySubModels;
            s >> m_numWets;
            for (i = 0; i < m_numWets; i++)
            {
                s >> m_wets[i];
            }

            s >> m_numReflectionSubModels;
            s >> m_numFloorSubModels;
            s >> m_numRoofs;
            for (i = 0; i < m_numRoofs; i++)
            {
                s >> m_roofs[i];
            }

            if (readVersion == kLevelVersionCollisions)
            {
                s >> m_numCollisions;
                for (i = 0; i < m_numCollisions; i++)
                {
                    s >> m_collisions[i];
                }
            }

            s >> m_numInstances;
            if (m_numInstances > m_numInstancesWatermark)
            {
                m_numInstancesWatermark = m_numInstances;
            }
            for (i = 0; i < m_numInstances; i++)
            {
                s >> m_instances[i];
            }

            if (version >= kLevelDataVersionMidLotObjects)
            {
                int size = 0;
                s >> size;
                for (int i = 0; i < size; i++)
                {
                    MidLotObject midObj;
                    s >> midObj.fTransform;
                    s >> midObj.fRotation;
                    s >> midObj.fScale;
                    s >> midObj.charID;
                    s >> midObj.modelID;
                    s >> midObj.animID;
                    s >> midObj.magicCookie;
                    s >> midObj.searchShaderID;
                    s >> midObj.replaceShaderID;
                    m_midLotObj.push_back(midObj);
                }
                m_numMidlotInstances = size;
            }

            if (version >= kLevelDataVersionTiles)
            {
                m_pTilesBuildable = new BitArray2D;
                s >> *m_pTilesBuildable;
                m_pTilesSimRoutable = new BitArray2D;
                s >> *m_pTilesSimRoutable;
                m_pTilesWater = new BitArray2D;
                s >> *m_pTilesWater;
            }
            break;
    }
}

void ERLevel::Load(EFile& s)
{
    int version;
    int empty[3];

    EResource::Load(s);
    s >> version;
    s >> empty[0];
    s >> empty[1];
    s >> empty[2];

    m_storableVersion = GetReadVersion();
    int i;
    switch (m_storableVersion)
    {
        case kLevelVersionBoundTree:
        case kLevelVersionUnknown1:
            break;

        case kLevelVersionInstances:
            s >> m_alwaysUpdatePriorityQueue;
            s >> m_numInstances;
            if (m_numInstances > m_numInstancesWatermark)
            {
                m_numInstancesWatermark = m_numInstances;
            }
            for (i = 0; i < m_numInstances; i++)
            {
                s >> m_instances[i];
            }
            break;

        case kLevelVersionRoofs:
            s >> m_alwaysUpdatePriorityQueue;
            s >> m_numRoofs;
            for (i = 0; i < m_numRoofs; i++)
            {
                s >> m_roofs[i];
            }

            s >> m_numInstances;
            if (m_numInstances > m_numInstancesWatermark)
            {
                m_numInstancesWatermark = m_numInstances;
            }
            for (i = 0; i < m_numInstances; i++)
            {
                s >> m_instances[i];
            }
            break;

        case kLevelVersionWets:
            s >> m_alwaysUpdatePriorityQueue;
            s >> m_numWets;
            for (i = 0; i < m_numWets; i++)
            {
                s >> m_wets[i];
            }

            s >> m_numRoofs;
            for (i = 0; i < m_numRoofs; i++)
            {
                s >> m_roofs[i];
            }

            s >> m_numInstances;
            if (m_numInstances > m_numInstancesWatermark)
            {
                m_numInstancesWatermark = m_numInstances;
            }
            for (i = 0; i < m_numInstances; i++)
            {
                s >> m_instances[i];
            }
            break;

        case kLevelVersionSorted:
            s >> m_alwaysUpdatePriorityQueue;
            s >> m_numSorted;
            for (i = 0; i < m_numSorted; i++)
            {
                s >> m_sorted[i];
            }

            s >> m_numWets;
            for (i = 0; i < m_numWets; i++)
            {
                s >> m_wets[i];
            }

            s >> m_numRoofs;
            for (i = 0; i < m_numRoofs; i++)
            {
                s >> m_roofs[i];
            }

            s >> m_numInstances;
            if (m_numInstances > m_numInstancesWatermark)
            {
                m_numInstancesWatermark = m_numInstances;
            }
            for (i = 0; i < m_numInstances; i++)
            {
                s >> m_instances[i];
            }
            break;

        case kLevelVersionSubModelCounts:
        case kLevelVersionCollisions:
            s >> m_alwaysUpdatePriorityQueue;
            s >> m_numSkySubModels;
            s >> m_numWets;
            for (i = 0; i < m_numWets; i++)
            {
                s >> m_wets[i];
            }

            s >> m_numReflectionSubModels;
            s >> m_numFloorSubModels;
            s >> m_numRoofs;
            for (i = 0; i < m_numRoofs; i++)
            {
                s >> m_roofs[i];
            }

            if (m_storableVersion == kLevelVersionCollisions)
            {
                s >> m_numCollisions;
                for (i = 0; i < m_numCollisions; i++)
                {
                    s >> m_collisions[i];
                }
            }

            s >> m_numInstances;
            if (m_numInstances > m_numInstancesWatermark)
            {
                m_numInstancesWatermark = m_numInstances;
            }
            for (i = 0; i < m_numInstances; i++)
            {
                s >> m_instances[i];
            }

            if (version >= kLevelDataVersionMidLotObjects)
            {
                int size = 0;
                s >> size;
                for (int i = 0; i < size; i++)
                {
                    MidLotObject midObj;
                    s >> midObj.fTransform;
                    s >> midObj.fRotation;
                    s >> midObj.fScale;
                    s >> midObj.charID;
                    s >> midObj.modelID;
                    s >> midObj.animID;
                    s >> midObj.magicCookie;
                    s >> midObj.searchShaderID;
                    s >> midObj.replaceShaderID;
                    m_midLotObj.push_back(midObj);
                }
                m_numMidlotInstances = size;
                m_bMidLotObjectsCreated = false;
            }

            if (version >= kLevelDataVersionTiles)
            {
                m_pTilesBuildable = new BitArray2D;
                s >> *m_pTilesBuildable;
                m_pTilesSimRoutable = new BitArray2D;
                s >> *m_pTilesSimRoutable;
                m_pTilesWater = new BitArray2D;
                s >> *m_pTilesWater;
            }
            break;
    }

    m_numouterlotinstances = m_numInstances;
}

void ERLevel::Refresh(EFile* pFile)
{
    if (!pFile)
    {
        return;
    }

    DestroyInstancesOriginallyReadByLevel();
    DeallocateSub();
    ERLevel* level = AllocAndLoadLevel(*pFile);

    int i;
    for (i = level->m_numInstances - 1; i >= 0; i--)
    {
        level->m_instances[i]->m_pLevel = NULL;
        AddInstanceToLevelHead(level->m_instances[i]);
        PrepareInstance(level->m_instances[i]);
        level->m_instances[i]->m_instanceFlags |= E_INSTANCE_READBYLEVEL;
    }

    for (i = 0; i < level->m_numRoofs; i++)
    {
        m_roofs[i] = level->m_roofs[i];
        level->m_roofs[i] = NULL;
        m_numRoofs++;
    }

    for (i = 0; i < level->m_numWets; i++)
    {
        m_wets[i] = level->m_wets[i];
        level->m_wets[i] = NULL;
        m_numWets++;
    }

    // POTENTIAL RETAIL BUG: should be level->m_numSorted
    for (i = 0; i < m_numSorted; i++)
    {
        m_sorted[i] = level->m_sorted[i];
        level->m_sorted[i] = NULL;
        m_numSorted++;
    }

    level->m_numRoofs = 0;
    level->m_numWets = 0;
    level->m_numSorted = 0;
    level->m_numInstances = 0;
    level->DelRef();
    m_isFloorLightingCompleted = false;
}

ERLevel* ERLevel::AllocAndLoadLevel(EFile& s)
{
    unsigned int levelDataLen;
    ERLevel* pRLevel;
    unsigned int u32Temp;
    s >> levelDataLen;
    s >> pRLevel;
    s >> u32Temp;
    return pRLevel;
}

void ERLevel::Append(EFile* pFile)
{
    if (!pFile)
    {
        return;
    }

    ERLevel* level = AllocAndLoadLevel(*pFile);

    int i;
    for (i = level->m_numInstances - 1; i >= 0; i--)
    {
        level->m_instances[i]->m_pLevel = NULL;
        AddInstanceToLevelHead(level->m_instances[i]);
        PrepareInstance(level->m_instances[i]);
    }

    for (i = 0; i < level->m_numRoofs; i++)
    {
        m_roofs[m_numRoofs++] = level->m_roofs[i];
        level->m_roofs[i] = NULL;
    }

    for (i = 0; i < level->m_numWets; i++)
    {
        m_wets[m_numWets++] = level->m_wets[i];
        level->m_wets[i] = NULL;
    }

    for (i = 0; i < level->m_numSorted; i++)
    {
        m_sorted[m_numSorted++] = level->m_sorted[i];
        level->m_sorted[i] = NULL;
    }

    level->m_numRoofs = 0;
    level->m_numSorted = 0;
    level->m_numWets = 0;
    level->m_numInstances = 0;
    level->DelRef();
    m_isFloorLightingCompleted = false;
}

void ERLevel::KeepInstances()
{
    for (int i = 0; i < m_numInstances; i++)
    {
        m_instances[i]->m_instanceFlags |= E_INSTANCE_UNKNOWN14;
    }
}

void ERLevel::DestroyInstancesOriginallyReadByLevel()
{
    for (int i = m_numInstances - 1; i >= 0; i--)
    {
        unsigned int flags = m_instances[i]->m_instanceFlags;
        if ((flags & E_INSTANCE_READBYLEVEL) && !(flags & E_INSTANCE_UNKNOWN14))
        {
            m_instances[i]->SafeDelete();
            m_instances[i] = NULL;
        }
    }
}

void ERLevel::Deallocate()
{
    for (int i = m_numInstances - 1; i >= 0; i--)
    {
        m_instances[i]->SafeDelete();
        m_instances[i] = NULL;
    }
    m_numInstances = 0;
    DeallocateMidlotInstances();
    DeallocateSub();
    m_alwaysUpdatePriorityQueue.RemoveAll();
    m_idmap.RemoveAll();
}

void ERLevel::DeallocateSub()
{
    m_shadowCasterList.RemoveAll();
    m_shadowReceiverList.RemoveAll();

    int i;
    for (i = m_numCollisions - 1; i >= 0; i--)
    {
        m_collisions[i]->SafeDelete();
        m_collisions[i] = NULL;
    }
    m_numCollisions = 0;

    for (i = m_numRoofs - 1; i >= 0; i--)
    {
        m_roofs[i]->SafeDelete();
        m_roofs[i] = NULL;
    }
    m_numRoofs = 0;

    for (i = m_numWets - 1; i >= 0; i--)
    {
        m_wets[i]->SafeDelete();
        m_wets[i] = NULL;
    }
    m_numWets = 0;

    for (i = m_numSorted - 1; i >= 0; i--)
    {
        m_sorted[i]->SafeDelete();
        m_sorted[i] = NULL;
    }
    m_numSorted = 0;
}

void ERLevel::DeallocateMidlotInstances()
{
    if (m_bMidLotObjectsCreated)
    {
        for (int i = m_numMidlotInstances - 1; i >= 0; i--)
        {
            m_pMidlotInstances[i]->SafeDelete();
            m_pMidlotInstances[i] = NULL;
        }
    }
    m_numMidlotInstances = 0;
    m_numInstancesWatermark = 0;
}

void ERLevel::InsertInstance(EInstance* pInstance, EInstance*)
{
    AddInstanceToLevel(pInstance);
    PrepareInstance(pInstance);
}

bool ERLevel::IsInstanceListFull() { return m_numInstances >= kMaxInstances; }

void ERLevel::InsertWall(EInstance* pWall, bool drawShadow)
{
    InsertInstance(pWall, NULL);
    if (drawShadow)
    {
        pWall->m_iLevelList = m_outsideWallList.AddTail(pWall);
    }
    else
    {
        pWall->m_iLevelList = NULL;
    }
}

void ERLevel::RemoveWall(EInstance* pWall)
{
    NLIteratorPtrType* i = pWall->m_iLevelList;
    if (i)
    {
        m_outsideWallList.Remove(i);
    }
    pWall->m_iLevelList = NULL;
    RemoveInstance(pWall);
}

void ERLevel::InsertLight(EILight* pLight)
{
    if (pLight->GetLightType() != ePortalLight)
    {
        pLight->m_iLevelList = m_lightList.AddTail(pLight);
        m_lightGrid.SetOutdated(true);
    }
}

void ERLevel::RemoveLight(EILight* pLight)
{
    NLIteratorPtrType* i = m_lightList.Search(pLight);
    if (i)
    {
        m_lightList.Remove(i);
        pLight->m_iLevelList = NULL;
    }
    m_lightGrid.SetOutdated(true);
}

void ERLevel::ValidateInstanceInLevel(EInstance*) {}

void ERLevel::InsertSkydomeInstance(EInstance* pInstance)
{
    ValidateInstanceInLevel(pInstance);
    pInstance->m_pLevel = this;

    for (int i = m_numInstances - 1; i >= m_numSkySubModels; i--)
    {
        m_instances[i + 1] = m_instances[i];
    }
    m_instances[m_numSkySubModels] = pInstance;
    m_numSkySubModels++;
    m_numouterlotinstances++;
    IncrementNumInstances();

    if (pInstance->m_instanceFlags & E_INSTANCE_ALWAYSUPDATE)
    {
        pInstance->m_iAlwaysUpdate =
            m_alwaysUpdatePriorityQueue.Insert(pInstance->GetUpdatePriority(), pInstance, true);
    }
}

void ERLevel::AddInstanceToLevel(EInstance* pInstance)
{
    ValidateInstanceInLevel(pInstance);
    pInstance->m_pLevel = this;
    AddInstanceToRoom(pInstance);

    if (pInstance->m_instanceFlags & E_INSTANCE_SHADOW)
    {
        AddShadowCaster(pInstance);
    }
    else if (!(pInstance->m_instanceFlags & E_INSTANCE_FLOOR))
    {
        if (pInstance->IsWall())
        {
            AddWallInstanceToLevel(pInstance);
        }
        else
        {
            m_instances[m_numInstances] = pInstance;
            IncrementNumInstances();
        }
    }

    if (pInstance->m_instanceFlags & E_INSTANCE_ALWAYSUPDATE)
    {
        pInstance->m_iAlwaysUpdate =
            m_alwaysUpdatePriorityQueue.Insert(pInstance->GetUpdatePriority(), pInstance, true);
    }
}

void ERLevel::AddInstanceToLevelHead(EInstance* pInstance)
{
    ValidateInstanceInLevel(pInstance);
    pInstance->m_pLevel = this;
    AddInstanceToRoom(pInstance);

    if (pInstance->m_instanceFlags & E_INSTANCE_SHADOW)
    {
        pInstance->m_iLevelList = m_shadowCasterList.AddHead(pInstance);
    }
    else if (!(pInstance->m_instanceFlags & E_INSTANCE_FLOOR))
    {
        for (int i = m_numInstances; i >= 1; i--)
        {
            m_instances[i] = m_instances[i - 1];
        }
        m_instances[0] = pInstance;
        IncrementNumInstances();
    }

    if (pInstance->m_instanceFlags & E_INSTANCE_ALWAYSUPDATE)
    {
        pInstance->m_iAlwaysUpdate =
            m_alwaysUpdatePriorityQueue.Insert(pInstance->GetUpdatePriority(), pInstance, true);
    }
}

void ERLevel::AddWallInstanceToLevel(EInstance* pInstance)
{
    if (m_firstWall == -1)
    {
        m_firstWall = m_numInstances;
        m_lastWall = m_numInstances;
        m_instances[m_numInstances] = pInstance;
    }
    else
    {
        int j;
        if (((EIWallPart*)pInstance)->GetWallpaperShader())
        {
            unsigned int res_id = ((EIWallPart*)pInstance)->GetWallpaperShader()->GetResId();
            for (j = m_firstWall; j <= m_lastWall; j++)
            {
                if (((EIWallPart*)m_instances[j])->GetWallpaperShader() &&
                    ((EIWallPart*)m_instances[j])->GetWallpaperShader()->GetResId() == res_id)
                {
                    break;
                }
            }

            if (j < m_lastWall)
            {
                unsigned int model_id = ((EIWallPart*)pInstance)->GetModelId();
                int i;
                for (i = j; i <= m_lastWall; i++)
                {
                    // POTENTIAL RETAIL BUG: should check i
                    if (((EIWallPart*)m_instances[j])->GetWallpaperShader() &&
                        ((EIWallPart*)m_instances[i])->GetWallpaperShader()->GetResId() != res_id)
                    {
                        break;
                    }
                    if (((EIWallPart*)m_instances[i])->GetModelId() == model_id)
                    {
                        break;
                    }
                }
                j = i;
            }
        }
        else
        {
            j = m_firstWall;
        }

        eastl::copy(&m_instances[j], &m_instances[m_numInstances], &m_instances[j] + 1);
        m_instances[j] = pInstance;
        m_lastWall++;
    }

    IncrementNumInstances();
}

void ERLevel::PrepareInstance(EInstance* pInstance)
{
    AddInstanceToIdMap(pInstance);
    pInstance->m_pLevel = this;
    pInstance->AddedToLevel(this);
}

void ERLevel::AddShadowCaster(EInstance* pInstance) { m_shadowCasterList.AddTail(pInstance); }

void ERLevel::RemoveShadowCaster(EInstance* pInstance)
{
    NLIteratorPtrType* iLevelList = m_shadowCasterList.Search(pInstance);
    if (iLevelList)
    {
        m_shadowCasterList.Remove(iLevelList);
    }
}

void ERLevel::AddShadowReceiver(EBaseInstance* pInstance) { m_shadowReceiverList.AddTail(pInstance); }

void ERLevel::RemoveShadowReceiver(EBaseInstance* pInstance)
{
    NLIteratorPtrType* iLevelList = m_shadowReceiverList.Search(pInstance);
    if (iLevelList)
    {
        m_shadowReceiverList.Remove(iLevelList);
    }
}

void ERLevel::AddInstanceToRoom(EInstance* pInstance)
{
    int roomIx = GetRoomIndex(pInstance);
    pInstance->m_levelRoomIx = roomIx;

    if (pInstance->m_instanceFlags & E_INSTANCE_FLOOR)
    {
        m_floorPerRoom[roomIx] = pInstance;
        pInstance->m_iLevelList = NULL;
    }
    else
    {
        if (pInstance->m_instanceFlags & E_INSTANCE_SHADOWCASTER)
        {
            AddShadowCaster(pInstance);
        }
        if (pInstance->m_instanceFlags & E_INSTANCE_SHADOWRECEIVER)
        {
            AddShadowReceiver(pInstance);
        }
        if (pInstance->m_instanceFlags & E_INSTANCE_HASFLOOR)
        {
            pInstance->RegisterFloor();
        }
    }
}

void ERLevel::RemoveInstanceFromRoom(EInstance* pInstance)
{
    int roomIx = pInstance->m_levelRoomIx;
    if (roomIx == -1)
    {
        return;
    }

    E_ASSERT(roomIx >= 0 && roomIx <= m_roomCount);

    int flags = pInstance->m_instanceFlags;
    if (flags & E_INSTANCE_FLOOR)
    {
        m_floorPerRoom[roomIx] = NULL;
    }
    else
    {
        if (flags & E_INSTANCE_SHADOWCASTER)
        {
            RemoveShadowCaster(pInstance);
        }
        if (flags & E_INSTANCE_SHADOWRECEIVER)
        {
            RemoveShadowReceiver(pInstance);
        }
        if (flags & E_INSTANCE_HASFLOOR)
        {
            UnregisterFloorOTDs(pInstance);
        }
    }

    pInstance->m_levelRoomIx = -1;
}

int ERLevel::GetRoomIndex(EInstance* pInstance) const
{
    short unused;
    short roomId;
    pInstance->GetLocationId(unused, roomId);
    if (roomId < 0 || roomId >= m_roomCount)
    {
        return m_roomCount;
    }
    return roomId;
}

void ERLevel::NotifyInstanceMoved(EInstance* pInstance)
{
    int roomId = GetRoomIndex(pInstance);
    int oldRoomId = pInstance->m_levelRoomIx;
    if (roomId != oldRoomId && oldRoomId != -1)
    {
        RefreshRoomAssignment(pInstance);
    }
}

void ERLevel::RebuildShaders()
{
    for (int i = 0; i < m_numInstances; i++)
    {
        m_instances[i]->RebuildShaders();
    }

    for (NLIteratorPtrType* i = m_shadowCasterList.Head(); i; i = ENodeList::Next(i))
    {
        m_shadowCasterList.GetData(i)->RebuildShaders();
    }

    for (int c = 0; c < m_roomCount + 1; c++)
    {
        if (m_floorPerRoom[c])
        {
            m_floorPerRoom[c]->RebuildShaders();
        }
    }
}

void ERLevel::AddInstanceToIdMap(EInstance* pInstance)
{
    if (pInstance->m_instanceId)
    {
        m_idmap.Insert(pInstance->m_instanceId, pInstance, true);
    }
}

void ERLevel::RemoveInstanceFromIdMap(EInstance* pInstance)
{
    if (!pInstance->m_instanceId)
    {
        return;
    }

    EInstance* pMapInstance;
    HTIteratorPtrType* i = m_idmap.FindFirst(pInstance->m_instanceId, &pMapInstance);
    while (i)
    {
        if (pMapInstance == pInstance)
        {
            m_idmap.Remove(i);
            break;
        }
        i = m_idmap.FindNext(i, &pMapInstance);
    }
}

EInstance* ERLevel::FindInstance(unsigned int instanceId)
{
    EInstance* pInstance;
    if (m_idmap.FindFirst(instanceId, &pInstance))
    {
        return pInstance;
    }
    return NULL;
}

HTIteratorPtrType* ERLevel::FindFirstInstance(unsigned int instanceId, EInstance** ppInstance)
{ return m_idmap.FindFirst(instanceId, ppInstance); }

HTIteratorPtrType* ERLevel::FindNextInstance(HTIteratorPtrType* i, EInstance** ppInstance)
{ return m_idmap.FindNext(i, ppInstance); }

EMidLotInstance* ERLevel::FindMidLotInstance(EMidLotInstance::eMidLotObjectType objectType)
{
    for (int i = 0; i < m_numMidlotInstances; i++)
    {
        if (m_pMidlotInstances[i]->GetObjectType() == objectType)
        {
            return m_pMidlotInstances[i];
        }
    }
    return NULL;
}

void ERLevel::GetAllMidLotInstances(EMidLotInstance::eMidLotObjectType objectType,
                                    eastl::vector<EMidLotInstance*, eastl::allocator>& l)
{
    l.clear();
    for (int i = 0; i < m_numMidlotInstances; i++)
    {
        if (m_pMidlotInstances[i] && m_pMidlotInstances[i]->GetObjectType() == objectType)
        {
            l.push_back(m_pMidlotInstances[i]);
        }
    }
}

void ERLevel::Init()
{
    SetRoomCount(0);
    for (int i = 0; i < m_numInstances; i++)
    {
        PrepareInstance(m_instances[i]);
        m_instances[i]->m_instanceFlags |= E_INSTANCE_READBYLEVEL;
        m_instances[i]->Init();
    }

    m_idmap.AutoSizeTable();
    m_orderTableNextNear = 0.0f;
    m_orderTableNextFar = 100.0f;
}

static void UnregisterFloorOTDsFromList(EOrderTableData** ppOTDList, EInstance* pInstance)
{
    EOrderTableData** ppLastOTD = ppOTDList;
    EOrderTableData* pNextOTD;
    for (EOrderTableData* pOTD = *ppOTDList; pOTD; pOTD = pNextOTD)
    {
        pNextOTD = pOTD->pNext;
        if (pOTD->pInstance == pInstance)
        {
            FreeOTD(pOTD);
            *ppLastOTD = pNextOTD;
        }
        else
        {
            ppLastOTD = &pOTD->pNext;
        }
    }
}

void ERLevel::UnregisterFloorOTDs(EInstance* pInstance)
{
    for (int c = 0; c < m_roomCount + 1; c++)
    {
        UnregisterFloorOTDsFromList(&m_floorItemsPerRoom[c], pInstance);
    }
}

void ERLevel::RemoveInstance(EInstance* pInstance)
{
    pInstance->AboutToBeRemovedFromLevel(this);
    if (pInstance->m_iAlwaysUpdate)
    {
        m_alwaysUpdatePriorityQueue.Remove(pInstance->m_iAlwaysUpdate);
        pInstance->m_iAlwaysUpdate = NULL;
    }

    RemoveInstanceFromRoom(pInstance);
    if (pInstance->m_instanceFlags & E_INSTANCE_SHADOW)
    {
        RemoveShadowCaster(pInstance);
    }
    else if (!(pInstance->m_instanceFlags & E_INSTANCE_FLOOR))
    {
        EInstance** pLast = eastl::remove(m_instances, m_instances + m_numInstances, pInstance);
        m_numInstances -= (m_instances + m_numInstances) - pLast;
    }

    RemoveInstanceFromIdMap(pInstance);
    pInstance->m_pLevel = NULL;
    pInstance->RemovedFromLevel(this);
}

void ERLevel::SetBounds(EInstance* pInstance, const EBound3& b)
{
    if (b != pInstance->GetBounds())
    {
        pInstance->m_bPos = b;
        if (pInstance->m_pBoundTreeParent && !b.IsWithin(pInstance->m_pBoundTreeParent->m_b))
        {
            return;
        }
    }
}

void ERLevel::AddBounds(EBound3& total, const EBound3& b, bool& first)
{
    if (first)
    {
        first = false;
        total = b;
    }
    else
    {
        total += b;
    }
}

EBound3 ERLevel::CalcBounds()
{
    EBound3 b = EBound3(EVec3(0.0f));
    bool first = true;
    for (int i = 0; i < m_numInstances; i++)
    {
        AddBounds(b, m_instances[i]->GetBounds(), first);
    }
    return b;
}

void ERLevel::Update()
{
    unsigned int currentPri = 0;
    EInstance* pInst;
    RBIteratorPtrType* iAlways = m_alwaysUpdatePriorityQueue.Head();

    while (true)
    {
        while (iAlways && TRedBlackTree<unsigned int, EInstance*>::GetKey(iAlways) == currentPri)
        {
            pInst = TRedBlackTree<unsigned int, EInstance*>::GetValue(iAlways);
            RBIteratorPtrType* iNext = ERedBlackTree::Next(iAlways);
            if (!(pInst->m_instanceFlags & E_INSTANCE_NOUPDATE))
            {
                pInst->Update();
            }
            iAlways = iNext;
        }

        if (!iAlways)
        {
            break;
        }

        currentPri = TRedBlackTree<unsigned int, EInstance*>::GetKey(iAlways);
    }

    for (int i = 0; i < m_numMidlotInstances; i++)
    {
        m_pMidlotInstances[i]->Update();
    }

    m_WallPostCollection.Update();
    if (m_numMidlotInstances)
    {
        TreeBranchManager::GetManager()->Update();
    }

    for (int i = 0; i < m_numInstances; i++)
    {
        m_instances[i]->DoAnimation();
    }

    TreeManager::GetManager()->Update();
    for (int i = 0; i < m_numMidlotInstances; i++)
    {
        m_pMidlotInstances[i]->DoAnimation();
    }
    if (m_numMidlotInstances)
    {
        TreeBranchManager::GetManager()->DoAnimation();
    }
}

void ERLevel::UpdateLightingEtc()
{
    m_lightGrid.Update(m_lightList, m_instances, m_numInstances, m_roomCount);
    UpdatePerRoomData();
}

static const float kNumOrderTableBuckets = 46.0f;
static const float kNoOccludeHeight = -100.0f;
static const float kMaxFadingMidLotSize = 10.0f;
static const float kNearClipFadeRate = 4.0f;
static const float kFadeOutRate = 2.0f;
static const float kFadeInRate = 3.0f;
static const float kFrontPlaneInstantRampTime = 10.0f;
static const float kPyramidInstantRampTime = 100000000.0f;

void ERLevel::Draw(ERC* prc)
{
    UpdateLightingEtc();
    m_dd.m_DOFBackgroundRendered = false;

    Room* room = GetRoomManager()->GetRoom(Room::kOutsideRoomID);
    if (room)
    {
        s_outsidePointLightDimmer = room->GetPointLightDimmer();
    }

    EvaluateFloorLights(m_lightGrid, Room::kOutsideRoomID, s_outsideAmbient, s_outsideDiffuse);
    E3DWindow* pWin = EWindow::GetCurrent3DWindow();
    g_pRC = prc;

    int nIndexOfStrongestDirectional =
        m_lightGrid.GetRoomData(Room::kOutsideRoomID)->GetStrongestDirectionalLightIndex();
    if (nIndexOfStrongestDirectional >= 0)
    {
        const ELightGrid::LightData& ld =
            m_lightGrid.GetRoomData(Room::kOutsideRoomID)->m_directional[nIndexOfStrongestDirectional];
        m_dd.Setup(prc, pWin, ld.m_position);
    }
    else
    {
        EVec3 lightDir(0.0f, 0.0f, 1.0f);
        m_dd.Setup(prc, pWin, lightDir);
    }

    m_orderTableFar = m_orderTableNextFar;
    float bucketRange = m_orderTableNextFar - m_orderTableNextNear;
    if (bucketRange <= 0.0f)
    {
        bucketRange = 0.01f;
    }
    m_orderTableOneOverBucketSize = kNumOrderTableBuckets / bucketRange;
    m_orderTableNextNear = 9999999.0f;
    m_orderTableNextFar = -9999999.0f;

    m_fillingOrderTable = true;
    m_raycastThisFrame = 0;
    m_raycastDelayed = m_raycastThrottled;
    m_raycastThrottled = 0;
    GetWeatherManager()->Draw(prc);

    int i;
    const EVec3& pos = pWin->GetLookPos();
    EVec3 dir(pWin->GetLookDir());

    for (int c = 0; c < m_roomCount; c++)
    {
        EIFloor* pfloor = (EIFloor*)m_floorPerRoom[c];
        if (!pfloor)
        {
            continue;
        }

        if (c == Room::kOutsideRoomID)
        {
            if (_globals.Cheats.m_enableUnevenTerrain)
            {
                pfloor->m_isCulled = true;
            }
            else
            {
                pfloor->m_isCulled = false;
            }
            pfloor->m_occludeHeight = kNoOccludeHeight;
            continue;
        }

        if (pfloor->VisibilityTest(*m_dd.pWin) == E_VIS_CULLED)
        {
            pfloor->m_isCulled = true;
            continue;
        }

        pfloor->m_isCulled = false;
        EBound3 bounds(pfloor->GetBounds());
        EVec3 delta1;
        EVec3 delta2;
        delta1 = bounds.vMin - pos;
        delta2 = bounds.vMax - pos;

        float dx;
        if (fabsf(delta1.x) < fabsf(delta2.x))
        {
            dx = delta1.x;
        }
        else
        {
            dx = delta2.x;
        }

        float dy;
        if (fabsf(delta1.y) < fabsf(delta2.y))
        {
            dy = delta1.y;
        }
        else
        {
            dy = delta2.y;
        }

        float dist = dx * dx + dy * dy;
        if (dist < indoorObjectCullDistanceSq)
        {
            pfloor->m_occludeHeight = kNoOccludeHeight;
            continue;
        }

        float len1;
        float len2;
        if (fabsf(dir.x) > fabsf(dir.y))
        {
            if (fabsf(delta1.x) < fabsf(delta2.x))
            {
                len1 = delta1.x;
                len2 = delta2.x;
            }
            else
            {
                len1 = delta2.x;
                len2 = delta1.x;
            }
        }
        else
        {
            if (fabsf(delta1.y) < fabsf(delta2.y))
            {
                len1 = delta1.y;
                len2 = delta2.y;
            }
            else
            {
                len1 = delta2.y;
                len2 = delta1.y;
            }
        }

        float height = 3.0f - pos.z;
        pfloor->m_occludeHeight = len2 / len1 * height + pos.z;
    }

    m_numVisibleInstances = 0;
    int c;
    cXObject* pObj;
    for (i = m_numouterlotinstances; i < m_numInstances; i++)
    {
        EInstance* pInstance = m_instances[i];
        ISimInstance* psimInstance = NULL;
        if (pInstance->m_instanceFlags & E_INSTANCE_SIM)
        {
            psimInstance = (ISimInstance*)pInstance;
        }

        if (psimInstance && (pObj = psimInstance->GetXOb()) != NULL)
        {
            if (pObj->IsRoof())
            {
                if (_globals.m_drawTransparentObjects != eDrawTransparentObjects_none)
                {
                    continue;
                }
            }
            else if ((pObj->IsStructure() || pObj->IsWindow() || pObj->IsHutObject()) &&
                     _globals.m_drawTransparentObjects == eDrawTransparentObjects_hut_objects)
            {
                continue;
            }
        }

        pInstance->m_visFlags = pInstance->m_shouldCull ? pInstance->VisibilityTest(*m_dd.pWin) : 0;
        if ((!pInstance->m_shouldCull || !(pInstance->m_visFlags & E_VIS_CULLED)) && !ObjectShouldBeOccluded(pInstance))
        {
            m_visibleInstances[m_numVisibleInstances] = pInstance;
            m_numVisibleInstances++;

            if (!pInstance->m_shouldFrontPlaneFade)
            {
                continue;
            }

            EBound3 bbox(pInstance->GetBounds());
            if (psimInstance && !psimInstance->GetIsPerson())
            {
                float zHeight = psimInstance->GetAdjDrawMatrix()[3].z;
                bbox.vMin.z += zHeight;
                bbox.vMax.z += zHeight;
            }

            if (bbox.vMax.z < 1.0f)
            {
                pInstance->m_visFlags &= ~(E_VIS_FADE | E_VIS_NEARCLIP);
            }

            float rampTime;
            if (pInstance->m_shouldFrontPlaneFade == eFrontPlaneFadeSmooth)
            {
                rampTime = _dt;
            }
            else
            {
                rampTime = kFrontPlaneInstantRampTime;
            }

            float alphaMin = 0.0f;
            if (pInstance->m_visFlags == 0 && pInstance->m_shouldInterestFade == 1 &&
                bbox.vMax.z > g_pyramidFade.GetExcludeFromFadeHeight() &&
                !g_pyramidFade.IsOutsideFadeVolume(pInstance, bbox))
            {
                pInstance->m_visFlags |= E_VIS_FADE;
                alphaMin = g_pyramidFade.GetAlphaMin();
                if (g_pyramidFade.GetInstantFade() == true)
                {
                    rampTime = kPyramidInstantRampTime;
                }
            }

            if (pInstance->m_visFlags & E_VIS_NEARCLIP)
            {
                pInstance->SetInstAlpha(pInstance->GetInstAlpha() - kNearClipFadeRate * rampTime);
            }
            else if (pInstance->m_visFlags & E_VIS_FADE)
            {
                float a = pInstance->GetInstAlpha() - kFadeOutRate * rampTime;
                if (a < alphaMin)
                {
                    a = alphaMin;
                }
                pInstance->SetInstAlpha(a);
            }
            else if (pInstance->GetInstAlpha() < 1.0f)
            {
                pInstance->SetInstAlpha(pInstance->GetInstAlpha() + kFadeInRate * rampTime);
            }
        }
    }

    for (i = 0; i < m_numSkySubModels; i++)
    {
        m_instances[i]->DoLightingCalculation();
    }
    for (i = 0; i < m_numVisibleInstances; i++)
    {
        m_visibleInstances[i]->DoLightingCalculation();
    }

    prc->Stencil(E_STENCILWRITE_COLOR_ALPHA, E_STENCILTEST_NONE, 0);
    if (m_numSkySubModels > 0)
    {
        for (i = 0; i < m_numSkySubModels; i++)
        {
            m_instances[i]->Draw(m_dd);
        }
        DrawOrderTable();
    }

    int maxReflectionSubModels = m_numSkySubModels + m_numReflectionSubModels;
    m_fillingOrderTable = true;
    for (i = maxReflectionSubModels; i < m_numouterlotinstances; i++)
    {
        EInstance* pInstance = m_instances[i];
        pInstance->m_visFlags = pInstance->VisibilityTest(*m_dd.pWin);
    }

    for (i = maxReflectionSubModels; i < m_numouterlotinstances; i++)
    {
        EInstance* pInstance = m_instances[i];
        if (pInstance->m_visFlags & E_VIS_CULLED)
        {
            continue;
        }

        pInstance->Draw(m_dd);
#if defined(EA_PLATFORM_PS2)
        EPs2Shader::m_extraGeometryModes = 0;
#endif
    }

    for (c = 0; c < m_numRoofs; c++)
    {
        EIStaticSubModel* roof = m_roofs[c];
        const EBound3& bbox = roof->GetBounds();
        unsigned int visFlags = m_dd.pWin->Test(bbox);
        if (!(visFlags & E_VIS_CULLED))
        {
            float instAlpha = roof->GetInstAlpha();
            if (visFlags & E_VIS_NEARCLIP)
            {
                roof->SetInstAlpha(instAlpha - kNearClipFadeRate * _dt);
            }
            else if ((visFlags & E_VIS_FADE) || g_lineFade.IsLineIntersected(bbox) ||
                     g_lineFade.IsInterestPointInside2D(bbox))
            {
                roof->SetInstAlpha(instAlpha - kFadeOutRate * _dt);
            }
            else if (instAlpha < 1.0f)
            {
                roof->SetInstAlpha(instAlpha + kFadeInRate * _dt);
            }

            EBoundSphere& bsphere = roof->GetBoundSphere();
            for (int k = 0; k < 2; k++)
            {
                if (pos[k] < bbox.vMin[k])
                {
                    bsphere.vCenter[k] = bbox.vMin[k];
                }
                else if (pos[k] > bbox.vMax[k])
                {
                    bsphere.vCenter[k] = bbox.vMax[k];
                }
                else
                {
                    bsphere.vCenter[k] = pos[k];
                }
            }

            roof->Draw(m_dd);
        }
    }

    for (i = 0; i < m_numVisibleInstances; i++)
    {
        float instAlpha = m_visibleInstances[i]->GetInstAlpha();
        if (instAlpha != 0.0f)
        {
            m_visibleInstances[i]->Draw(m_dd);
        }
    }

    m_numVisibleMidlotInstances = 0;
    for (i = 0; i < m_numMidlotInstances; i++)
    {
        EMidLotInstance* pMidInst = m_pMidlotInstances[i];
        pMidInst->m_visFlags = pMidInst->VisibilityTest(*m_dd.pWin);

        float rampTime;
        if (pMidInst->ShouldFrontPlaneFade() == eFrontPlaneFadeSmooth)
        {
            rampTime = _dt;
        }
        else
        {
            rampTime = kFrontPlaneInstantRampTime;
        }

        float alphaMin = 0.0f;
        const EBound3& bbox = pMidInst->GetBounds();
        if (!_globals.Cheats.m_enableMidFadeFlags &&
            (bbox.Width() > kMaxFadingMidLotSize || bbox.Height() > kMaxFadingMidLotSize ||
             bbox.Depth() > kMaxFadingMidLotSize) &&
            pMidInst->GetObjectType() != EMidLotInstance::kPostEarthquakeOnly)
        {
            pMidInst->m_visFlags = 0;
        }

        if (pMidInst->m_visFlags & E_VIS_CULLED)
        {
            continue;
        }

        bool bDoInterestFade = false;
        if (pMidInst->ShouldInterestFade() && pMidInst->m_visFlags != E_VIS_CULLED &&
            bbox.vMax.z > g_pyramidFade.GetExcludeFromFadeHeight() &&
            !g_pyramidFade.IsOutsideFadeVolume((EInstance*)PyramidFade::kMidLotInstance, bbox))
        {
            bDoInterestFade = true;
            pMidInst->m_visFlags |= E_VIS_FADE;
            alphaMin = g_pyramidFade.GetAlphaMin();
            if (g_pyramidFade.GetInstantFade() == true)
            {
                rampTime = kPyramidInstantRampTime;
            }
        }

        if (pMidInst->ShouldFrontPlaneFade())
        {
            float instAlpha = pMidInst->GetInstAlpha();
            unsigned int visFlags = pMidInst->m_visFlags;
            if (visFlags & E_VIS_NEARCLIP)
            {
                pMidInst->SetInstAlpha(instAlpha - kNearClipFadeRate * rampTime);
            }
            else if (visFlags & E_VIS_FADE)
            {
                float a = instAlpha - kFadeOutRate * rampTime;
                if (a < alphaMin)
                {
                    a = alphaMin;
                }
                pMidInst->SetInstAlpha(a);
            }
            else if (instAlpha < 1.0f)
            {
                pMidInst->SetInstAlpha(instAlpha + kFadeInRate * rampTime);
            }
        }
        else if (bDoInterestFade)
        {
            float a = pMidInst->GetInstAlpha() - kFadeOutRate * rampTime;
            if (a < alphaMin)
            {
                a = alphaMin;
            }
            pMidInst->SetInstAlpha(a);
        }
        else
        {
            pMidInst->SetInstAlpha(1.0f);
        }

        float instAlpha = pMidInst->GetInstAlpha();
        if (instAlpha != 0.0f)
        {
            m_numVisibleMidlotInstances++;
            pMidInst->Draw(prc);
        }
    }

    if (m_numMidlotInstances)
    {
        TreeBranchManager::GetManager()->Draw(prc);
    }

    for (c = 0; c < m_WallPostCollection.m_DataSize; c++)
    {
        WallPostInstance* pWpi = m_WallPostCollection.m_Data[c];
        if (!pWpi)
        {
            continue;
        }

        if (pWpi->m_pObject && pWpi->m_pObject->GetISimInstance())
        {
            pWpi->m_mOrient[3].z = pWpi->m_pObject->GetISimInstance()->GetAdjDrawMatrix()[3].z;
        }

        unsigned int visFlags = pWpi->VisibilityTest(*m_dd.pWin);
        float rampTime = _dt;
        float alphaMin = 0.0f;
        const EBound3& bbox = pWpi->GetBounds();
        if (visFlags & E_VIS_CULLED)
        {
            continue;
        }

        if (visFlags == 0 && bbox.vMax.z > g_pyramidFade.GetExcludeFromFadeHeight() &&
            !g_pyramidFade.IsOutsideFadeVolume((EInstance*)PyramidFade::kMidLotInstance, bbox))
        {
            visFlags |= E_VIS_FADE;
            alphaMin = g_pyramidFade.GetAlphaMin();
            if (g_pyramidFade.GetInstantFade() == true)
            {
                rampTime = kPyramidInstantRampTime;
            }
        }

        float instAlpha = pWpi->GetInstAlpha();
        if (visFlags & E_VIS_NEARCLIP)
        {
            pWpi->SetInstAlpha(instAlpha - kNearClipFadeRate * rampTime);
        }
        else if (visFlags & E_VIS_FADE)
        {
            float a = instAlpha - kFadeOutRate * rampTime;
            if (a < alphaMin)
            {
                a = alphaMin;
            }
            pWpi->SetInstAlpha(a);
        }
        else if (instAlpha < 1.0f)
        {
            pWpi->SetInstAlpha(instAlpha + kFadeInRate * rampTime);
        }

        if (pWpi->GetInstAlpha() != 0.0f)
        {
            pWpi->Draw(prc);
        }
    }

#if defined(EA_PLATFORM_REVOLUTION)
    if (m_bShadowMapReadyToUse)
    {
        _ngcRenderer.UseShadowTexture(true);
        DrawOuterLotInstancesWithShadow(maxReflectionSubModels, false);
        DrawInstancesWithShadow(m_shadowReceiverList);
        _ngcRenderer.UseShadowTexture(false);
    }
#else
    DrawShadowCasters(m_shadowCasterList, maxReflectionSubModels, false);
#endif

    while (m_houseObjectList)
    {
        EOrderTableData* next = m_houseObjectList->pNext;
        InsertInOrderTable(*m_houseObjectList);
        m_houseObjectList = next;
    }

    if (_globals._pCurHouse && GetWeatherManager()->IsRaining())
    {
        for (int c = 0; c < 1; c++)
        {
            EIFloor* pfloor = (EIFloor*)m_floorPerRoom[c];
            if (pfloor && !pfloor->m_isCulled)
            {
                pfloor->m_isCeilingDrawPass = false;
                pfloor->DrawStencil(m_dd, 1);
            }
        }
        prc->Stencil(E_STENCILWRITE_COLOR_ALPHA, E_STENCILTEST_NONE, 0);
    }

    EVec3 color(m_lightGrid.GetRoomData(Room::kOutsideRoomID)->m_ambient.m_color);
    float max = color.x;
    if (max < color.y)
    {
        max = color.y;
    }
    if (max < color.z)
    {
        max = color.z;
    }

    // RETAIL BUG: a black room ambient (night) makes max 0: 1 / 0 is infinity and every channel
    // 0 * inf = NaN, which the particle colours convert to INT_MIN.
    max = 1.0f / max;
    color *= max;
    Effects::EffectsManager::GetSingleton()->SetAmbientColor(color);
    if (EInstance::GetContext() == 0)
    {
        Effects::EffectsManager::GetSingleton()->Update(_gamedt);
    }

    GameEffectsManager::GetSingleton()->PreRender();
    SequenceManager::GetSingleton()->RenderSequence(prc);

    m_fillingOrderTable = false;
    DrawOrderTableSlot(m_floorItemsPerRoom[m_roomCount]);
    DrawOrderTable();
#if defined(EA_PLATFORM_PS2)
    _ps2Gfx.DrawAlphaPlane(prc);
#endif
}

bool ERLevel::ObjectShouldBeOccluded(EInstance* inst)
{
    bool ret = false;
    short locID;
    short lightLocID1;
    short lightLocID2 = 0;
    EIFloor* pfloor;

    inst->GetLocationId(locID, lightLocID1);
    if (locID < 0)
    {
        return true;
    }

    if (lightLocID1 < 1)
    {
        return false;
    }

    if (inst->m_isLitFromBothSides)
    {
        inst->GetOtherSide(locID, lightLocID2);
        if (lightLocID2 < 1)
        {
            return false;
        }
    }

    for (int i = 0; i < 2; i++)
    {
        if (i == 0)
        {
            locID = lightLocID1;
        }
        else if (inst->m_isLitFromBothSides)
        {
            locID = lightLocID2;
        }
        else
        {
            return ret;
        }

        pfloor = (EIFloor*)m_floorPerRoom[locID];
        if (!pfloor)
        {
            return false;
        }

        EBound3 bound(inst->GetBounds());
        if (bound.vMax.z < pfloor->m_occludeHeight)
        {
            ret = true;
        }
    }

    return false;
}

#if defined(EA_PLATFORM_REVOLUTION)
void ERLevel::DrawToShadowMap(ERC* prc)
{
    m_bShadowMapReadyToUse = false;
    ESimsCam* pCam = _gd.GetPlayerCamera();
    E3DWindow* pWin = pCam ? pCam->GetWin() : NULL;
    if (!pWin)
    {
        return;
    }

    ESim* pSelectedSim = NULL;
    if (_globals._pSelectedSim && _globals._pSelectedSim->GetPerson())
    {
        pSelectedSim = _globals._pSelectedSim->GetPerson()->GetESimPerson();
    }
    if (!pSelectedSim)
    {
        return;
    }

    EBoundSphere bndSphere;
    bool bCalcedSphere = false;
    for (NLIteratorPtrType* simIterator = m_shadowCasterList.Head(); simIterator;
         simIterator = ENodeList::Next(simIterator))
    {
        EInstance* firstSimInstance = TNodeList<EInstance*>::GetData(simIterator);
        if (!firstSimInstance || firstSimInstance != (EInstance*)pSelectedSim->GetShadow())
        {
            continue;
        }

        firstSimInstance->GetBoundSphere(bndSphere);
        static EVec3 vLookAt;
        static EVec3 vPosition;
        float rot;
        float tilt;
        float zoom;
        pCam->GetActualParams(vLookAt, vPosition, zoom, rot, tilt);

        bndSphere.vCenter = vLookAt;
        bndSphere.radius *= 6.0f + 18.0f * pCam->GetActualZoomRatio();
        bCalcedSphere = true;
        break;
    }

    if (!bCalcedSphere)
    {
        return;
    }

    m_bShadowMapReadyToUse = true;
    int nIndexOfStrongestDirectional =
        m_lightGrid.GetRoomData(Room::kOutsideRoomID)->GetStrongestDirectionalLightIndex();
    if (nIndexOfStrongestDirectional >= 0)
    {
        const ELightGrid::LightData& ld =
            m_lightGrid.GetRoomData(Room::kOutsideRoomID)->m_directional[nIndexOfStrongestDirectional];
        m_dd.Setup(prc, pWin, ld.m_position);
    }
    else
    {
        EVec3 lightDir(0.0f, 0.0f, 1.0f);
        m_dd.Setup(prc, pWin, lightDir);
    }

    PreDrawShadows(bndSphere);
    for (NLIteratorPtrType* iSimShadows = m_shadowCasterList.Head(); iSimShadows;
         iSimShadows = ENodeList::Next(iSimShadows))
    {
        EInstance* pInstance = TNodeList<EInstance*>::GetData(iSimShadows);
        DrawInstanceToShadowTexture(pInstance, true);
    }
    PostDrawShadows();
}
#endif

static float ShadowFindProjPlane(const EBoundSphere& bSphere, const EVec3& vLightPos, float maxSize)
{
    EVec3 toSphere = bSphere.vCenter - vLightPos;
    float separation = toSphere.Mag();
    float sinTheta = bSphere.radius / separation;
    float cosTheta = fastsqrtf(1.0f - sinTheta * sinTheta);
    return maxSize * (separation * cosTheta) / (2.0f * bSphere.radius);
}

void ShadowCalculatePlane(ShadowPlane* plane,
                          float width,
                          float height,
                          EVec3& lightPos,
                          EVec3& lightDir,
                          EVec3& lightUp,
                          float dist)
{
    plane->centre = lightPos + lightDir * dist;
    plane->normal = lightDir * -1.0f;
    float ip = plane->centre * plane->normal;
    float planescale = 1.0f / ip;
    plane->equation = plane->normal * planescale;
    plane->centre *= -1.0f;
    plane->upVector = lightUp;

    EMat4 m;
    float a = plane->equation[0];
    float b = plane->equation[1];
    float c = plane->equation[2];
    float x = lightPos[0];
    float y = lightPos[1];
    float z = lightPos[2];
    float d = 1.0f - (a * x + b * y + c * z);

    m[0][0] = a * x + d;
    m[1][0] = b * x;
    m[2][0] = c * x;
    m[3][0] = -x;
    m[0][1] = a * y;
    m[1][1] = b * y + d;
    m[2][1] = c * y;
    m[3][1] = -y;
    m[0][2] = a * z;
    m[1][2] = b * z;
    m[2][2] = c * z + d;
    m[3][2] = -z;
    m[0][3] = a;
    m[1][3] = b;
    m[2][3] = c;
    m[3][3] = d - 1.0f;

    plane->dropShadow = m;
    EMat4 trans;
    trans.Translate(plane->centre);
    EVec4 unit(0.0f, 0.0f, 0.0f, 1.0f);

    EMat4 planeCoords;
    planeCoords.Id();
    planeCoords[0] = plane->normal / plane->upVector;
    planeCoords[0].Normalize();
    planeCoords[1] = plane->upVector;
    planeCoords[2] = plane->normal;
    planeCoords[3] = unit;
    planeCoords.Transpose();

    plane->dropShadow = plane->dropShadow * trans;
    plane->dropShadow = plane->dropShadow * planeCoords;

    EMat4 scale;
    scale.Id();
    scale[0][0] = 1.0f / width;
    scale[1][1] = 1.0f / height;
    plane->dropShadow = plane->dropShadow * scale;

    EVec4 offset(0.5f, 0.5f, 1.0f, 0.0f);
    trans.Translate(offset);
    plane->dropShadow = plane->dropShadow * trans;
}

static const float kShadowNearPlane = 1.0f;
static const float kShadowFarPlane = 16777216.0f;

void ERLevel::ShadowSetup(EVec3 lightPos, EBoundSphere bSphere, ERC*)
{
    EVec3 lightDir;
    lightDir = bSphere.vCenter - lightPos;
    lightDir.Normalize();
    float lightScreenZ = ShadowFindProjPlane(bSphere, lightPos, 1.9f);

    {
        EMat4 lightProj;
        lightProj.Id();
        lightProj[0][0] = lightScreenZ;
        lightProj[1][1] = lightScreenZ;
        lightProj[2][3] = -1.0f;
        lightProj[3][3] = 0.0f;
#if defined(EA_PLATFORM_REVOLUTION)
        lightProj[2][2] = -kShadowNearPlane / (kShadowFarPlane - kShadowNearPlane);
        lightProj[3][2] = -kShadowFarPlane * kShadowNearPlane / (kShadowFarPlane - kShadowNearPlane);
#else
        lightProj[2][2] = -(kShadowFarPlane + kShadowNearPlane) / (kShadowFarPlane - kShadowNearPlane);
        lightProj[3][2] = -2.0f * kShadowFarPlane * kShadowNearPlane / (kShadowFarPlane - kShadowNearPlane);
#endif

        m_shadowWin.m_nearPlane = kShadowNearPlane;
        m_shadowWin.m_fadePlane = kShadowNearPlane;
        m_shadowWin.m_farPlane = kShadowFarPlane;
        m_shadowWin.m_mProjection = lightProj;
        m_shadowWin.ProjectionMatrixChanged();
    }

    EVec3 lightUp;
    {
        EVec3 arbitrary(1.0f, 0.0f, 0.0f);
        EVec3 lightX = lightDir / arbitrary;
        lightX.Normalize();
        lightUp = lightDir / lightX;
        lightUp.Normalize();
    }

    EMat4 shadowLightWorldView;
    shadowLightWorldView.LookAt(lightPos, bSphere.vCenter, lightUp);
    m_shadowWin.SetLookAt(shadowLightWorldView);
    m_dd.m_pmCurrViewMatrix = &m_dd.m_mShadowView;

    ShadowPlane plane;
    ShadowCalculatePlane(&plane, -2.0f, -2.0f, lightPos, lightDir, lightUp, lightScreenZ);
    m_shadowMatrix = plane.dropShadow;
}

#if !defined(EA_PLATFORM_REVOLUTION)
static const int kShadowMapSize = 256;

void ERLevel::DrawShadowCasters(const TNodeList<EInstance*>& list,
                                int maxReflectionSubModels,
                                bool skipOuterLotFrustumCulling)
{
    ESim* pSelectedSim = NULL;
    if (_globals._pSelectedSim && _globals._pSelectedSim->GetPerson())
    {
        pSelectedSim = _globals._pSelectedSim->GetPerson()->GetESimPerson();
    }
    if (!pSelectedSim)
    {
        return;
    }

    ERenderSurfaceDef rsd;
    rsd.xsize = kShadowMapSize;
    rsd.ysize = kShadowMapSize;
    rsd.flags = E_RSD_CLEAR | E_RSD_UNKNOWN8;
    rsd.format = E_RSD_FORMAT_16BIT;
    rsd.bgColor = EVec3(0.0f);
#if defined(EA_PLATFORM_PS2)
    _ps2Gfx.m_pShadowMapRenderSurface = _pGfx->CreateRenderSurface(rsd);
#else
#error "Create the shadow map surface here; GetShadowMapRenderSurface must return it, and NULL once it is destroyed"
#error "Override EGraphics::GetShadowMapTexture to return the texture of the shadow map surface"
#error "Override EShader::SelectForShadowMask to draw the shadow casters in plain white"
#error "Make ERC::TextureMatrix take E_TCSRC_POSITION as world positions, which the shadow matrix expects"
#endif

    for (NLIteratorPtrType* iShadow = list.Head(); iShadow; iShadow = ENodeList::Next(iShadow))
    {
        EInstance* pInstance = TNodeList<EInstance*>::GetData(iShadow);
        if (!pInstance || pInstance != (EInstance*)pSelectedSim->GetShadow())
        {
            continue;
        }

        if (DrawInstanceToShadowTexture(pInstance, true))
        {
            DrawOuterLotInstancesWithShadow(maxReflectionSubModels, skipOuterLotFrustumCulling);
            DrawInstancesWithShadow(m_shadowReceiverList);
        }
    }

#if defined(EA_PLATFORM_PS2)
    _pGfx->Destroy(_ps2Gfx.m_pShadowMapRenderSurface);
#else
    _pGfx->Destroy(_pGfx->GetShadowMapRenderSurface());
    m_dd.DirtyLights();
    m_dd.DirtyModelMatrix();
    m_dd.DirtyViewMatrix();
#endif
}
#endif

static const float kShadowLightDistance = 1000.0f;

inline void ERLevel::PreDrawShadows(const EBoundSphere& bndSphere)
{
    float elongation_correction = 0.4f;
    EVec3 lightDir(0.0f, 0.0f, 1.0f);

    int nIndexOfStrongestDirectional =
        m_lightGrid.GetRoomData(Room::kOutsideRoomID)->GetStrongestDirectionalLightIndex();
    if (nIndexOfStrongestDirectional >= 0)
    {
        lightDir =
            m_lightGrid.GetRoomData(Room::kOutsideRoomID)->m_directional[nIndexOfStrongestDirectional].m_position;
    }

    lightDir.z -= elongation_correction;
    lightDir.Normalize();
    m_shadowLightPos = bndSphere.vCenter - lightDir * kShadowLightDistance;
    m_shadowLightCasterDist = kShadowLightDistance * kShadowLightDistance;

    ShadowSetup(m_shadowLightPos, bndSphere, m_dd.prc);
#if defined(EA_PLATFORM_PS2)
    m_shadowWin.SetRenderSurface(_ps2Gfx.m_pShadowMapRenderSurface, EWindow::kDefaultRenderSurface);
#elif !defined(EA_PLATFORM_REVOLUTION)
    ERenderSurface* pRenderSurface = _pGfx->GetShadowMapRenderSurface();
    m_shadowWin.SetRenderSurface(pRenderSurface, EWindow::kDefaultRenderSurface);
#endif
    m_shadowWin.Select(m_dd.prc);

#if defined(EA_PLATFORM_PS2)
    TRect<float> rect(1.0f, 1.0f, _ps2Gfx.m_pShadowMapRenderSurface->GetXSize() - 2.0f,
                      _ps2Gfx.m_pShadowMapRenderSurface->GetYSize() - 2.0f);
    m_dd.prc->Scissor(&rect);
    m_dd.prc->Stencil(E_STENCILWRITE_COLOR_ALPHA, E_STENCILTEST_INVDSTALPHA, 1);
#else
    m_dd.prc->ZTest(false, E_ZTEST_LEQUAL, 0, 0);
    m_dd.prc->SetBlendMode(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_SRC, E_BLEND_DST, 0.0f, 0);
#if defined(EA_PLATFORM_REVOLUTION)
    _ngcGfx.PrepareFrameBufferToRenderShadow(m_dd.prc);
#else
    TRect<float> rect(1.0f, 1.0f, pRenderSurface->GetXSize() - 2.0f, pRenderSurface->GetYSize() - 2.0f);
    m_dd.prc->Scissor(&rect);
#endif
    m_dd.prc->DisableGeometryModes(E_GEOMETRY_LIGHTING);
    m_dd.prc->EnableGeometryModes(E_GEOMETRY_SHADOW | E_GEOMETRY_CULLFRONT);
#endif
}

void ERLevel::PostDrawShadows()
{
#if defined(EA_PLATFORM_PS2)
    m_dd.prc->Stencil(E_STENCILWRITE_COLOR_ALPHA, E_STENCILTEST_NONE, 0);
    m_dd.pWin->Select(m_dd.prc);
    m_dd.prc->SetAlpha(1.0f);
#else
#if defined(EA_PLATFORM_REVOLUTION)
    _ngcGfx.CopyFrameBufferToShadowTexture(m_dd.prc);
#else
    m_dd.pWin->Select(m_dd.prc);
#endif
    m_dd.prc->DisableGeometryModes(E_GEOMETRY_SHADOW | E_GEOMETRY_CULLFRONT);
    m_dd.prc->EnableGeometryModes(E_GEOMETRY_LIGHTING);
#endif
}

#if defined(EA_PLATFORM_REVOLUTION)
static const float kOuterLotShadowAlphaBias = 0.2f;
#else
static const float kOuterLotShadowAlphaBias = 0.3f;
#endif

inline void ERLevel::DrawOuterLotInstancesWithShadow(int maxReflectionSubModels, bool skipOuterLotFrustumCulling)
{
    m_dd.prc->AlphaTest(false, E_ALPHATEST_GEQUAL, 0.5f, 0);
    m_dd.prc->ZTest(true, E_ZTEST_LEQUAL, 1, 0);
    m_dd.prc->EnableRasterModes(E_RASTER_ALPHABLEND | E_RASTER_TEXTURE, 0);

    float shadowAlpha = m_sunShadowIntensity;
    shadowAlpha += kOuterLotShadowAlphaBias;

    for (int i = maxReflectionSubModels; i < m_numouterlotinstances; i++)
    {
        EInstance* pInstance = m_instances[i];
        if (skipOuterLotFrustumCulling || !(pInstance->m_visFlags & E_VIS_CULLED))
        {
            EIStaticSubModel* pStaticSubModel = pInstance->GetStaticSubModel();
            if (pStaticSubModel)
            {
                pStaticSubModel->DrawWithShadow(m_dd, m_shadowMatrix, &m_shadowWin, shadowAlpha);
            }
        }
    }

    m_dd.prc->ZTest(true, E_ZTEST_LEQUAL, 0, 0);
}

void ERLevel::DrawInstancesWithShadow(const TNodeList<EBaseInstance*>& list)
{
#if !defined(EA_PLATFORM_PS2)
    m_dd.prc->AlphaTest(false, E_ALPHATEST_GEQUAL, 0.5f, 0);
    m_dd.prc->ZTest(true, E_ZTEST_LEQUAL, 1, 0);
    m_dd.prc->EnableRasterModes(E_RASTER_ALPHABLEND | E_RASTER_TEXTURE, 0);

    float shadowAlpha = m_sunShadowIntensity;
    shadowAlpha += 0.2f;

    for (NLIteratorPtrType* iShadow = list.Head(); iShadow; iShadow = ENodeList::Next(iShadow))
    {
        EBaseInstance* pInstance = TNodeList<EBaseInstance*>::GetData(iShadow);
        EBoundSphere bndSphere;
        pInstance->GetBoundSphere(bndSphere);
        EVec3 vLightReceiver = m_shadowLightPos - bndSphere.vCenter;
        float dist = vLightReceiver.MagSq();
        if (dist > m_shadowLightCasterDist)
        {
            unsigned int shadowVisFlags = pInstance->VisibilityTest(m_shadowWin);
            if (!(pInstance->m_visFlags & E_VIS_CULLED) && !(shadowVisFlags & E_VIS_CULLED))
            {
                pInstance->DrawWithShadow(m_dd, m_shadowMatrix, shadowAlpha);
            }
        }
    }

    m_dd.prc->ZTest(true, E_ZTEST_LEQUAL, 0, 0);
#endif
}

bool ERLevel::DrawInstanceToShadowTexture(EBaseInstance* pInstance, bool bSim)
{
    if (!(pInstance->GetInstanceFlags() & E_INSTANCE_SHADOWHIDDEN))
    {
        EBoundSphere bndSphere;
        if (bSim)
        {
            pInstance->GetBoundSphere(bndSphere);
            static_cast<ESimShadow*>(pInstance)->GetShadowCenter(bndSphere.vCenter);
        }
        else
        {
            EBound3 mBounds(pInstance->GetBounds());
            mBounds.CalcBoundSphere(bndSphere);
        }

        unsigned int visFlags = m_dd.pWin->Test(bndSphere);
        if (!(visFlags & E_VIS_CULLED))
        {
#if !defined(EA_PLATFORM_REVOLUTION)
            PreDrawShadows(bndSphere);
#endif
            pInstance->DrawShadow(m_dd);
#if !defined(EA_PLATFORM_REVOLUTION)
            PostDrawShadows();
#endif
            return true;
        }
    }

    return false;
}

void ERLevel::UpdatePerRoomData()
{
#if defined(EA_PLATFORM_REVOLUTION)
    UpdateFloorLighting();
#else
    if (m_isFloorLightingCompleted)
    {
        return;
    }

    m_lightGrid.EvaluateFullIntensityLights();
    UpdateFloorLighting();

    m_lightGrid.EvaluatePointLights();
    m_lightGrid.EvaluatePortalLights();
    if (m_lightGrid.IsSetupCompleted())
    {
        m_isFloorLightingCompleted = true;
    }
#endif
}

void ERLevel::UpdateWallPosts(cXObject* pDeletedObject) { m_WallPostCollection.UpdateWallPosts(pDeletedObject); }

EOrderTableData* ERLevel::AllocAndCopyOTD(EOrderTableData& otd)
{
    EOrderTableData* pOTD = AllocOTD();
    if (!pOTD)
    {
        return NULL;
    }
    *pOTD = otd;
    return pOTD;
}

void ERLevel::RegisterFloor(EOrderTableData& otd)
{
    if (!m_floorItemsPerRoom)
    {
        return;
    }

    EOrderTableData* pOTD = AllocAndCopyOTD(otd);
    int roomIx = GetRoomIndex(pOTD->pInstance);
    pOTD->pNext = m_floorItemsPerRoom[roomIx];
    m_floorItemsPerRoom[roomIx] = pOTD;
}

void ERLevel::InsertInOrderTable(EOrderTableData& otd)
{
    EOrderTableData* pOTD = AllocAndCopyOTD(otd);
    float dx = otd.pvPos->x - m_dd.vEyePos.x;
    float dy = otd.pvPos->y - m_dd.vEyePos.y;
    float distance = fastsqrtf(dx * dx + dy * dy);

    pOTD->sortMode &= E_SHADER_SORT_MASK;
    pOTD->sortOrderValue1 = distance;
    pOTD->sortOrderValue2 = otd.sortOffset;

    pOTD->pNext = m_orderTable.head;
    m_orderTable.head = pOTD;
    m_orderTable.entries++;
}

void ERLevel::InsertInDOFForegroundObjectList(EOrderTableData& otd)
{
    EOrderTableData* pOTD = AllocAndCopyOTD(otd);
    if (!m_DOFForegroundItems || otd.sortMode <= m_DOFForegroundItems->sortMode)
    {
        pOTD->pNext = m_DOFForegroundItems;
        m_DOFForegroundItems = pOTD;
    }
    else
    {
        EOrderTableData* pTail = m_DOFForegroundItems;
        while (pTail->pNext && otd.sortMode > pTail->pNext->sortMode)
        {
            pTail = pTail->pNext;
        }

        pOTD->pNext = pTail->pNext;
        pTail->pNext = pOTD;
    }
}

void ERLevel::DrawDOFForegroundObjectList() { DrawOrderTableSlot(m_DOFForegroundItems); }

void ERLevel::DrawOrderTableEntry(EOrderTableData* pDrawNode, ERC* prc)
{
    if (pDrawNode->m_flags & E_OTD_DIRECT_CALLBACK)
    {
        pDrawNode->pfnCallback(m_dd, pDrawNode);
        return;
    }

    if (!((pDrawNode->pfnCallback == EIStaticModel::AnimOrderTableCallback ||
           pDrawNode->pfnCallback == EMidLotInstance::MidlotOrderTableCallback) &&
          pDrawNode->callbackParam2))
    {
        if (pDrawNode->pmOrient)
        {
            m_dd.ModelMatrix(pDrawNode->pmOrient);
        }
    }
    else
    {
        m_dd.AnimController((EAnimController*)(pDrawNode->callbackParam2 & ~1), pDrawNode->callbackParam2 & 1);
    }

    m_dd.Lights(pDrawNode->pLights);
    if (pDrawNode->m_flags & E_OTD_DIRECT_CALLBACK)
    {
        prc->SetAlpha(pDrawNode->instanceAlpha);
    }
    else
    {
        prc->SetAlpha(pDrawNode->pInstance->GetInstAlpha());
    }

    m_drawingOrderTable = true;
    pDrawNode->pfnCallback(m_dd, pDrawNode);
    m_drawingOrderTable = false;
}

void ERLevel::DrawOrderTableSlot(EOrderTableData* pHead)
{
    EOrderTableData* pDrawNode = pHead;
    while (pDrawNode)
    {
        EOrderTableData* pNext = pDrawNode->pNext;
        DrawOrderTableEntry(pDrawNode, m_dd.prc);
        pDrawNode = pNext;
    }
    m_dd.prc->SetAlpha(1.0f);
}

static int OrderTableSortReferenceCompare(const void* a, const void* b)
{
    const OrderTableSortReference* ref1 = (const OrderTableSortReference*)a;
    const OrderTableSortReference* ref2 = (const OrderTableSortReference*)b;
    if (ref1->otd->sortMode < ref2->otd->sortMode)
    {
        return -1;
    }
    if (ref1->otd->sortMode > ref2->otd->sortMode)
    {
        return 1;
    }

    if (ref1->sortOrderValue1 < ref2->sortOrderValue1)
    {
        return 1;
    }
    if (ref1->sortOrderValue1 > ref2->sortOrderValue1)
    {
        return -1;
    }

    if (ref1->sortOrderValue2 < ref2->sortOrderValue2)
    {
        return 1;
    }
    if (ref1->sortOrderValue2 > ref2->sortOrderValue2)
    {
        return -1;
    }

    return ref1->otd->callbackParam1 - ref2->otd->callbackParam1;
}

void ERLevel::DrawOrderTable()
{
    OrderTableSortReference* pSortList;
    EOrderTableData* otd;
    if (!m_orderTable.entries)
    {
        return;
    }

    if (m_orderTable.entries == 1)
    {
        DrawOrderTableEntry(m_orderTable.head, m_dd.prc);
        FreeOTD(m_orderTable.head);
        m_orderTable.head = NULL;
        m_orderTable.entries = 0;
    }
    else
    {
        int size = m_orderTable.entries * sizeof(*pSortList);
        pSortList = (OrderTableSortReference*)MainHeap()->MallocWrapper(size, 0);
        OrderTableSortReference* curRef = pSortList;
        for (otd = m_orderTable.head; otd; otd = otd->pNext)
        {
            curRef->otd = otd;
            curRef->sortOrderValue1 = otd->sortOrderValue1;
            curRef->sortOrderValue2 = otd->sortOrderValue2;
            curRef++;
        }

        qsort(pSortList, m_orderTable.entries, sizeof(OrderTableSortReference), OrderTableSortReferenceCompare);
        curRef = pSortList;
        do
        {
            DrawOrderTableEntry(curRef->otd, m_dd.prc);
            FreeOTD(curRef->otd);
            curRef++;
        } while (--m_orderTable.entries > 0);

        m_orderTable.head = NULL;
        MainHeap()->Free(pSortList);
    }

    m_dd.prc->SetAlpha(1.0f);
}

void ERLevel::SetRoomCount(int roomCount)
{
    SAFE_DELETE_ARR(m_floorPerRoom);
    if (m_floorItemsPerRoom)
    {
        for (int c = 0; c < m_roomCount + 1; c++)
        {
            FreeOTDList(m_floorItemsPerRoom[c]);
        }
    }
    delete[] m_floorItemsPerRoom;

    m_roomCount = roomCount;
    int size = roomCount + 1;
    m_floorItemsPerRoom = NULL;
    m_floorPerRoom = new EInstance*[size];
    m_floorItemsPerRoom = new EOrderTableData*[size];

    for (int c = 0; c < size; c++)
    {
        m_floorPerRoom[c] = NULL;
        m_floorItemsPerRoom[c] = NULL;
    }

    for (int i = m_numouterlotinstances; i < m_numInstances; i++)
    {
        AddInstanceToRoom(m_instances[i]);
    }
}

void ERLevel::UpdateLightsIntensityScale(int roomId, EVec3 scale)
{
    if (roomId < 0)
    {
        return;
    }

    if (roomId > m_roomCount)
    {
        return;
    }

    const ELightGrid::RoomData* rd = m_lightGrid.GetRoomData(roomId);
    const ELightGrid::LightData* ld = m_lightGrid.GetLights();
    for (int i = rd->m_pointLightsBegin; i < rd->m_pointLightsEnd; i++)
    {
        EILight* light = ld[i].m_light;
        light->SetIntensityScale(scale);
        light->UseScaleIntensity(true);
    }
}

void ERLevel::InitializeLightingGrid() { m_lightGrid.Flush(); }

void ERLevel::ResetLightLocations()
{
    for (NLIteratorPtrType* i = m_lightList.Head(); i; i = ENodeList::Next(i))
    {
        EILight* pLight = TNodeList<EILight*>::GetData(i);
        pLight->ResetLocation();
    }
}

static void CalcSkyLights(const Level::LightingSkyLight& skyLight, const EVec3& sunDirection, ELights& lights)
{
    lights.amb.vColor = *skyLight.ambientColor * skyLight.ambientIntensity;
    lights.dir[0].vColor = *skyLight.sunColor * skyLight.sunIntensity;
    lights.dir[0].vDir = sunDirection;
    lights.numDir = 1;
    lights.numPoint = 0;
}

inline void InterpolateToGray(float factor, float intensityMax, EVec3& color, float& intensity)
{
    float inv_factor = 1.0f - factor;
    float gray = factor * CalcColorIntensity(color);
    color.x = gray + inv_factor * color.x;
    color.y = gray + inv_factor * color.y;
    color.z = gray + inv_factor * color.z;

    float target = factor * intensityMax + inv_factor * intensity;
    if (target < intensity)
    {
        intensity = target;
    }
}

static void InterpolateToGraySky(float factor, Level::LightingEntry& inOut)
{
    float fMaxOutsideGloomIntensity = GetWeatherManager()->GetMaxOutsideGloomIntensity();
    float fMaxSkylightGloomIntensity = GetWeatherManager()->GetMaxSkylightGloomIntensity();
    g_levelLightingTuning.ProcessOutsideMaxGloomIntensity(fMaxOutsideGloomIntensity);
    g_levelLightingTuning.ProcessSkylightMaxGloomIntensity(fMaxSkylightGloomIntensity);

    InterpolateToGray(factor, fMaxOutsideGloomIntensity * inOut.sunIntensity, *inOut.sunColor, inOut.sunIntensity);
    InterpolateToGray(factor, fMaxOutsideGloomIntensity * inOut.outsideAmbientIntensity, *inOut.outsideAmbientColor,
                      inOut.outsideAmbientIntensity);
    InterpolateToGray(factor, fMaxSkylightGloomIntensity * inOut.skyLight.sunIntensity, *inOut.skyLight.sunColor,
                      inOut.skyLight.sunIntensity);
    InterpolateToGray(factor, fMaxSkylightGloomIntensity * inOut.skyLight.ambientIntensity,
                      *inOut.skyLight.ambientColor, inOut.skyLight.ambientIntensity);

    float inv_factor = 1.0f - factor;
    float target = 0.18f;
    inOut.outsideShadowAlpha = factor * target + inv_factor * inOut.outsideShadowAlpha;
}

static void ApplyWeatherEffects(Level::LightingEntry& inOut)
{
    float gloomLevel = GetWeatherManager()->GetGloomLevel();
    if (gloomLevel != 0.0f)
    {
        InterpolateToGraySky(gloomLevel, inOut);
    }

    float fLightningLevel = GetWeatherManager()->GetLightningLevel();
    if (fLightningLevel > 0.0f)
    {
        inOut.outsideAmbientColor->x = ECLAMP(inOut.outsideAmbientColor->x - fLightningLevel, 0.0f, 1.0f);
        inOut.outsideAmbientColor->y = ECLAMP(inOut.outsideAmbientColor->y - fLightningLevel, 0.0f, 1.0f);
        inOut.outsideAmbientColor->z = ECLAMP(inOut.outsideAmbientColor->z - fLightningLevel, 0.0f, 1.0f);
        inOut.outsideAmbientIntensity = ECLAMP(inOut.outsideAmbientIntensity - fLightningLevel, 0.0f, 1.0f);
        inOut.sunColor->x = ECLAMP(inOut.sunColor->x + fLightningLevel, 0.0f, 1.0f);
        inOut.sunColor->y = ECLAMP(inOut.sunColor->y + fLightningLevel, 0.0f, 1.0f);
        inOut.sunColor->z = ECLAMP(inOut.sunColor->z + fLightningLevel, 0.0f, 1.0f);
        inOut.sunIntensity = ECLAMP(inOut.sunIntensity + fLightningLevel, 0.0f, 1.0f);
        inOut.outsideShadowAlpha = ECLAMP(inOut.outsideShadowAlpha + fLightningLevel, 0.0f, 1.0f);
        inOut.skyLight.ambientColor->x = ECLAMP(inOut.skyLight.ambientColor->x - fLightningLevel, 0.0f, 1.0f);
        inOut.skyLight.ambientColor->y = ECLAMP(inOut.skyLight.ambientColor->y - fLightningLevel, 0.0f, 1.0f);
        inOut.skyLight.ambientColor->z = ECLAMP(inOut.skyLight.ambientColor->z - fLightningLevel, 0.0f, 1.0f);
        inOut.skyLight.ambientIntensity = ECLAMP(inOut.skyLight.ambientIntensity - fLightningLevel, 0.0f, 1.0f);
        inOut.skyLight.sunColor->x = ECLAMP(inOut.skyLight.sunColor->x + fLightningLevel, 0.0f, 1.0f);
        inOut.skyLight.sunColor->y = ECLAMP(inOut.skyLight.sunColor->y + fLightningLevel, 0.0f, 1.0f);
        inOut.skyLight.sunColor->z = ECLAMP(inOut.skyLight.sunColor->z + fLightningLevel, 0.0f, 1.0f);
        inOut.skyLight.sunIntensity = ECLAMP(inOut.skyLight.sunIntensity + fLightningLevel, 0.0f, 1.0f);

        EVec2 v2LightningPitchYaw(GetWeatherManager()->GetLightningPitchYaw());
        inOut.sunPitch = v2LightningPitchYaw.x;
        inOut.sunYaw = v2LightningPitchYaw.y;
    }
}

static void InterpolateSkyLights(float x,
                                 const Level::LightingSkyLight& from,
                                 const Level::LightingSkyLight& to,
                                 Level::LightingSkyLight& output)
{
    float inv_x = 1.0f - x;
    *output.sunColor = x * *from.sunColor + inv_x * *to.sunColor;
    output.sunIntensity = x * from.sunIntensity + inv_x * to.sunIntensity;
    *output.ambientColor = x * *from.ambientColor + inv_x * *to.ambientColor;
    output.ambientIntensity = x * from.ambientIntensity + inv_x * to.ambientIntensity;
}

void ERLevel::InterpolateLevelLighting(float timeInHours, Level::LightingEntry& output)
{
    if (!m_pDayNightLightTable)
    {
        return;
    }

    int fromIx = 0;
    int toIx = 0;
    m_pDayNightLightTable->GetIndices(timeInHours, m_fSunriseAdd, m_fSunsetAdd, fromIx, toIx);

    const Level::LightingEntry& from = m_pDayNightLightTable->entries[fromIx];
    const Level::LightingEntry& to = m_pDayNightLightTable->entries[toIx];

    float toTime = to.timeInHours;
    if (toTime < from.timeInHours)
    {
        toTime += 24.0f;
    }

    float x = (toTime - timeInHours) / (toTime - from.timeInHours);
    float inv_x = 1.0f - x;

    *output.outsideAmbientColor = x * *from.outsideAmbientColor + inv_x * *to.outsideAmbientColor;
    output.outsideAmbientIntensity = x * from.outsideAmbientIntensity + inv_x * to.outsideAmbientIntensity;
    output.outsideShadowAlpha = x * from.outsideShadowAlpha + inv_x * to.outsideShadowAlpha;
    *output.sunColor = x * *from.sunColor + inv_x * *to.sunColor;
    output.sunIntensity = x * from.sunIntensity + inv_x * to.sunIntensity;
    output.sunPitch = x * from.sunPitch + inv_x * to.sunPitch;
    output.sunYaw = x * from.sunYaw + inv_x * to.sunYaw;
    *output.moonColor = x * *from.moonColor + inv_x * *to.moonColor;
    output.moonIntensity = x * from.moonIntensity + inv_x * to.moonIntensity;
    output.moonPitch = x * from.moonPitch + inv_x * to.moonPitch;
    output.moonYaw = x * from.moonYaw + inv_x * to.moonYaw;
    *output.insideAmbientColor = x * *from.insideAmbientColor + inv_x * *to.insideAmbientColor;
    output.insideAmbientIntensity = x * from.insideAmbientIntensity + inv_x * to.insideAmbientIntensity;
    output.pointLightDimmer = x * from.pointLightDimmer + inv_x * to.pointLightDimmer;

    m_fPointLightDimmer = output.pointLightDimmer;
    InterpolateSkyLights(x, from.skyLight, to.skyLight, output.skyLight);
}

void ERLevel::OutsideLightsInit(float timeInHours, Level::LightingEntry& output)
{ InterpolateLevelLighting(timeInHours, output); }

void ERLevel::OutsideLightsUpdate(float timeInHours, Level::LightingEntry& lighting, bool bGetSunDirFromWeatherSystem)
{
    InterpolateLevelLighting(timeInHours, lighting);
    ApplyWeatherEffects(lighting);

    EVec3 sunDir(1.0f);
    EVec3 moonDir(-1.0f);
    float fLightningLevel = GetWeatherManager()->GetLightningLevel();
    if (bGetSunDirFromWeatherSystem && fLightningLevel <= 0.0f)
    {
        sunDir = GetWeatherManager()->GetSunDirection();
        moonDir = GetWeatherManager()->GetMoonDirection();
    }
    else
    {
        float yaw = m_sunYawOffset;
        g_levelLightingTuning.ProcessSunYawOffsetOverride(yaw);
        float sin_p, cos_p, sin_y, cos_y;
        Effects::SinCosf(ANGLE_DTOR(lighting.sunPitch), sin_p, cos_p);
        Effects::SinCosf(ANGLE_DTOR(yaw + lighting.sunYaw), sin_y, cos_y);
        sunDir.Set(cos_p * cos_y, cos_p * sin_y, sin_p);

        yaw = m_moonYawOffset;
        g_levelLightingTuning.ProcessMoonYawOffsetOverride(yaw);
        Effects::SinCosf(ANGLE_DTOR(lighting.moonPitch), sin_p, cos_p);
        Effects::SinCosf(ANGLE_DTOR(yaw + lighting.moonYaw), sin_y, cos_y);
        moonDir.Set(cos_p * cos_y, cos_p * sin_y, sin_p);
    }

    m_sun.SetDir(sunDir);
    m_sun.SetColor(*lighting.sunColor);
    m_sun.SetIntensity(lighting.sunIntensity);
    m_sunAmbient.SetColor(*lighting.outsideAmbientColor);
    m_sunAmbient.SetIntensity(lighting.outsideAmbientIntensity);
    m_moon.SetDir(moonDir);
    m_moon.SetColor(*lighting.moonColor);
    m_moon.SetIntensity(lighting.moonIntensity);

    m_sunShadowIntensity = lighting.outsideShadowAlpha;
    CalcSkyLights(lighting.skyLight, sunDir, m_skydomeLights);
}

void ERLevel::UpdateFloorLighting()
{
    if (!m_floorPerRoom)
    {
        return;
    }

    for (int i = 0; i < m_roomCount; i++)
    {
        if (m_floorPerRoom[i])
        {
            m_floorPerRoom[i]->DoLightingCalculation();
        }
    }
}

void ERLevel::InsertHouseObject(EOrderTableData* pData)
{
    pData->pNext = m_houseObjectList;
    m_houseObjectList = pData;
}

void ERLevel::CreateMidLotObjects()
{
    for (int i = 0; i < m_numMidlotInstances; i++)
    {
        EMidLotInstance::eMidLotObjectType midlottype = EMidLotInstance::kGenericObject;
        unsigned int modelID = m_midLotObj[i].modelID;
        unsigned int animID = m_midLotObj[i].animID;

        if (modelID == kMidLotObjectResIDs[EMidLotInstance::kPalmTree])
        {
            midlottype = EMidLotInstance::kPalmTree;
#if defined(EA_PLATFORM_REVOLUTION)
            m_midLotObj[i].modelID = kModel_ispalmtreewiitrunk;
            m_midLotObj[i].charID = kCharacter_istreeskeletonwii;
            m_midLotObj[i].animID = kAnimation_o_istreewiiclimbable1;
#endif
        }
        else if (modelID == kMidLotObjectResIDs[EMidLotInstance::kDateTree])
        {
            midlottype = EMidLotInstance::kDateTree;
#if defined(EA_PLATFORM_REVOLUTION)
            m_midLotObj[i].modelID = kModel_isdatepalmtreewiitrunk;
            m_midLotObj[i].charID = kCharacter_istreeskeletonwii;
            m_midLotObj[i].animID = kAnimation_o_treeclimbablewii2;
#endif
        }
        else if (modelID == kMidLotObjectResIDs[EMidLotInstance::kBananaTree])
        {
            midlottype = EMidLotInstance::kBananaTree;
#if defined(EA_PLATFORM_REVOLUTION)
            m_midLotObj[i].modelID = kModel_isbananatreewiitrunk;
            m_midLotObj[i].charID = kCharacter_istreeskeletonwii;
            m_midLotObj[i].animID = kAnimation_o_istreewiibananapose;
#endif
        }
        else if (modelID == kMidLotObjectResIDs[EMidLotInstance::kPapayaTree])
        {
            midlottype = EMidLotInstance::kPapayaTree;
#if defined(EA_PLATFORM_REVOLUTION)
            m_midLotObj[i].modelID = kModel_ispapayatreewiitrunk;
            m_midLotObj[i].charID = kCharacter_istreeskeletonwii;
            m_midLotObj[i].animID = kAnimation_o_istreewiiclimbable1;
#endif
        }
        else if (modelID == kMidLotObjectResIDs[EMidLotInstance::kBoatType])
        {
            midlottype = EMidLotInstance::kBoatType;
        }
        else if (modelID == kMidLotObjectResIDs[EMidLotInstance::kDockType])
        {
            midlottype = EMidLotInstance::kDockType;
        }
        else if (modelID == kMidLotObjectResIDs[EMidLotInstance::kPropSimMicrophone])
        {
            midlottype = EMidLotInstance::kPropSimMicrophone;
        }
        else if (modelID == kMidLotObjectResIDs[EMidLotInstance::kPropSim0Cup])
        {
            if (m_midLotObj[i].animID == kMidLotObjectSim0CupAnimID)
            {
                midlottype = EMidLotInstance::kPropSim0Cup;
            }
            else if (animID == kMidLotObjectSim3CupAnimID)
            {
                midlottype = EMidLotInstance::kPropSim3Cup;
            }
            else if (animID == kMidLotObjectSim5sCupAnimID)
            {
                midlottype = EMidLotInstance::kPropSim5Cup;
            }
            else if (animID == kMidLotObjectLeftCupAnimID)
            {
                midlottype = EMidLotInstance::kPropSimLeftCup;
            }
            else
            {
                midlottype = EMidLotInstance::kGenericObject;
            }
        }
        else if (modelID == kMidLotObjectResIDs[EMidLotInstance::kPropSim2Pole])
        {
            if (animID == kMidLotObjectSim2sPoleAnimID)
            {
                midlottype = EMidLotInstance::kPropSim2Pole;
            }
            else if (animID == kMidLotObjectSim14sPoleAnimID)
            {
                midlottype = EMidLotInstance::kPropSim4Pole;
            }
            else if (animID == kMidLotObjectSim5sPoleAnimID)
            {
                midlottype = EMidLotInstance::kPropSim5Pole;
            }
            else
            {
                midlottype = EMidLotInstance::kGenericObject;
            }
        }

        m_pMidlotInstances[i] =
            MidLotInstanceFactory::GetSingleton()->CreateMidLotInstance(midlottype, &m_midLotObj[i]);
        m_pMidlotInstances[i]->m_pLevel = this;

        if (m_pMidlotInstances[i]->m_instanceData.m_pModel->m_mdfData.receivesShadows)
        {
            m_pMidlotInstances[i]->m_instanceFlags |= E_INSTANCE_SHADOWRECEIVER;
            AddShadowReceiver(m_pMidlotInstances[i]);
        }

        if (m_pMidlotInstances[i]->GetObjectType() == EMidLotInstance::kPostEarthquakeOnly)
        {
            bool bVisible = GetNeighborhood()->GetGoalAndUnlockData()->IsCompleted(IGoalUnlock::kUnlockTypeTutorial,
                                                                                   IGoalUnlock::kTutorialBigEarthquake);
            m_pMidlotInstances[i]->SetVisible(bVisible);
        }
    }

    m_bMidLotObjectsCreated = true;
    TreeBranchManager::GetManager()->SetLevel(this);
    m_bMidlotInit = true;
}

bool ERLevel::MidLotInitDone() { return m_bMidlotInit; }

void ERLevel::GetLightsAtLocation(const EVec3& pos, int roomId, ELights& lights)
{
    const signed short* ids = m_lightGrid.GetLightsAtLocation(pos, roomId);
    const ELightGrid::LightData* ld = m_lightGrid.GetLights();
    lights.numPoint = 0;

    for (int i = 0; i < ELightGrid::VertexData::kMaxLightsPerRoom; i++)
    {
        int ix = ids[i];
        if (ix == -1)
        {
            return;
        }

        const ELightGrid::LightData& l = ld[ix];
        EPointLight& p = lights.point[lights.numPoint];
        p.pLight = l.m_light;
        p.radius = l.m_radius;
        p.vPos = l.m_position;
        p.vColor = l.m_color;
        lights.numPoint++;
    }
}

bool ERLevel::RaycastIntersectionStaticSubModel(EIStaticSubModel* pStaticSubModel,
                                                EVec3& _ray_pos,
                                                EVec3& ray_dir,
                                                EVec3& hit_pos,
                                                float& hit_dist,
                                                bool bIgnoreLast,
                                                RaycastLastHit* lastHit)
{
    EBound3 mBound(pStaticSubModel->GetBounds());
    hit_dist = FLT_MAX;
    EVec3 ray_pos(_ray_pos);
    EVec3 aabbHitPos(hit_pos);
    float aabbHitDist = hit_dist;

    if (RayPicker::IntersectRayAABB(EVec3(ray_pos), ray_dir, mBound, aabbHitDist, aabbHitPos))
    {
        InstanceData* pInstanceData = pStaticSubModel->GetInstanceData();
        if (!pInstanceData || !pInstanceData->m_pModel)
        {
            return false;
        }

        EMat4 pmOrient;
        pmOrient.Invert(*pInstanceData->m_pModel->GetScaleMatrix());
        EVec3 unmodifiedRayPos(ray_pos);
        ray_pos *= pmOrient;
        if (pInstanceData->m_pModel->IsIntVerts())
        {
            ray_pos.x = kModelFixedToFloat * ray_pos.x;
            ray_pos.y = kModelFixedToFloat * ray_pos.y;
            ray_pos.z = kModelFixedToFloat * ray_pos.z;
        }

        unsigned int iSubModel = pStaticSubModel->GetSubModelId();
        ESubModel* pSubModel = &pInstanceData->m_pModel->m_subModels[iSubModel];
        hit_dist = FLT_MAX;
        if (pSubModel->RaycastIntersection(unmodifiedRayPos, ray_pos, ray_dir, hit_pos, hit_dist, true, bIgnoreLast,
                                           lastHit))
        {
            if (lastHit)
            {
                lastHit->iSubModel = iSubModel;
            }

            hit_dist = fastsqrtf(hit_dist);
            EMat4 pmOrient;
            pmOrient = *pInstanceData->m_pModel->GetScaleMatrix();
            hit_pos *= pmOrient;
            if (pInstanceData->m_pModel->IsIntVerts())
            {
                hit_pos.x = kModelFloatToFixed * hit_pos.x;
                hit_pos.y = kModelFloatToFixed * hit_pos.y;
                hit_pos.z = kModelFloatToFixed * hit_pos.z;
            }

            return true;
        }
    }

    return false;
}

bool ERLevel::FindOuterLotInteresection(EVec3& ray_pos,
                                        EVec3& ray_dir,
                                        EVec3& hit_pos,
                                        float& hit_dist,
                                        RaycastLastHit* lastHit)
{
    if (m_numInstances == 0)
    {
        return false;
    }

    int iFirstCollisionInstance = m_numSkySubModels + m_numReflectionSubModels;
    if (lastHit)
    {
        EIStaticSubModel* pStaticSubModel = NULL;
        if (m_numCollisions)
        {
            pStaticSubModel = m_collisions[0];
        }
        else
        {
            EInstance* pInstance = GetInstance(iFirstCollisionInstance);
            if (pInstance)
            {
                pStaticSubModel = pInstance->GetStaticSubModel();
            }
        }

        if (!pStaticSubModel || !pStaticSubModel->GetInstanceData()->m_pModel)
        {
            return false;
        }

        if (lastHit->rModelId != pStaticSubModel->GetInstanceData()->m_pModel->GetResId())
        {
            lastHit->Reset();
            lastHit->rModelId = pStaticSubModel->GetInstanceData()->m_pModel->GetResId();
        }
    }

    if (lastHit && lastHit->iCollision != -1)
    {
        EIStaticSubModel* pStaticSubModel = NULL;
        if (m_numCollisions)
        {
            pStaticSubModel = m_collisions[lastHit->iCollision];
        }
        else
        {
            EInstance* pInstance = GetInstance(lastHit->iCollision);
            if (pInstance)
            {
                pStaticSubModel = pInstance->GetStaticSubModel();
            }
        }

        if (pStaticSubModel &&
            RaycastIntersectionStaticSubModel(pStaticSubModel, ray_pos, ray_dir, hit_pos, hit_dist, false, lastHit))
        {
            return true;
        }
    }

    bool bHit = false;
    int start;
    int end;
    if (m_numCollisions)
    {
        start = 0;
        end = m_numCollisions;
    }
    else
    {
        start = iFirstCollisionInstance;
        end = GetNumOuterLotInstances();
    }

    for (int i = start; i < end; i++)
    {
        EIStaticSubModel* pStaticSubModel = NULL;
        if (m_numCollisions)
        {
            pStaticSubModel = m_collisions[i];
        }
        else
        {
            EInstance* pInstance = GetInstance(i);
            if (pInstance)
            {
                pStaticSubModel = pInstance->GetStaticSubModel();
            }
        }

        if (pStaticSubModel &&
            RaycastIntersectionStaticSubModel(pStaticSubModel, ray_pos, ray_dir, hit_pos, hit_dist, true, lastHit))
        {
            bHit = true;
            if (lastHit)
            {
                lastHit->iCollision = i;
            }
        }
    }

    return bHit;
}

bool ERLevel::FindOuterLotIntersectionDown(const EVec3& pos,
                                           float vertOffset,
                                           float& elevation,
                                           RaycastLastHit* lastHit)
{
    if (_globals._pCurHouse)
    {
        if (lastHit)
        {
            bool bUseCached = false;
            if (lastHit->lastPos.x == pos.x && lastHit->lastPos.y == pos.y && FLT_MAX != lastHit->lastPos.z)
            {
                bUseCached = true;
            }
            else if (lastHit->lastPos.x == 0.0f && lastHit->lastPos.y == 0.0f && !lastHit->bReallyHit &&
                     lastHit->lastPos.x == pos.x && lastHit->lastPos.y == pos.y)
            {
                bUseCached = true;
            }

            if (bUseCached && lastHit->lastFrame == 0)
            {
                if (lastHit->bReallyHit)
                {
                    elevation = lastHit->lastPos.z;
                }
                return lastHit->bReallyHit;
            }
        }

        if (m_raycastThreshold && lastHit)
        {
            if (m_raycastThisFrame >= m_raycastThreshold)
            {
                m_raycastThrottled++;
                lastHit->lastFrame++;
                if (lastHit->bReallyHit)
                {
                    elevation = lastHit->lastPos.z;
                    lastHit->bReallyHit = false;
                    return true;
                }
                return true;
            }

            if (m_raycastDelayed > 0 && lastHit->lastFrame == 0)
            {
                if (lastHit->bReallyHit)
                {
                    elevation = lastHit->lastPos.z;
                    lastHit->bReallyHit = false;
                    return true;
                }
                return true;
            }

            lastHit->lastFrame = 0;
            m_raycastThisFrame++;
        }

        EVec3 adjPos(pos);
        adjPos.z += vertOffset;
        EVec3 vDown(0.0f, 0.0f, -1.0f);
        EVec3 hit_pos;
        float hit_dist;
        if (_globals._pCurHouse->GetRLevel()->FindOuterLotInteresection(adjPos, vDown, hit_pos, hit_dist, lastHit))
        {
            elevation = hit_pos.z;
            if (lastHit)
            {
                lastHit->lastPos = hit_pos;
                lastHit->bReallyHit = true;
            }
            return true;
        }

        if (lastHit)
        {
            if (FLT_MAX == lastHit->lastPos.z)
            {
                lastHit->lastPos.z = 0.0f;
            }
            lastHit->lastPos.x = pos.x;
            lastHit->lastPos.y = pos.y;
            lastHit->bReallyHit = false;
        }
    }

    return false;
}

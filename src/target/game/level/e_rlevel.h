#ifndef TARGET_GAME_LEVEL_E_RLEVEL_H
#define TARGET_GAME_LEVEL_E_RLEVEL_H

#include <stddef.h>

#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec3.h"
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/base/core/e_hashtable.h"
#include "common/base/core/e_nodelist.h"
#include "common/base/core/e_redblacktree.h"
#include "target/game/level/e_rlevel_enums.h"
#include "target/game/assets/animations.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "common/base/core/e_bound3.h"
#include "common/base/core/e_boundsphere.h"
#include "target/game/level/e_instance.h"
#include "common/engine/manager/e_resourceman.h"
#include "common/engine/resource/e_resource.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/graphics/e_shaderdef.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "target/game/level/e_ipointlight.h"
#include "target/game/level/e_istaticmodel.h"
#include "target/game/level/e_idirlight.h"
#include "target/game/level/e_iamblight.h"
#include "common/engine/resource/reffects_attachment.h"
#include "target/game/level/e_levelman.h"
#include "target/game/level/e_lightgrid.h"
#include "common/engine/graphics/e_lights.h"
#include "target/game/level/e_midlotinstance.h"
#include "target/game/level/e_bitarray2d.h"
#include "target/game/level/wallpost.h"
#include "target/game/simulator/core/slots.h"
#include "common/base/core/e_typeinfo.h"
#include <new>
#include "common/engine/resource/e_rshader.h"
#include "common/engine/graphics/e_shader.h"

class E3DWindow;
class EAnimController;
class EBaseInstance;
class EBound3;
class EBoundSphere;
struct EDirLight;
class EFile;
class EIAmbLight;
class EIDirLight;
class EILight;
class EIStaticSubModel;
class EInstance;
struct ELevelDrawData;
struct ELights;
class EMat4;
class EMidLotInstance;
class EOrderTableData;
class ERC;
class ERLevel;
class ERShader;
class EStorable;
class EStream;
class ETypeInfo;
class EVec3;
class HTIteratorPtrType;
namespace Level
{
    struct LightingEntry;
}
namespace Level
{
    struct LightingSequence;
}
class LevelLightingTuning;
class RaycastLastHit;
struct ShadowPlane;
class SimLightingTuning;
class cXObject;

struct ELevelDrawData
{
    ELevelDrawData()
    {
#if defined(EA_PLATFORM_REVOLUTION)
        m_mSkyDome.Scale(0.03f);
#else
        m_mSkyDome.Id();
#endif
        m_mShadowView.Id();
        prc = NULL;
        pWin = NULL;
        m_nSortMask = 0;
        m_pCurrShader = NULL;
        m_pmCurrModelMatrix = NULL;
        m_pmCurrViewMatrix = NULL;
        m_pCurrAnimController = NULL;
        m_plCurrLights = NULL;
    }
    void Setup(ERC* rc, E3DWindow* pWin3D, const EVec3& vOutsideLight)
    {
        float lightZScale;
        prc = rc;
        pWin = pWin3D;
        vEyePos = pWin3D->GetLookPos();
        m_mSkyDome[3] = pWin3D->m_mLookAtPos[3];

        m_vOutsideLight = vOutsideLight;
        m_vOutsideLight.z -= 0.4f;
        m_vOutsideLight.Normalize();
        lightZScale = -1.0f / m_vOutsideLight.z;

        m_mShadowView.Id();
        m_mShadowView.d[2][0] = m_vOutsideLight.x / lightZScale;
        m_mShadowView.d[2][1] = m_vOutsideLight.y / lightZScale;
        m_mShadowView.d[2][2] = 0.0f;
        m_mShadowView *= pWin3D->m_mLookAt;

        m_pCurrShader = NULL;
        m_pmCurrModelMatrix = NULL;
        m_pmCurrViewMatrix = NULL;
        m_pCurrAnimController = NULL;
        m_plCurrLights = NULL;
    }
    bool IsSortEnabled() const { return m_nSortMask == 0; }
    void Lights(ELights* l)
    {
        if (m_plCurrLights != l)
        {
            m_plCurrLights = l;
            prc->Lights(l);
        }
    }
    void DirtyLights() { m_plCurrLights = NULL; }
    void ForceModelMatrix(const EMat4* m)
    {
        m_pmCurrModelMatrix = m;
        m_pCurrAnimController = NULL;
        prc->ModelMatrix(m);
    }
    void ModelMatrix(const EMat4* m)
    {
        if (m_pmCurrModelMatrix != m)
        {
            m_pCurrAnimController = NULL;
            m_pmCurrModelMatrix = m;
            prc->ModelMatrix(m);
        }
    }
    void DirtyModelMatrix()
    {
        m_pmCurrModelMatrix = NULL;
        m_pCurrAnimController = NULL;
    }
    void ViewMatrix(const EMat4* m)
    {
        if (m_pmCurrViewMatrix != m)
        {
            m_pmCurrViewMatrix = m;
            prc->ViewMatrix(m, 0, 0.0f);
        }
    }
    void DirtyViewMatrix() { m_pmCurrViewMatrix = NULL; }
    void AnimController(EAnimController* pAnimController, int bMatsInDL)
    {
        if (m_pCurrAnimController == pAnimController)
        {
            return;
        }

        m_pmCurrModelMatrix = NULL;
        m_pCurrAnimController = pAnimController;

        const EMat4* modelMatrices = pAnimController->GetNodeMatrices();
        int modelMatrixCount = pAnimController->GetNodeCount();
        if (bMatsInDL)
        {
            prc->ModelMatrixList(modelMatrices, modelMatrixCount);
        }
        else
        {
            prc->ModelMatrices(modelMatrices, modelMatrixCount);
        }
    }
    bool ChangeShader(ERShader* pShader, unsigned int overrideColorId)
    {
        bool bChanged = false;
        if (m_pCurrShader != pShader)
        {
            m_pCurrShader = pShader;
            pShader->Select(prc, overrideColorId);
            bChanged = true;
        }
        return bChanged;
    }
    bool ChangeShaderShadow(ERShader* pShader)
    {
        m_pCurrShader = (const ERShader*)((unsigned int)pShader | 1);
        pShader->SelectForShadowMask(prc);
        return true;
    }
    void DirtyShader()
    {
        EShader::DirtyShader();
        m_pCurrShader = NULL;
    }

    EMat4 m_mSkyDome;
    EMat4 m_mShadowView;
    EVec3 vEyePos;
    EVec3 m_vOutsideLight;
    ERC* prc;
    E3DWindow* pWin;
    int m_nSortMask;
    bool m_DOFBackgroundRendered;
    const ERShader* m_pCurrShader;
    const EMat4* m_pmCurrModelMatrix;
    const EMat4* m_pmCurrViewMatrix;
    const EAnimController* m_pCurrAnimController;
    ELights* m_plCurrLights;
};

struct EOrderTableEntry
{
    EOrderTableEntry() : head(NULL), entries(0) {}

    EOrderTableData* head;
    int entries;
};

static const float kOuterLotRayStartHeight = 1000.0f;

class ERLevel : public EResource
{
public:
    static const int kMaxInstances = 2048;

    static const unsigned int kMidLotObjectResIDs[EMidLotInstance::kMidLotObjectTypes];
    static const unsigned int kMidLotObjectSim0CupAnimID = kAnimation_o_sim0_cac_cup_rhandpose;
    static const unsigned int kMidLotObjectSim3CupAnimID = kAnimation_o_sim3_cac_cup_rhandpose;
    static const unsigned int kMidLotObjectSim5sCupAnimID = kAnimation_o_sim5_cac_cup_rhandpose;
    static const unsigned int kMidLotObjectLeftCupAnimID = kAnimation_o_simall_cac_cup_lhandpose;
    static const unsigned int kMidLotObjectSim2sPoleAnimID = kAnimation_o_sim2_cac_fishingpole_lhandpose;
    static const unsigned int kMidLotObjectSim14sPoleAnimID = kAnimation_o_sim4_cac_fishingpole_rhandpose;
    static const unsigned int kMidLotObjectSim5sPoleAnimID = kAnimation_o_sim5_cac_fishingpole_rhandpose;

public:
    E_DECLARE_INSTANCE_TYPE(ERLevel, EResource)
    virtual ~ERLevel();
    virtual void Read(EStream& s);
    virtual void Write(EStream& s);
    virtual void Load(EFile& s);
    virtual void Init();
    virtual void Refresh(EFile* pFile);
    void* operator new(size_t size) { return _levelman.Alloc(size, 16); }
    void* operator new(size_t, void* p) { return p; }
    void operator delete(void* p) { _levelman.Free(p); }
    EIDirLight* GetSun() { return &m_sun; }
    ERLevel();
    void GetSunLight(EVec3& SunAmb, EDirLight& SunDir);
    void AddInstancesFromList(TNodeList<EInstance*>& list);
    void AddInstancesFromBoundTree(EStorable* pNode);
    static ERLevel* AllocAndLoadLevel(EFile& s);
    void Append(EFile* pFile);
    void KeepInstances();
    void DestroyInstancesOriginallyReadByLevel();
    void Deallocate();
    void DeallocateSub();
    void DeallocateMidlotInstances();
    void InsertInstance(EInstance* pInstance, EInstance*);
    bool IsInstanceListFull();
    void InsertWall(EInstance* pWall, bool drawShadow);
    void RemoveWall(EInstance* pWall);
    void InsertLight(EILight* pLight);
    void RemoveLight(EILight* pLight);
    void ValidateInstanceInLevel(EInstance*);
    void InsertSkydomeInstance(EInstance* pInstance);
    void AddInstanceToLevel(EInstance* pInstance);
    void AddInstanceToLevelHead(EInstance* pInstance);
    void AddWallInstanceToLevel(EInstance* pInstance);
    void PrepareInstance(EInstance* pInstance);
    void AddShadowCaster(EInstance* pInstance);
    void RemoveShadowCaster(EInstance* pInstance);
    void AddShadowReceiver(EBaseInstance* pInstance);
    void RemoveShadowReceiver(EBaseInstance* pInstance);
    void AddInstanceToRoom(EInstance* pInstance);
    void RemoveInstanceFromRoom(EInstance* pInstance);
    int GetRoomIndex(EInstance* pInstance) const;
    void NotifyInstanceMoved(EInstance* pInstance);
    void RebuildShaders();
    void AddInstanceToIdMap(EInstance* pInstance);
    void RemoveInstanceFromIdMap(EInstance* pInstance);
    EInstance* FindInstance(unsigned int instanceId);
    HTIteratorPtrType* FindFirstInstance(unsigned int instanceId, EInstance** ppInstance);
    HTIteratorPtrType* FindNextInstance(HTIteratorPtrType* i, EInstance** ppInstance);
    EMidLotInstance* FindMidLotInstance(EMidLotInstance::eMidLotObjectType objectType);
    void GetAllMidLotInstances(EMidLotInstance::eMidLotObjectType objectType,
                               eastl::vector<EMidLotInstance*, eastl::allocator>& l);
    void UnregisterFloorOTDs(EInstance* pInstance);
    void RemoveInstance(EInstance* pInstance);
    void SetBounds(EInstance* pInstance, const EBound3& b);
    void AddBounds(EBound3& total, const EBound3& b, bool& first);
    EBound3 CalcBounds();
    void Update();
    void UpdateLightingEtc();
    void Draw(ERC* prc);
    bool ObjectShouldBeOccluded(EInstance* inst);
    void DrawToShadowMap(ERC* prc);
    void DrawShadowCasters(const TNodeList<EInstance*>& list,
                           int maxReflectionSubModels,
                           bool skipOuterLotFrustumCulling);
    void ShadowSetup(EVec3 lightPos, EBoundSphere bSphere, ERC*);
    void PreDrawShadows(const EBoundSphere& bndSphere);
    void PostDrawShadows();
    void DrawOuterLotInstancesWithShadow(int maxReflectionSubModels, bool skipOuterLotFrustumCulling);
    void DrawInstancesWithShadow(const TNodeList<EBaseInstance*>& list);
    bool DrawInstanceToShadowTexture(EBaseInstance* pInstance, bool bSim);
    void UpdatePerRoomData();
    void UpdateWallPosts(cXObject* pDeletedObject);
    EOrderTableData* AllocAndCopyOTD(EOrderTableData& otd);
    void RegisterFloor(EOrderTableData& otd);
    void InsertInOrderTable(EOrderTableData& otd);
    void InsertInDOFForegroundObjectList(EOrderTableData& otd);
    void DrawDOFForegroundObjectList();
    void DrawOrderTableEntry(EOrderTableData* pDrawNode, ERC* prc);
    void DrawOrderTableSlot(EOrderTableData* pDrawNode);
    void DrawOrderTable();
    void SetRoomCount(int roomCount);
    void UpdateLightsIntensityScale(int roomId, EVec3 scale);
    void InitializeLightingGrid();
    void ResetLightLocations();
    void InterpolateLevelLighting(float timeInHours, Level::LightingEntry& output);
    void OutsideLightsInit(float timeInHours, Level::LightingEntry& output);
    void OutsideLightsUpdate(float timeInHours, Level::LightingEntry& lighting, bool bGetSunDirFromWeatherSystem);
    void UpdateFloorLighting();
    void InsertHouseObject(EOrderTableData* pData);
    void CreateMidLotObjects();
    bool MidLotInitDone();
    void GetLightsAtLocation(const EVec3& pos, int roomId, ELights& lights);
    bool RaycastIntersectionStaticSubModel(EIStaticSubModel* pStaticSubModel,
                                           EVec3& _ray_pos,
                                           EVec3& ray_dir,
                                           EVec3& hit_pos,
                                           float& hit_dist,
                                           bool bIgnoreLast,
                                           RaycastLastHit* lastHit);
    bool FindOuterLotInteresection(EVec3& ray_pos,
                                   EVec3& ray_dir,
                                   EVec3& hit_pos,
                                   float& hit_dist,
                                   RaycastLastHit* lastHit);
    static bool FindOuterLotIntersectionDown(const EVec3& pos,
                                             float vertOffset,
                                             float& elevation,
                                             RaycastLastHit* lastHit);
    EIAmbLight* GetSunAmbient() { return &m_sunAmbient; }
    EIDirLight* GetMoon() { return &m_moon; }
    float GetPointLightDimmer() { return m_fPointLightDimmer; }
    void SetDayNightLightTable(const Level::LightingSequence* t) { m_pDayNightLightTable = t; }
    void SetSunTimes(float sunriseAdd, float sunsetAdd)
    {
        m_fSunriseAdd = sunriseAdd;
        m_fSunsetAdd = m_fSunsetAdd; // POTENTIAL RETAIL BUG: sunsetAdd is never used
    }

    void SetSunYawOffset(float o) { m_sunYawOffset = o; }

    void SetWallFadeState(EWallUpDownStateType s) { m_wallState = s; }

    EWallUpDownStateType WallFadeState() { return m_wallState; }

    void UpdateRooms(int n)
    {
        if (n != m_roomCount)
            SetRoomCount(n);
    }

    int GetRoomCount() { return m_roomCount; }

    void FlushLightGrid() { m_lightGrid.Flush(); }

    void SetRainBlend(float blend) { m_rainBlend = blend; }

    unsigned int GetStorableVersion() { return m_storableVersion; }

    void RefreshRoomAssignment(EInstance* pInstance)
    {
        RemoveInstanceFromRoom(pInstance);
        AddInstanceToRoom(pInstance);
    }

    void ClearWallIndexSaves()
    {
        m_firstWall = -1;
        m_lastWall = -1;
    }

    int GetNumInstances() { return m_numInstances; }

    EInstance* GetInstance(int i) { return m_instances[i]; }

    int GetNumVisibleInstances() { return m_numVisibleInstances; }

    EInstance* GetVisibleInstance(int i) { return m_visibleInstances[i]; }

    EInstance* GetOuterLotInstance(int i) { return m_instances[i]; }

    int GetNumOuterLotInstances() { return m_numouterlotinstances; }

    int GetNumInstancesWatermark() { return m_numInstancesWatermark; }

    float GetShadowLightCasterDist() { return m_shadowLightCasterDist; }

    void IncrementNumInstances()
    {
        m_numInstances++;
        if (m_numInstances > m_numInstancesWatermark)
        {
            m_numInstancesWatermark = m_numInstances;
        }
    }

    void SetDrawWallShadowsFunc(void (*f)(const TNodeList<EInstance*>&, const EVec3&, ELevelDrawData&))
    { m_drawWallShadowsFunc = f; }

    float m_sunShadowIntensity;
    ELightGrid m_lightGrid;
    ELights m_skydomeLights;
    bool m_isFloorLightingCompleted;
    int m_numSkySubModels;
    int m_numReflectionSubModels;
    int m_numFloorSubModels;
    int m_numRoofs;
    EIStaticSubModel* m_roofs[50];
    int m_numWets;
    EIStaticSubModel* m_wets[100];
    int m_numCollisions;
    EIStaticSubModel* m_collisions[10];
    int m_numSorted;
    EIStaticSubModel* m_sorted[100];
    BitArray2D* m_pTilesBuildable;
    BitArray2D* m_pTilesSimRoutable;
    BitArray2D* m_pTilesWater;
    WallPostCollection m_WallPostCollection;

private:
    friend class RaycastLastHit;

    bool m_bMidlotInit;
#if defined(EA_PLATFORM_REVOLUTION)
    bool m_bShadowMapReadyToUse;
#endif
    EVec3 m_shadowLightPos;
    float m_shadowLightCasterDist;
    EMat4 m_shadowMatrix;
    E3DWindow m_shadowWin;
    TNodeList<EILight*> m_lightList;
    EOrderTableEntry m_orderTable;
    float m_orderTableFar;
    float m_orderTableOneOverBucketSize;
    float m_orderTableNextNear;
    float m_orderTableNextFar;
    unsigned int m_storableVersion;
    ELevelDrawData m_dd;
    THashTable<unsigned int, EInstance*> m_idmap;
    TRedBlackTree<unsigned int, EInstance*> m_alwaysUpdatePriorityQueue;
    EInstance** m_floorPerRoom;
    EOrderTableData** m_floorItemsPerRoom;
    TNodeList<EInstance*> m_outsideWallList;
    TNodeList<EInstance*> m_shadowCasterList;
    TNodeList<EBaseInstance*> m_shadowReceiverList;
    int m_roomCount;
    EInstance* m_instances[kMaxInstances];
    int m_numInstances;
    int m_firstWall;
    int m_lastWall;
    int m_numouterlotinstances;
    int m_numInstancesWatermark;
    EInstance* m_visibleInstances[kMaxInstances];
    int m_numVisibleInstances;
    EOrderTableData* m_houseObjectList;
    EWallUpDownStateType m_wallState;
    void (*m_drawWallShadowsFunc)(const TNodeList<EInstance*>&, const EVec3&, ELevelDrawData&);
    float m_rainBlend;
    EOrderTableData* m_DOFForegroundItems;
    EIDirLight m_sun;
    EIAmbLight m_sunAmbient;
    EIDirLight m_moon;
    const Level::LightingSequence* m_pDayNightLightTable;
    float m_fSunriseAdd;
    float m_fSunsetAdd;
    float m_sunYawOffset;
    float m_moonYawOffset;
    float m_fPointLightDimmer;
    EMidLotInstance* m_pMidlotInstances[kMaxInstances];
    int m_numMidlotInstances;
    int m_numVisibleMidlotInstances;
    bool m_bMidLotObjectsCreated;

public:
    eastl::vector<MidLotObject, eastl::allocator> m_midLotObj;

    static bool m_drawingOrderTable;
    static bool m_fillingOrderTable;
    static int m_raycastThisFrame;
    static int m_raycastThreshold;
    static int m_raycastThrottled;
    static int m_raycastDelayed;
};

EStream& operator<<(EStream& s, ERLevel* pD);
EStream& operator>>(EStream& s, ERLevel*& pD);
EFile& operator>>(EFile& s, ERLevel*& pD);
void ShadowCalculatePlane(ShadowPlane* plane,
                          float width,
                          float height,
                          EVec3& lightPos,
                          EVec3& lightDir,
                          EVec3& lightUp,
                          float dist);
extern EVec3 s_outsideAmbient;
extern EVec3 s_outsideDiffuse;
extern LevelLightingTuning g_levelLightingTuning;
extern SimLightingTuning g_simLightingTuning;
extern float indoorObjectCullDistanceSq;
extern float s_outsidePointLightDimmer;

#endif

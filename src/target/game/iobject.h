#ifndef TARGET_GAME_IOBJECT_H
#define TARGET_GAME_IOBJECT_H
#include <stddef.h>
#include <string.h>

#include "common/base/e_standard_heap.h"

#include "target/game/simulator/qdata/objdefinition_enums.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/base/core/e_array.h"
#include "common/base/core/e_nodelist.h"
#include "target/game/level/tree_instance_enums.h"
#include "target/game/simulator/core/object_enums.h"
#include "common/base/core/e_vec3.h"
#include "target/game/isiminstance.h"
#include "common/base/core/e_typeinfo.h"
#include <new>

class E3DWindow;
struct EAnimNote;
class EHouse;
class EILight;
class EIStaticModel;
class EIWallPart;
struct ELevelDrawData;
struct ELights;
class ERAnim;
class ERC;
class ERLevel;
class ERModel;
class ERShader;
class ETypeInfo;
class EVec3;
namespace Effects
{
    class EParticleObj;
}
class ISimInstance;
struct ObjAnimDef;
class TArrayDefaultAllocator;
class cXObject;

class SimsObjAnimDef
{
public:
    unsigned int GetModelID() const { return animDef.GetModelID(); }
    void SetModelID(unsigned int id) { animDef.SetModelID(id); }
    void SetModelID(int id) { animDef.SetModelID(id); }
    unsigned int GetAnimationID() const { return animDef.GetAnimationID(); }
    void SetAnimationID(unsigned int id) { animDef.SetAnimationID(id); }
    void SetAnimationID(int id) { animDef.SetAnimationID(id); }
    void SetSearchShaderID(unsigned int id) { animDef.SetSearchShaderID(id); }
    void SetSearchShaderID(int id) { animDef.SetSearchShaderID(id); }
    unsigned int GetShaderID() const { return animDef.GetShaderID(); }
    void SetShaderID(unsigned int id) { animDef.SetShaderID(id); }
    void SetShaderID(int id) { animDef.SetShaderID(id); }
    EObjeLightOnOff GetLight() const { return animDef.GetLight(); }
    void SetLight(EObjeLightOnOff l) { animDef.SetLight(l); }
    unsigned int GetEffectAttachmentId() const { return animDef.effectAttachmentId; }
    void SetEffectAttachmentId(unsigned int id) { animDef.effectAttachmentId = id; }

    ObjAnimDef animDef;
};

struct ECntrMdlLkupNode
{
    unsigned int defaultID;
    unsigned int counterTopID;
    unsigned int counterBaseID;
    unsigned int counterCornerID;
};
struct ECntrMdlLkupTable
{ VECTOR<ECntrMdlLkupNode> vCounters; };

class ISimsObjectModel : public ISimInstance
{
private:
    friend class EGlobal;

public:
    E_DECLARE_TYPE(ISimsObjectModel, ISimInstance);
    virtual void Update();
    virtual void DoAnimation();
    virtual void DoLightingCalculation();
    virtual unsigned int VisibilityTest(E3DWindow& win);
    virtual void Draw(ELevelDrawData& renderParam);
    virtual void DrawAsShadow(ELevelDrawData& renderParam);
    virtual ~ISimsObjectModel();
    virtual void Create(cXObject* pXOb, EHouse* pHouse);
    virtual void SetObjOrient();
    virtual void CreateShadow();
    virtual void InsertSubModelsInHouse(ERLevel* pLevel);
    virtual void RemoveSubModelsFromHouse(ERLevel* pLevel);
    virtual void PropigateFlagsToSubModels();
    virtual EIStaticModel* GetShadow() { return m_pShadow; }
    virtual void CleanupStuff(ERLevel* pLevel);
    virtual void SetOutOfWorld();
    virtual void StartBurp();
    virtual WindTree::eTreeType GetTreeType();
    virtual bool IsMultiTilePart();
    virtual void OrentSubObject();
    void* operator new(size_t size)
    {
        void* result = MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
        memset(result, 0, size);
        return result;
    }
    ISimsObjectModel();
    float GetHeightOffset();
    void CheckPendingAnimation(const ObjAnimDef& animDef);
    void CheckPendingModel(const ObjAnimDef& animDef);
    void UpdateParticle(const ObjAnimDef* animdef);
    void DeleteNonContinualParticleEffects();
    void SetupCharacter();
    void InitBulb();
    void UpdateBulb(const ObjAnimDef* animdef);
    void SetSOMModel(unsigned int modelId);
    void UpdateModel(const ObjAnimDef* animdef);
    void UpdateShader(const ObjAnimDef* animdef);
    void AnimStartImmediate(unsigned int animId, float animPosOverrideSecs);
    void AnimStartBlendIn(unsigned int animId, float animPosOverrideSecs);
    void KillAllAnimTracks();
    void UpdateTracks();
    void UpdateAnimTrack(const ObjAnimDef* animdef, bool restart);
    void ProcessPropertyEventTags(const ObjAnimDef* animdef, float timeMultiplier);
    void StartNewAnimTrack(const ObjAnimDef* animdef, bool restart);
    void UpdateAnim(const ObjAnimDef* animdef);
    void ChageShader(unsigned int oldShdId, unsigned int newShdId);
    signed short GetAdjacentRoom(bool b);
    void SetWallForPortal();
    void CalcOrient();
    void CalcDynamicOrient();
    TreeReturnCode TryAnimateObject(short graphicState, short* pLocalForEvent);
    TreeReturnCode PreloadAnimation(short graphicState);
    void BlendHighlights(ELights* pLights, bool*);
    bool IsVisible();
    void UpdateAnimController();
    bool ShouldPlaceOnWaterSurface();
    bool ShouldPlaceOnTerrain();
    void AnimateLights();
    unsigned int GetAnimRefByIndex(short animIndex, bool);
    ObjAnimDef& GetAnimDef(int graphic, bool);
    int processAnimEvents(const ERAnim* pAnim, int iStartTime, int interval, bool bBackward);
    bool animEventHandler(const ERAnim* pAnim, const EAnimNote& event, int unused, int preLoadMod);
    void SetInitalObjectState();
    unsigned int GetTreeAnimationId(WindTree::eTreeType treeType, unsigned int id);
    unsigned int GetTreeModelId(WindTree::eTreeType treeType, unsigned int id);
    void OrientSubObjects();
    void ApplyMatrix(float ftheta, const EVec3& vPos, const EVec3& vScale);
    void DrawCursorHighLight(ERC* prc, EVec3& vPos, bool bDoAnimation);
    void operator delete(void* p) { MainHeap()->Free(p); }
    void* operator new(size_t, void* p) { return p; }
    float GetRot() { return m_fRot; }
    unsigned int GetNumAnimationTracks() const { return m_nTracks; }
    bool ShouldAnimStartBlendIn(unsigned int animId) { return m_curState.GetAnimationID() != 0 && animId != 0; }
    bool ShouldAnimStartImmediate(unsigned int animId) { return animId != 0; }
    bool ShouldKillAllAnimTracks(unsigned int animId) { return animId == 0; }

    EHouse* m_pEHouse;
    unsigned int m_bAnimSleep : 1;
    unsigned int m_bWasHidden : 1;
    unsigned int m_bAmOutside : 1;
    unsigned int m_bSubModel : 1;
    unsigned int m_bNetWasHidden : 1;

protected:
    int p1blendidx[2];
    int p2blendidx[2];
    unsigned int m_curShdId;
    unsigned int m_lastGraphic;

public:
    unsigned int m_nTracks;

protected:
    float m_time;
    float m_fRot;
    float m_burpTime;
    int m_lastdir;
    EVec3 m_vPos;
    EVec3 m_vDir;
    ERShader* m_pCurShader;
    SimsObjAnimDef m_curState;
    TNodeList<Effects::EParticleObj*> m_ParticleObjs;
    EIStaticModel* m_pShadow;
    TNodeList<ISimInstance*> m_subModelList;
    EIWallPart* m_pWall;
    EILight* m_pLightBulb;
    TArray<EILight*, TArrayDefaultAllocator> m_animatedLights;
    float hold_ftheta;
    EVec3 hold_vPos;
    EVec3 hold_vScale;
    float m_fAnimInterval;
    int m_iAnimDuration;
    bool m_iAnimPlaying;
    bool m_loopAnimTags;
    bool m_loopedOnce;
    bool m_pauseAnim;
    eastl::vector<int, eastl::allocator> m_eventQueue;
    unsigned int m_AnimPending;
    unsigned int m_ModelPending;
    bool m_bAnimLoaded;
    bool m_bModelLoaded;

private:
    int bLastSplitLevel;
    ERModel* m_pTrackBase;
    float m_scaletime;

    static ERShader* m_pWhiteShader;
};

class ISimsWallObjectModel : public ISimsObjectModel
{
public:
    E_DECLARE_TYPE(ISimsWallObjectModel, ISimsObjectModel);
    virtual ~ISimsWallObjectModel();
    virtual void Create(cXObject* pXOb, EHouse* pHouse);
    virtual void SetObjOrient();
    virtual void CreateShadow();
    ISimsWallObjectModel();
    void* operator new(size_t size)
    {
        void* result = MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
        memset(result, 0, size);
        return result;
    }
    void operator delete(void* p) { MainHeap()->Free(p); }
    void* operator new(size_t, void* p) { return p; }
};

struct MtuliTileTweakLookupEntry
{
    unsigned int wbid;
    unsigned int indxMap[4];
};

class ISimsMultiTileObjectModel : public ISimsObjectModel
{
public:
    E_DECLARE_TYPE(ISimsMultiTileObjectModel, ISimsObjectModel);
    virtual ~ISimsMultiTileObjectModel();
    virtual void Create(cXObject* pXOb, EHouse* pHouse);
    virtual void SetObjOrient();
    ISimsMultiTileObjectModel();
    void* operator new(size_t size)
    {
        void* result = MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
        memset(result, 0, size);
        return result;
    }
    void operator delete(void* p) { MainHeap()->Free(p); }
    void* operator new(size_t, void* p) { return p; }

    static MtuliTileTweakLookupEntry _MtuliTileTweekLookupArr[];
    static EVec2 vOffSets[4];
};

class ISimsCounterTopObject : public ISimsObjectModel
{
public:
    E_DECLARE_TYPE(ISimsCounterTopObject, ISimsObjectModel);
    virtual ~ISimsCounterTopObject();
    virtual void Create(cXObject* pXOb, EHouse* pHouse);
    virtual void SetObjOrient();
    ISimsCounterTopObject();
    static bool IsSinkId(cXObject* pOb);
    void* operator new(size_t size)
    {
        void* result = MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
        memset(result, 0, size);
        return result;
    }
    void operator delete(void* p) { MainHeap()->Free(p); }
    void* operator new(size_t, void* p) { return p; }
};

class IShrubObject : public ISimsObjectModel
{
public:
    E_DECLARE_TYPE(IShrubObject, ISimsObjectModel);
    virtual ~IShrubObject();
    virtual void Create(cXObject* pXOb, EHouse* pHouse);
    virtual void SetObjOrient();
    IShrubObject();
    void* operator new(size_t size)
    {
        void* result = MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
        memset(result, 0, size);
        return result;
    }
    void operator delete(void* p) { MainHeap()->Free(p); }
    void* operator new(size_t, void* p) { return p; }
};

void OtherSide(unsigned int obj, bool b, short& roomId, short& lightRoomId);
void ThisSide(unsigned int obj, bool b, short& roomId, short& lightRoomId);
bool Hidden(unsigned int obj);
void PortalRoom(unsigned int id, bool, short& roomId, short& lightRoomId);
bool IsShrubId(cXObject* pOb);
extern EVec3 _hlcolor2;
extern float _newlightint;
extern bool _ISOM_bUpdateWarn;
extern bool _ISOM_bInitWarn;

#endif

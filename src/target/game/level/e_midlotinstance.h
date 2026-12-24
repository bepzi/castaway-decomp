#ifndef TARGET_GAME_LEVEL_E_MIDLOTINSTANCE_H
#define TARGET_GAME_LEVEL_E_MIDLOTINSTANCE_H

#include <stddef.h>
#include "common/base/e_standard_heap.h"

#include "common/base/core/e_nodelist.h"
#include "common/engine/resource/reffects_attachment.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "target/game/level/e_instance.h"
#include "common/base/core/e_bound3.h"
#include "common/base/core/e_mat4.h"
#include "target/game/level/e_igameinstance.h"
#include "common/base/core/e_vec3.h"

class DigestGeomShaderPtr;
class E3DWindow;
class EAnimController;
struct EAnimNote;
class EBound3;
class EBoundSphere;
struct ELevelDrawData;
class EMat4;
class EOrderTableData;
class ERC;
class ERLevel;
class EVec3;
namespace Effects
{
    class EParticleObj;
}
class InstanceData;
class NLIteratorPtrType;
class REffectsAttachment;

struct MidLotObject
{
    MidLotObject() : charID(0), modelID(0), animID(0), magicCookie(0), searchShaderID(0), replaceShaderID(0) {}

    EVec3 fTransform;
    EVec3 fRotation;
    EVec3 fScale;
    unsigned int charID;
    unsigned int modelID;
    unsigned int animID;
    unsigned int magicCookie;
    unsigned int searchShaderID;
    unsigned int replaceShaderID;
};

class EMidLotInstance : public EBaseInstance
{
public:
    enum eMidLotObjectStyle
    {
        kNone = 0,
        kPalmBranch = 1,
        kDateBranch = 2,
        kBananaBranch = 3,
        kPapayaBranch = 4,
        kMidLotObjectStyles = 5
    };
    enum eMidLotObjectType
    {
        kGenericObject = 0,
        kPalmTree = 1,
        kDateTree = 2,
        kBananaTree = 3,
        kBoatType = 4,
        kDockType = 5,
        kPropSim2Pole = 6,
        kPropSim4Pole = 7,
        kPropSim5Pole = 8,
        kWindyPlant = 9,
        kRainType = 10,
        kSunMoonType = 11,
        kPostEarthquakeOnly = 12,
        kBackgroundType = 13,
        kPropSim0Cup = 14,
        kPropSim3Cup = 15,
        kPropSim5Cup = 16,
        kPropSimLeftCup = 17,
        kPropSimMicrophone = 18,
        kPapayaTree = 19,
        kMidLotObjectTypes = 20
    };

public:
    void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    void operator delete(void* p) { MainHeap()->Free(p); }
    unsigned int GetModelID() const { return m_pObjectData->modelID; }
    unsigned int GetAnimID() const { return m_pObjectData->animID; }
    unsigned int GetCharID() const { return m_pObjectData->charID; }
    virtual void DrawShadow(ELevelDrawData& renderParam);
    virtual void DrawWithShadow(ELevelDrawData& renderParam, EMat4& shadowMatrix, float shadowAlpha);
    virtual unsigned int VisibilityTest(E3DWindow& win);
    virtual const EBound3& GetBounds() const { return m_bPos; }
    virtual void GetBoundSphere(EBoundSphere& s) { s = m_instanceData.m_boundSphere; }
    virtual InstanceData* GetInstanceData() { return &m_instanceData; }
    virtual unsigned int GetInstanceFlags() { return m_instanceFlags; }
    virtual ~EMidLotInstance();
    virtual void Deallocate();
    virtual void SafeDelete();
    virtual void Update();
    virtual void DoAnimation();
    virtual void Draw(ERC* prc);
    virtual void Init();
    virtual void SetupBounds();
    virtual void SetupCharacter();
    virtual void DrawDigest(ERC* prc, const DigestGeomShaderPtr* pDigest);
    void SetLevel(ERLevel* pLevel) { m_pLevel = pLevel; }
    EAnimController& GetAnimController() { return m_AC; }
    EMat4* GetDrawMatrix() { return &m_mOrient; }
    void SetDrawMatrix(const EMat4& m) { m_mOrient = m; }
    EMidLotInstance::eMidLotObjectType GetObjectType() const { return m_eObjectType; }
    void SetVisible(bool visible) { m_visMidFlags = visible ? 0 : 1; }
    EMidLotInstance(MidLotObject* mplObj, EMidLotInstance::eMidLotObjectType objectType);
    void MagicCookieInit(unsigned int cookie);
    void SetupModel();
    void SetupAnimation();
    void BuildDigests();
    void ProcessAnimationNotes();
    void HandleAnimationEvent(const EAnimNote& note, unsigned int iNegTime);
    void HandleSoundEvent(const char* eventID, unsigned int iNegTime);
    void HandleEffectsEvent(const EAnimNote& pNote);
    Effects::EParticleObj* FindMidLotParticleEffect(const REffectsAttachment* pEffectAttachment,
                                                    NLIteratorPtrType*& it);
    void DrawSetup(ERC* prc, InstanceData* pInstanceData);
    void DrawDigests(ERC* prc, EOrderTableData& otd, bool bHasAlpha, InstanceData* pInstanceData);
    void DrawFinish(ERC* prc);
    static void MidlotOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* otd);
    void FreezeAnimation();
    void LightingCalculation();
    void ReplaceShader();

    static EVec3 s_vDistantPointToForceSkySortOrder;

protected:
    friend class ERLevel;

    unsigned int m_instanceFlags;
    InstanceData m_instanceData;
    EMat4 m_mOrient;
    EMat4 m_mNonScaledOrient;
    EAnimController m_AC;
    MidLotObject* m_pObjectData;
    EMidLotInstance::eMidLotObjectType m_eObjectType;
    EMidLotInstance::eMidLotObjectStyle m_eObjectStyle;
    unsigned int m_nFlags;
    int m_bMatsInDL;
    unsigned int m_visMidFlags;
    EBound3 m_bPos;
    ERLevel* m_pLevel;
    unsigned int m_iAnimDuration;
    TNodeList<Effects::EParticleObj*> m_pParticleObjs;
    bool m_bFreezeAnimation;
};

#endif

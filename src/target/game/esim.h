#ifndef TARGET_GAME_ESIM_H
#define TARGET_GAME_ESIM_H

#include <stddef.h>
#include "common/base/e_standard_heap.h"

#include "common/engine/graphics/e_lights.h"
#include "common/engine/core/e_ordertabledata.h"
#include "common/base/core/e_vec3.h"
#include "target/game/isiminstance.h"
#include "target/game/plumbbobowner.h"
#include "target/game/level/e_istaticmodel.h"
#include "common/base/core/e_typeinfo.h"
#include <new>

class E3DWindow;
class EIStaticModel;
struct ELevelDrawData;
class EMat4;
class EOrderTableData;
class ERC;
class ERModel;
class ESimShadow;
class ESims3DHead;
class ESimsDataManager;
class ESpriteRender;
class ETypeInfo;
class EVec3;
#include "common/base/core/e_locstring.h"
#include "target/game/cas/simmodel.h"
enum ESimCommands
{
    kESimCommandInitModel = 0,
    kESimCommandChangeClothing = 1,
    kCASCommandChangeClothing = 2
};
namespace Sim
{
    enum Sex
    {
        kMale = 0,
        kFemale = 1
    };
    enum Age
    {
        kAdult = 0,
        kChild = 1,
        kDog = 2,
        kCat = 3,
        kMonkey = 4,
        kBoar = 5
    };
    struct NPC
    {
        Sex sex;
        Age age;
        unsigned int body;
        unsigned int thumbnail;
        ELocString name;
    };
} // namespace Sim
class SimModelTSC6;
class cXObject;
class cXPerson;

enum HeadMarkerState
{
    kHeadMarkerPlumbBob = 0,
    kHeadMarkerSkill,
    kHeadMarkerRepair,
    kHeadMarkerPlumbBobOutToSkill,
    kHeadMarkerPlumbBobOutToRepair,
    kHeadMarkerSkillOut,
    kHeadMarkerRepairOut,
    kHeadMarkerPlumbBobIn,
    kHeadMarkerSkillIn,
    kHeadMarkerRepairIn,
    kHeadMarkerIcon
};

class ESimShadow : public EIStaticModel
{
public:
    virtual ~ESimShadow() { m_pPerson = NULL; }
    virtual void DrawShadow(ELevelDrawData& renderParam);
    virtual void GetShadowCenter(EVec3& pos) const;
    ESimShadow(cXPerson* person) { m_pPerson = person; }

    cXPerson* m_pPerson;
};

class ESim : public ISimInstance, public PlumbBobOwner
{
public:
    enum eSkinChangeState
    {
        kSIM_SKINCHANGE_STATE_NONE = -1,
        kSIM_SKINCHANGE_STATE_BEGIN = 0,
        kSIM_SKINCHANGE_STATE_WAIT = 1,

        kSIM_SKINCHANGE_STATE_END
    };

    static const float PLUMBOB_TRANSITION_TIME;
    static const float PLUMBOB_POP_MAXSIZE;
    static const int kNUM_FRAMES_TO_SYNC_ENTITY_ON_INITIAL_SIM_DRAW = 5;

public:
    E_DECLARE_INSTANCE_TYPE(ESim, ISimInstance);
    ESim() {}
    void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    void* operator new(size_t, void* p) { return p; }
    void operator delete(void* p) { MainHeap()->Free(p); }
    virtual ~ESim();
    virtual void Update();
    virtual void DoAnimation();
    virtual void DoLightingCalculation();
    virtual unsigned int VisibilityTest(E3DWindow& win);
    virtual void Draw(ELevelDrawData& renderParam);
    virtual void SetXOb(cXObject*) {}
    virtual EIStaticModel* GetShadow() { return m_pShadow; }
    virtual EVec3 GetObCenter();
    cXPerson* GetPerson() { return m_pPerson; }
    EIStaticModel* GetModelPart(int i) { return m_pSimModel->GetModelPart((Character::eBodyPart)i); }
    ESims3DHead* GetSimHead() { return m_pSimHead; }
    SimModelTSC6* GetSimModel() { return m_pSimModel; }
    ESim(cXPerson* person);
    void InitModel();
    void InitShadow();
    void DestroyShadow();
    void InitAnimation();
    void UnloadRequiredAnimations();
    void InitServiceNPC(const Sim::NPC* pServiceNPC);
    void InitNormalSim();
    bool ReadModelFromCache();
    bool TryCacheModel(bool bDeleteModel);
    bool IsAdult();
    bool IsMale();
    bool IsChild();
    bool IsPet();
    bool IsChimp();
    bool IsBoar();
    void DrawPlumbBob(ERC*);
    float UpdatePlumbBob(EVec3& vInnerColor, EVec3& vOuterColor);
    void DrawSkillMeter(ERC* prc);
    void SetPlumbBobState(unsigned int plumbBobState);
    static void PropOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* pData);
    static void SimOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* pData);
    static void CensorOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* pData);
    void DrawCharacterModel(ERC* prc, EMat4* pmNodes, unsigned int nNodes);
    static void ServiceNpcOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* pData);
    void DrawSimAndNpcCommonItems(ERC* prc);
    static void SkillMeterOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* pData);
    void DrawCursorHighLight(ERC* prc, bool bDoAnimation);
    void LoadShowerCurtain();
    void UpdateShowerCurtain();
    void UpdateSkinChange();
    bool CreateSkinAsync();
    void CreateThumbnail();
    void tProcessCommand(unsigned int cmd);
    bool HasQueuedOperation() const;
    void UpdateQueuedOperation();
    void QueueOperation(unsigned int command);
    void DrawSim(bool bDrawOn);
    int GetPlayerIndex();
    void UpdatePlumbBob();
    void UpdateShadow();
    void ChangeClothing();
    unsigned int GetPlumbBobState() const { return m_plumbBobState; }
    bool GetIsModelLoaded() { return m_bIsModelLoaded; }
    void SetUseVanityDraw(bool b)
    {
        m_bUseVanityDraw = b;
        m_bDontDrawCurtainWhenChangingSkin = b;
    }
    bool GetIsChangingOutfit() const { return m_bCurrentlyChangingOutfit || m_bUpdateSimModel; }
    void UpdateSimModel() { m_bUpdateSimModel = true; }
    void SetSkillMeterRenderer(ESpriteRender* r) { m_pSkillMeterRenderer = r; }

    static volatile ESim* s_changingSim;
    static volatile int s_nNumInitializingSims;

private:
    friend class ESimsDataManager;
    friend class SAnimator2;
    friend class ESims3DHead;

#if defined(EA_PLATFORM_REVOLUTION)
    int m_nFramesToSyncEntityOnSimInitWiiHack;
#endif
    EOrderTableData m_otd;
    EOrderTableData m_otdCensorRect;
    EOrderTableData m_otdSkillMeter;
    EOrderTableData m_otdProps;
    EOrderTableData m_otdFurCards;
    ELights m_propLights;
    cXPerson* m_pPerson;
    SimModelTSC6* m_pSimModel;
    ESimShadow* m_pShadow;
    ERModel* m_pPlumbBob;
    unsigned int m_plumbBobState;
    float m_skillmeterValue;
    float m_plumbBobTransitionTime;
    ERModel* m_pTrackBase;
    float m_scaletime;
    int m_ring_S0;
    int m_ring_S1;
    ERModel* m_curtainModel;
    float m_curtainCurrentHeight;
    ESpriteRender* m_pSkillMeterRenderer;
    ESims3DHead* m_pSimHead;
    unsigned int m_nTypeOfObject;
    int m_prevFrameCensorState;
    ESim::eSkinChangeState m_SkinChangeStage;
    int m_iQueueCount;
    bool m_bCurrentlyChangingOutfit;
    bool m_bUseVanityDraw;
    bool m_bDontDrawCurtainWhenChangingSkin;
    bool m_bDrawSim;
    bool m_curtainIsVisible;
    bool m_curtainShouldBeVisible;
    bool m_queuedOperationInProgress;
    bool m_drawSimThisFrame;
    bool m_removeMorphResource;
    bool m_bSimIsHidden;
    bool m_bSkipDrawNextFrame;
    bool m_bIsModelLoaded;
    bool m_bUpdateSimModel;
    bool m_bCheckThumbnail;
};

struct SkillMeterParams
{
    static void UpdateBobAndRotation();

    static float fBobDur;
    static EVec3 vSkillMeterColor;
    static EVec3 vRepairMeterColor;
    static float OuterColorScaler;
    static float fBobHeight;
    static float fRotateZ;
    static float fTranslateZ;
    static float bobrange[2];
    static int pbobS0;
    static int pbobS1;
    static float fpbobtime;
};

extern ESimsDataManager _simsdataman;

#endif

#ifndef TARGET_GAME_UI_TARGETS_KFTTARGET_H
#define TARGET_GAME_UI_TARGETS_KFTTARGET_H

#include "target/game/ui/core/helpdialog.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/simulator/utility/bstring2.h"
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/base/core/e_vec2.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/targets/uisimulatorsupport.h"
#include "target/game/ui/targets/tsupport.h"

struct BBHPriceInfo;
class BBHTarget;
struct KFTPlaceToolSkillRecord;
struct KFTRecord;
struct KFTResourceRecord;
class KFTTarget;
struct Plan;
class UIObjectBase;

class KFTInteractorManager
{
public:
    enum eKFTIMToolMode
    {
        eKFTIMToolMode_objects = 0,
        eKFTIMToolMode_huts = 1
    };

public:
    KFTInteractorManager();
    ~KFTInteractorManager();
    void Initialize();
    void EnterToolMode(KFTTarget* pKFTTarget, KFTRecord* pRec, KFTInteractorManager::eKFTIMToolMode mode);
    void ExitInteractionMode(bool bPlaced);
    void Update();
    void UpdateBBHState(BBHPriceInfo* info, unsigned int shaderId, int mode, bool bSellingPig);
    void EnterPlaceMode();
    void EnterHutPlacementMode(int planId);
    static void static_PlaceManipulatorCallback(const InteractorModule::Interactor::CallbackData* pData);
    static void static_HutPlaceManipulatorCallback(const InteractorModule::Interactor::CallbackData* pData);
    bool PlaceModeCallback(const InteractorModule::Interactor::CallbackData* pData);
    bool HutPlaceModeCallback(const InteractorModule::Interactor::CallbackData* pData);

private:
    UIDialog m_UIDialog;
    HelpDialog m_HelpDialog;
    bool m_bUIDialogExecuting;
    KFTRecord* m_Item;
    KFTTarget* m_pKFTTarget;
    BBHTarget* m_pBBHTarget;
    float m_counterExitInteractionMode;
};

struct KFTResourceRecord
{
    unsigned int shaderId;
    BString2 name;
    int haveCount;
    int needCount;

    virtual ~KFTResourceRecord() {}
    KFTResourceRecord() : shaderId(0), haveCount(0), needCount(0) {}
};

struct KFTPlaceToolSkillRecord
{
    unsigned int shaderId;
    BString2 name;
    bool satisfied;

    virtual ~KFTPlaceToolSkillRecord() {}
    KFTPlaceToolSkillRecord() : shaderId(0), satisfied(false) {}
};

struct KFTRecord
{
    static const int kMotiveBoxCount = 3;

    static const int kPlaceToolSkillCount = 3;

    static const int kResourceBoxCount = 5;

    virtual ~KFTRecord() {}
    KFTRecord() : id(0), type(0), guid(0), shaderId(0), largeShaderId(0)
    {
        bNew = false;
        for (int i = 0; i < kMotiveBoxCount; i++)
        {
            motives[i] = -1;
        }
        for (int i = 0; i < kResourceBoxCount; i++)
        {
            resources[i] = NULL;
        }
        for (int i = 0; i < kPlaceToolSkillCount; i++)
        {
            PTSs[i] = NULL;
        }
    }

    KFTResourceRecord* resources[kResourceBoxCount];
    KFTPlaceToolSkillRecord* PTSs[kPlaceToolSkillCount];
    signed short id;
    signed short type;
    int guid;
    unsigned int shaderId;
    unsigned int largeShaderId;
    BString2 name;
    BString2 description;
    int motives[kMotiveBoxCount];
    BString2 motiveBenefit[kMotiveBoxCount];
    bool bNew;
};

struct HutData
{
    int planId;
    int binaryGuid;
    int placementObjectGuid;
    int RAMCount;
    int objectCount;
    int nodesCount;
};

class KFTTarget : public UIObjectBase, public HelpDialogCallback
{
public:
    static const int kNumHuts = 39;
    static const int kNumGridCells = 20;
    static const size_t kReturnStringSize = 1024;
    static const int kMaxRecords = 32;

    enum eKFTType
    {
        eKFTType_none = 0,
        eKFTType_shelter = 1,
        eKFTType_clothingGroup = 2,
        eKFTType_tools = 3,
        eKFTType_hut = 4,
        eKFTType_first_shelter = 4,
        eKFTType_wallSegment = 5,
        eKFTType_last_shelter = 5,
        eKFTType_wall = 6,
        eKFTType_door = 7,
        eKFTType_window = 8,
        eKFTType_roof = 9,
        eKFTType_seating = 10,
        eKFTType_first_objects = 10,
        eKFTType_beds = 11,
        eKFTType_lighting = 12,
        eKFTType_surface = 13,
        eKFTType_plumbing = 14,
        eKFTType_leisure = 15,
        eKFTType_otherPlans = 16,
        eKFTType_firepit_stove = 17,
        eKFTType_last_objects = 17,
        eKFTType_hats = 18,
        eKFTType_first_clothing = 18,
        eKFTType_glasses = 19,
        eKFTType_shirts = 20,
        eKFTType_pants = 21,
        eKFTType_shoes = 22,
        eKFTType_arm = 23,
        eKFTType_waist = 24,
        eKFTType_jewelry = 25,
        eKFTType_last_clothing = 25,
        eKFTType_forge = 26,
        eKFTType_first_crafting_bench = 26,
        eKFTType_benchRock = 27,
        eKFTType_bench1 = 28,
        eKFTType_bench2 = 29,
        eKFTType_hitchingPostRaft = 30,
        eKFTType_hitchingPostCanoe = 31,
        eKFTType_hitchingPostCatamaran = 32,
        eKFTType_ropeBridge = 33,
        eKFTType_last_crafting_bench = 33,

        eKFTType_cardinal
    };

public:
    struct KFTModeShader
    {
        eKFTType mode;
        unsigned int shader;
    };

    virtual ~KFTTarget();
    virtual void SetVariable(const char* szVar, const char* zValue);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    KFTTarget(KFTTarget::eKFTType mode, UIObjectBase* parent);
    void DeleteAllRecords();
    void EnterToolMode();
    void ExitToolMode();
    bool InToolMode();
    bool end_dialog(bool bAccepted);
    void UpdatedSelectedItemInfo();
    void BlankAllGridItemShaders();
    void VisibilityCallFunction(bool bShow);
    void ExitBBHMode(bool bAccepted);
    char* GetUnavailableList();
    KFTRecord* GetCurrentItem();
    bool IsCraftingRequirementsMet(KFTRecord* pRec);
    void PopulateRecordsForMode(KFTTarget::eKFTType type);
    bool AddRecord(const Plan* pPlanData);
    static bool IsClothingType(KFTTarget::eKFTType type);
    static bool IsCraftingBenchType(KFTTarget::eKFTType type);
    static bool HasPlanType(KFTTarget::eKFTType type, KFTTarget::eKFTType benchType);
    void SetupCraftingCamera();
    void RestoreCamera();
    void UpdateFireCode() { m_FireMarshall.UpdateFireCode(); }

    static short m_planCrafted;
    static HutData HutDataTable[kNumHuts];
    static KFTModeShader ModeShaderTable[eKFTType_cardinal];
    static int m_lastMode;
    static int m_lastIndex;

protected:
    UIStringGenerator m_gridShaderTable;
    UIStringGenerator m_resourceIconTable;
    UIStringGenerator m_ptsIconTable;
    UIStringGenerator m_motiveIconTable;
    UIStringGenerator m_motiveValueTable;
    UIStringGenerator m_resourceValueTable;
    UIStringGenerator m_resourceColorTable;
    UIStringGenerator m_resourceNameTable;
    UIStringGenerator m_ptsColorTable;
    UIStringGenerator m_ptsNameTable;
    unsigned int m_filterId;
    KFTTarget::eKFTType m_mode;
    KFTTarget::eKFTType m_object;
    int m_currentCell;
    eastl::vector<KFTRecord*, eastl::allocator> m_records;
    HelpDialog m_HelpDialog;
    size_t m_HelpIndex;
    bool m_bInToolMode;
    KFTInteractorManager m_InteractorManager;
    UISimulatorSupport::FireMarshall m_FireMarshall;
    UIObjectBase* m_parent;
    int m_PrevCameraMode;
    float m_PrevZoom;
    float m_PrevTilt;
    float m_PrevMinZoom;
    float m_PrevMaxZoom;
    float m_PrevMinTilt;
    float m_PrevMaxTilt;

private:
#if defined(EA_PLATFORM_REVOLUTION)
    InteractorModule::WiiMoteToGridInteractor m_WiiMoteToGridInteractor;
    InteractorModule::CursorMovementTracker m_CursorTracker;
    EVec2 m_CursorPoint;
#endif
};

#endif

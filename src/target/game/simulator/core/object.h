#ifndef TARGET_GAME_SIMULATOR_CORE_OBJECT_H
#define TARGET_GAME_SIMULATOR_CORE_OBJECT_H

#include <EASTL/utility.h>
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/eroom_enums.h"
#include "target/game/simulator/core/object_enums.h"
#include "target/game/simulator/core/treesim_enums.h"
#include "target/game/simulator/objectdata/objfntableimpl_enums.h"
#include "target/game/simulator/qdata/objdefinition_enums.h"
#include "target/game/simulator/core/ctilept.h"
#include "common/base/core/e_locstring.h"
#include "target/game/byte_key_map.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/treesim.h"
#include "target/game/simulator/core/relmatrix.h"
#include "target/game/simulator/core/slots.h"
#include "target/game/simulator/core/tiles.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "target/game/simulator/core/objectmodule.h"
#include "objselector.h"
#include "objfntable.h"

class AnimateNewParam;
class BString2;
class Behavior;
struct BehaviorNode;
class CTilePt;
class CatalogResource;
class CompleteGoalParam;
class DialogParam;
class ExpressionParam;
class FTilePt;
class FTileRect;
class FindGoodLocationParams;
class HierarchySite;
class ISimInstance;
class ITreeTable;
class KillSoundsParam;
class Neighbor;
struct ObjDefinition;
class ObjFnTable;
class ObjSelector;
class ObjectFolder;
class ObjectModule;
class ObjectSlot;
class PlacementSpec;
class PlaySoundParam;
class ReconBuffer;
class RelMatrix;
class RoutingSlot;
class SpriteSlot;
class StackElem;
class TileWalls;
namespace Weather
{
    struct Armor;
}
namespace Weather
{
    struct DamageEvent;
}
class XPrimParam;
class cXObject;

enum ObjectLightSource
{
    kOLS_None = 0,
    kOLS_Lamp = 1
};

enum ObjectHeight
{
    kObjHeightNone = 0,
    kObjHeightFence = 1,
    kObjHeightWall = 2,
    kObjHeightRoof = 3
};

enum ObjectCategory
{
    kObjCategoryUnknown = 0,
    kObjCategoryPhone = 1,
    kObjCategoryLevel = 2,
    kObjCategoryJob = 3,
    kObjCategoryBed = 4,
    kObjCategoryToilet = 5,
    kObjCategoryShower = 6,
    kObjCategoryBath = 7,
    kObjCategoryColumn = 8,
    kObjCategoryBaby = 9,
    kObjCategoryScenario = 10,
    kObjCategoryDoor = 11,
    kObjCategoryWindow = 12,
    kObjCategoryCounter = 13,
    kObjCategoryStove = 14,
    kObjCategoryFridge = 15,
    kObjCategorySink = 16,
    kObjCategoryStereo = 17,
    kObjCategoryComputer = 18,
    kObjCategoryDesk = 19,
    kObjCategoryFood = 20,
    kObjCategoryCar = 21,
    kObjCategoryPhonePlugin = 22,
    kObjCategoryPool = 23,
    kObjCategoryTransitionVehicle = 24,
    kObjCategoryCarpoolVehicle = 25,
    kObjCategoryScootableChair = 26,
    kObjCategoryNonScootableChair = 27,
    kObjCategoryPerson = 28,
    kObjCategoryTable = 29,
    kObjCategoryScenarioVisitor = 30,
    kObjCategoryRug = 31,
    kObjCategoryMusicSkillObj = 32,
    kObjCategoryLamp = 33,
    kObjCategoryOutsideTrashcan = 34,
    kObjCategoryTransitionPortal = 35,
    kObjCategoryTransitionCAS = 36,
    kObjCategoryTransitionInventory = 37,
    kObjCategoryPets = 38,
    kObjCategoryJobObject = 39,
    kObjCategoryTransitionCASDresser = 40,
    kObjCategoryTransitionDoorVIP = 41,
    kObjCategoryTransitionDoorLounge = 42,
    kObjCategoryPowerup = 43,
    kObjCategoryFoodProcessor = 44,
    kObjCategoryBookshelf = 45,
    kObjCategorySofa = 46,
    kObjCategoryBook = 47,
    kObjCategoryVacuumable = 48,
    kObjCategoryNewspaper = 49,
    kObjCategoryBlender = 50,
    kObjCategoryPlant = 51,
    kObjCategoryTV = 52,
    kObjCategoryBuildings = 53,
    kObjCategoryResourcePile = 54,
    kObjCategoryScratchingPost = 55,
    kObjCategoryCatnipToy = 56,
    kObjCategoryChewToy = 57,
    kObjCategoryFetchToy = 58,
    kObjCategorySocial = 59,
    kObjCategorySocialRouteMarker = 60,
    kObjCategoryPetfoodDish = 61,
    kObjCategoryCatDancer = 62,
    kObjCategoryDangleToy = 63,
    kObjCategoryTugOfWarToy = 64,
    kObjCategoryPetHouse = 65,
    kObjCategoryWallSegment = 66,
    kObjCategoryRoofSegment = 67,
    kObjCategoryHarvestableSource = 68,
    kObjCategoryHarvestableResource = 69,
    kObjCategoryTool = 70,
    kObjCategoryCraftingBench = 71
};

enum TFGL_ACTIONS
{
    TFGL_DONT_PLACE = 0,
    TFGL_SMOKE = 1,
    TFGL_OUT_OF_WORLD = 2,
    TFGL_FORCE = 3,
    TFGL_NO_FORCE = 4,
    TFGL_OVERLAPPING = 5
};

class EdithVariableSet
{
public:
    static const int kNumVariables = 72;
    static const int kMaxCategories = 18;

    typedef simstd::byte_key_map<kNumVariables, short> VariableMap;
    typedef simstd::byte_key_map<kMaxCategories, VariableMap> CategoryVariableMap;

    enum FastVariable
    {
        kFastFlags = 0,
        kFastLockoutCount = 1,
        kFastRoom = 2,
        kFastHidden = 3,
        kFastDirection = 4,
        kFastGraphic = 5,
        kFastScore = 6,
        kFastDirtyLevel = 7
    };

    static const int kFastArraySize = 8;
    static const signed short s_InvalidReference;
    static const unsigned char s_ForcedInstanceVarsCount = 18;
    static const bool s_VariablesUsed[kNumVariables];
    static const bool s_IsForcedInstanceVariable[kNumVariables];

public:
    EdithVariableSet();
    EdithVariableSet(const EdithVariableSet& edithVarSet);
    void Initialize(cXObject* pObject);
    ~EdithVariableSet();
    const signed short& operator[](int index) const;
    signed short& WriteVar(int index, short val);
    void ReconStream(ReconBuffer* r, int);
    signed short& Insert(const eastl::pair<size_t, short>& v);
    bool RemoveInstanceVariable(unsigned char index);
    void ShrinkToExactSize(VariableMap& mapToShrink);
    int ReconKeyBitSet(ReconBuffer* r, VariableMap::iterator it);
    void Reset();
    bool Contains(int index);
    static VariableMap* GetCategoryVariableMap(unsigned short categoryIndex);
    static VariableMap* CreateCategoryVariableMap(unsigned short categoryIndex);

private:
    friend class cXObject;

    VariableMap m_InstanceVariableMap;
    unsigned char m_Category;
    signed short m_FastArray[kFastArraySize];

    static CategoryVariableMap s_CategoryVariableMapSet;
    static signed char s_indexLookup[kNumVariables];
    static bool s_serializing;
    static bool s_bTaggedGraphicField;
};

#define HILITE_MASK 0x1f

class cXObject : public TreeSim
{
public:
    static const int kNumTemps = 8;

    enum ObjectData
    {
        kObjDataGraphic = 0,
        kObjDataDirection = 1,
        kObjDataContainerID = 2,
        kObjDataSlotNum = 3,
        kObjDataAllowedHeightFlags = 4,
        kObjDataWallAdjacencyFlags = 5,
        kObjDataRouteID = 6,
        kObjDataRoomImpact = 7,
        kObjDataFlags = 8,
        kObjDataLooseArrival = 9, // nonzero: end a route without turning to its final direction
        kObjDataRoutePenalty = 10,
        kObjDataObjectID = 11,
        kObjDataWallPlacementFlags = 13,
        kObjDataHierSlotNum = 14,
        kObjDataRepairState = 15,
        kObjDataLightSource = 16,
        kObjDataWalkRunStyle = 17,
        kObjDataAge = 18,
        kObjDataActionIndex = 20,
        kObjDataBirthMinute = 21,
        kObjDataTurnIncrement = 23,
        kObjDataBirthHour = 24,
        kObjDataLockoutCount = 25,
        kObjDataHierContainerID = 26,
        kObjDataWeight = 27,
        kObjDataSupportStrength = 28,
        kObjDataRoom = 29,
        kObjDataRoomPlacement = 30,
        kObjDataPrepScore = 31,
        kObjDataCookScore = 32,
        kObjDataSurfaceScore = 33,
        kObjDataHidden = 34,
        kObjDataAnimIndex = 35,
        kObjDataDisposeScore = 36,
        kObjDataWashDishScore = 37,
        kObjDataEatingSurfaceScore = 38,
        kObjDataDirtyLevel = 39,
        kObjDataFlags2 = 40,
        kObjDataCurrentValue = 41,
        kObjDataPlacementFlags = 42,
        kObjDataMovementFlags = 43,
        kObjDataBirthYear = 45,
        kObjDataBirthMonth = 46,
        kObjDataBirthDay = 47,
        kObjDataAgeInMonths = 48,
        kObjDataUnknown49 = 49,
        kObjDataCheckTreeResult = 50,
        kObjDataLightingContribution = 51,
        kObjDataSnapResult = 52,
        kObjDataWallBlockFlags = 53,
        kObjDataPlacementConflictID = 54,
        kObjDataColorIndex = 55,
        kObjDataObjAnimFlags = 56,
        kObjDataObjectVersion = 58,
        kObjDataCategory = 59,
        kObjDataSimIndependent = 60,
        kObjDataServingSurfaceScore = 61,
        kObjDataUseCount = 62,
        kObjDataExclusivePlacementFlags = 63,
        kObjDataGardeningScore = 64,
        kObjDataScore = 66,
        kObjDataLastSlotNum = 67,
        kObjDataCatalogID = 68
    };

    enum CheckTreeResult
    {
        kCheckTreeResultOn = 0,
        kCheckTreeResultHidden = 1,
        kCheckTreeResultGrey = 2,
        kCheckTreeResultGreen = 3,
        kCheckTreeResultYellow = 4,
        kCheckTreeResultRed = 5
    };

    enum BuildState
    {
        kBuildStateCompleted = 0,
        kBuildStateUnknown1 = 1,
        kBuildStateBeginning = 2,
        kBuildStateRepair1 = 3,
        kBuildStateRepair2 = 4,
        kBuildStateOtherCompletedMin = 5
    };

    static const int kSemiAttrCurrentGraphicState = 1;

    enum ShortOwnerCombo
    {
        kComboMyObjectID = 0,
        kComboStackObjID = 1,
        kComboFirstTemp = 2,
        kComboLastTemp = 9,
        kComboFirstLocal = 10,
        kComboLastLocal = 17,
        kComboFirstParam = 18,
        kComboLastParam = 25,
        kComboLiteralZero = 126
    };

    enum ObjAnimFlags
    {
        kUseObjAnimTable = 1 << 0,
        kRunImmediate = 1 << 1,
        kObjAnimRestart = 1 << 2,
        kObjAnimEngaged = 1 << 3
    };

    enum MiscFlag
    {
        kMF_HiliteSelected = 1 << 1,
        kMF_Dead = 1 << 6,
        kMF_Initialized = 1 << 7,
        kMF_HasError = 1 << 8,
        kMF_Unknown9 = 1 << 9,
        kMF_InCleanup = 1 << 11,
        kMF_KillNoCleanup = 1 << 12
    };

public:
    virtual ~cXObject();
    virtual TreeReturnCode TryElement(StackElem* elem, short prim, XPrimParam* param);
    virtual void Error(short);
    virtual NodeAction HandleBreakpoint(StackElem* elem, BehaviorNode*);
    virtual bool Simulate(int ticks);
    virtual SpriteSlot& GetSpriteSlot();
    virtual SpriteSlot& GetSpriteSlot(unsigned int index);
    virtual void TransitionToNewHouse(short TargetHouse, short TransMode, short);
    virtual void Cleanup(cXObject* other);
    virtual bool GosubObjectTree(cXObject* other, short* stck, short treeID, bool);
    virtual void Initialize();
    virtual void Reset(bool simonce);
    virtual void PostLoad(int, Globs::TransitionType transitionType);
    void Kill() { fModule->KillObject(fID); }
    int GetNumAttr() { return fNumAttr; }
    int GetNumSemiAttr() { return fNumSemiAttr; }
    int GetNumStaticAttr() { return fNumStaticAttr; }
    bool RunTree(const char* treeName, short stackObjectID, short* locals)
    { return RunTree(GetBehavior(), stackObjectID, treeName, locals); }
    int GetHilite() { return fMiscFlags & HILITE_MASK; }
    void SetMiscFlag(cXObject::MiscFlag f, bool on)
    {
        fMiscFlags &= ~f;
        if (on)
        {
            fMiscFlags |= f;
        }
    }
    bool GetMiscFlag(cXObject::MiscFlag f) { return (fMiscFlags & f) != 0; }
    bool GetObjAnimFlag(cXObject::ObjAnimFlags flag) { return (flag & GetData(kObjDataObjAnimFlags)) != 0; }
    void SetObjAnimFlags(int flags) { SetData(kObjDataObjAnimFlags, GetData(kObjDataObjAnimFlags) | flags); }
    void SetDirectControl(bool b) { m_bDirectControl = b; }
    cXObject* GetSyncObject() { return m_SyncObject; }
    void ClearSyncObject() { m_SyncObject = NULL; }
    bool WaitingForSync() { return m_WaitingForSync; }
    void SetSyncAnimStartFrame(int f) { m_SyncAnimStartFrame = f; }
    bool RunTree(const char* treeName) { return RunTree(GetBehavior(), 0, treeName, NULL); }
    static bool GetFreeWill() { return sFreeWill; }
    static bool GetFreeWillClassic() { return sFreeWillClassic; }
    virtual void PreSave() {}
    virtual void ApplyDamage(const Weather::DamageEvent& damage, short nArmorMultiplier);
    virtual void CalcArmorAgainstDamage(const Weather::DamageEvent& damage, Weather::Armor& armor);
    virtual void Turn(int notches);
    virtual void Pickup();
    virtual bool CanPlace(const FTilePt& loc, int level, cXObject* container, int slotNum);
    virtual void Place(const FTilePt& loc, int level, cXObject* container, int slotNum);
    virtual bool IsPartOfMe(cXObject* obj);
    virtual bool UserCanPlace(const FTilePt& newLoc, int inLevel, cXObject* ontop, int slotNum);
    virtual void UserPlace(const FTilePt& loc, int inLevel, cXObject* ontop, int slotNum);
    virtual bool UserCanPickup();
    virtual void UserPickup(bool);
    virtual bool UserCanDelete();
    virtual void ComputeRect(const FTilePt& inCenter, FTileRect* _outRect);
    virtual void ForceLocation();
    virtual bool ContainsData(int index);
    virtual unsigned char GetColorIndex() const;
    virtual unsigned char SetColorIndex(unsigned char index);
    virtual bool IsInteractionTile(bool inWorldOnly);
    virtual void GetNumTiles(int& x, int& y);
    int HierCountSlots() { return fHierSlots.size(); }
    bool RequiresWallAdjacency() { return GetFnTable()->GetTreeID(kOEP_wallAdjacencyChanged) != 0; }
    ObjFnTable* GetFnTable() const { return fObjSel->GetFnTable(); }
    signed short GetTreeID(ObjEntryPoint ep) const { return GetFnTable()->GetTreeID(ep); }
    void SetElevation(float e) { fElevation = e; }
    bool IsOccupied() { return (fData[kObjDataFlags] & kObjFlagOccupied) != 0; }
    bool IsStructure() { return GetType() == kObjTypeStructure; }
    bool IsPortal() { return GetType() == kObjTypePortal && GetPortal() != NULL; }
    bool IsWindow() { return GetType() == kObjTypePortal && GetTreeID(kOEP_portal) == 0; }
    bool IsDoor()
    { return GetType() == kObjTypePortal && GetHeight() == kObjHeightWall && GetTreeID(kOEP_portal) != 0; }
    bool IsGate()
    { return GetType() == kObjTypePortal && GetHeight() == kObjHeightFence && GetTreeID(kOEP_portal) != 0; }
    bool IsRoof() { return GetType() == kObjTypeRoofs; }
    bool IsHutObject() { return GetType() == kObjTypeHutObject; }
    CatalogResource* GetCachedObjectCatalogResource() { return fCatalogResource; }
    void ClearCachedObjectCatalogResource() { fCatalogResource = NULL; }
    void SetData(int i, short v) { fData.WriteVar(i, v); }
    void SetTemp(int i, short v) { fTemp[i] = v; }
    void SetAttr(int i, short v) { fAttrs[i] = v; }
    void SetSemiAttr(int i, short v) { fSemiAttrs[i] = v; }
    void SetStaticAttr(int i, short v) { fStaticAttrs[i] = v; }
    ObjectFolder* GetFolder() { return fObjSel->GetFolder(); }
    bool SimIndependent() { return fData[kObjDataSimIndependent] != 0; }
    void EnableSim(bool b) { fModule->SetSimFlag(fID, ObjectModule::kSF_Enabled, b); }
    bool IsSimEnabled() { return fModule->GetSimFlag(fID, ObjectModule::kSF_Enabled); }
    int GetIdleStatus() { return fModule->GetIdleStatus(fID); }
    void SetIdleStatus(int ticks) { fModule->SetIdleStatus(fID, ticks); }
    void ClearIdleStatus() { fModule->ClearIdleStatus(fID); }
    FTileRect& GetRect() { return fRect; }
    signed short GetData(int i) { return fData[i]; }
    signed short GetTemp(int i) { return fTemp[i]; }
    signed short GetAttr(int index) { return fAttrs[index]; }
    signed short GetSemiAttr(int i) { return fSemiAttrs[i]; }
    signed short GetStaticAttr(int i) { return fStaticAttrs[i]; }
    ObjectModule* GetModule() { return fModule; }
    signed short GetDirecion() { return GetData(kObjDataDirection); }
    signed short GetReverseDirecion() { return (GetData(kObjDataDirection) + 4) % kTileDirectionCount; }
    signed short GetStyle() { return GetDef()->objectStyle; }
    signed short GetHeight() { return GetDef()->objectHeight; }
    int CountObjectSlots() { return HierCountSlots() - 1; }
    cXObject* GetContainedObject(int index)
    {
        ObjectSlot* s = GetObjectSlot(index);
        return s ? GetObjectFromID(s->GetObjectID()) : NULL;
    }
    unsigned short GetRoom() const { return fData[kObjDataRoom]; }
    ObjDefinition* GetDef() { return fDef; }
    signed short GetType() const { return fDef->type; }
    signed short GetID() { return fID; }
    void SetID(short id) { fID = id; }
    void GetLocation(FTilePt* p) const { *p = fLocation; }
    FTilePt& GetLocation() { return fLocation; }
    float GetElevation() { return fElevation; }
    ITreeTable* GetTreeTab() { return fObjSel->GetTreeTable(); }
    ObjSelector* GetSelector() { return fObjSel; }
    ObjSelector* GetSelector() const { return fObjSel; }
    Behavior* GetBehavior() { return fObjSel->GetBehavior(); }
    bool IsMultiTile() { return !fDef->IsSingleTile(); }
    signed short GetFlags() { return fData[kObjDataFlags]; }
    signed short GetWallPlacementFlags() { return fData[kObjDataWallPlacementFlags]; }
    signed short GetPlacementFlags() { return fData[kObjDataPlacementFlags]; }
    RelMatrix& GetRelMatrix() { return *fInstMatrix; }
    int GetNumRoutingSlots() { return fRoutingSlots.size(); }
    RoutingSlot* GetRoutingSlot(int i) { return &fRoutingSlots[i]; }
    void SetRoutingSlot(int i, const RoutingSlot& slot) { fRoutingSlots[i] = slot; }
    int GetBuildModeType() { return fObjSel->GetMasterSelector()->GetDefinition()->buildModeType; }
    bool CanContributeLight() { return (fData[kObjDataFlags2] & kObjFlag2CanContributeLight) != 0; }
    int GetLightingContribution() { return fData[kObjDataLightingContribution]; }
    ObjectLightSource GetObjectLightSource() { return (ObjectLightSource)fData[kObjDataLightSource]; }
    bool IsBurning() { return (fData[kObjDataFlags] & kObjFlagBurning) != 0; }
    bool CanBurn() { return (fData[kObjDataFlags2] & kObjFlag2CanBurn) != 0; }
    bool IsBeingKilled() { return (fData[kObjDataFlags] & kObjFlagBeingKilled) != 0; }
    bool IsFireproof() { return (fData[kObjDataFlags] & kObjFlagFireproof) != 0; }
    bool WaterSurfacePlacement() { return (fData[kObjDataPlacementFlags] & kPlacementFlagWaterSurface) != 0; }
    bool HasZeroExtent() { return (GetFlags() & kObjFlagZeroExtent) != 0; }
    bool IsInFloor() { return (GetFlags() & kObjFlagInFloor) != 0; }
    bool CanIntersectPeople()
    {
        return HasZeroExtent() ? (GetFlags() & kObjFlagNoPersonIntersection) == 0 :
                                 (GetFlags() & kObjFlagAllowPersonIntersection) != 0;
    }
    bool IsChair() { return GetFnTable()->GetTreeID(kOEP_sit) != 0; }
    cXObject* GetObjectFromID(short id) { return fModule->GetObjectFromID(id); }
    cXObject* GetNext() { return fNext; }
    void SetNext(cXObject* n) { fNext = n; }
    cXObject* GetFirst() { return fModule->GetFirst(); }
    static void SetOverrideDialogReturnCode(TreeReturnCode c) { overrideDialogReturnCode = c; }

    virtual bool HaveGraphicsBeenTagged()
    {
        if (m_taggedGraphicsField)
        {
            m_taggedGraphicsField = false;
            return true;
        }
        return false;
    }
    virtual void TagGraphicsField() { m_taggedGraphicsField = true; }
    const char* GetName() const { return fObjSel->GetName(); }
    virtual void ReconStream(ReconBuffer* r, int version, bool placeHolder);
    virtual int ReconType();
    static int GetPersonWidth();
    static signed short GetGlobalInitTreeID();
    static signed short GetGlobalMainTreeID();
    cXObject(ObjSelector* selector, ObjectModule* module);
    void JustBorn();
    void SetHilite(int newHilite);
    signed short GetCurrentValue();
    bool IsBuilt();
    float GetUnknownBuiltFraction();
    static void SetFreeWill(bool b);
    static void SetFreeWillClassic(bool b);
    void DayPassed();
    void ApplyDepreciation();
    void UpdateAge();
    cXObject* GetObstacleAtLocation(FTilePt& loc, int level, bool findPortal);
    cXObject* GetRootObject(FTilePt& loc, int level);
    void GetPlacementInfo(FTilePt* loc, int* level, cXObject** container, short* slotNum, bool* inWorld);
    bool IsInWorld() const;
    void GetPlacementSpec(PlacementSpec* ps);
    cXObject* GetNextObjectSibling();
    cXObject* GetPrevObjectSibling();
    cXObject* HierGetParent();
    void HierSetSite(const HierarchySite* newsite);
    cXObject* HierGetChild(int number);
    void HierGetSite(HierarchySite* site);
    void HierSever();
    cXObject* HierGetObject(const HierarchySite* site);
    bool IsContained();
    signed short GetContainerID();
    signed short GetContainedSlotNum();
    cXObject* GetContainer();
    ObjectSlot* GetObjectSlot(int index);
    void ExtractContainedSims();
    bool TestPlace(PlacementSpec* ps);
    void Place(PlacementSpec* ps);
    bool CanPlaceSingleTile(const FTilePt& loc, int level, cXObject* container, int slotNum);
    void UpdateChairFacing();
    static void UpdateChairFacing(ObjectModule* module, int x, int y, int level);
    bool TestIntersection(FTilePt& loc, int inLevel);
    void SetLocation(const FTilePt& loc, int inLevel);
    float CalcShortDistance(cXObject* to) const;
    float CalcAverageDistance(cXObject* to) const;
    float CalcShortDistanceIn16thsOfTiles(cXObject* to);
    float CalcDistanceWithPentalties(cXObject* to) const;
    void ReconHeader(ReconBuffer* r, int version);
    void ReconSlots(ReconBuffer* r, int version);
    bool FindGoodLocation(const FindGoodLocationParams& fglp, FTilePt* outLoc);
    void UpdateWallAdjacency();
    int GetTileWidth();
    void GetMultiTileSize(int* width, int* height);
    bool IsInteractionLeader();
    cXObject* GetInteractionLeader();
    bool IsDeletedByEvict();
    bool IsFromCatalog();
    bool GetWasPlacedByPlayer() const;
    void SetWasPlacedByPlayer(bool value);
    void SetBeingKilled(bool value);
    TileWallsSegment GetRequiredSegment();
    bool CanChooseAutonomously();
    void UpdateSimFlags();
    int GetWallBlockFlags();
    static int GetWallBlockFlagsAtTile(const CTilePt& pt, int direction);
    FTilePt GetAverageLocation() const;
    int GetLevel() const;
    void SetLevel(int level);
    CTilePt GetCTilePt() const;
    TileWalls GetWalls() const;
    TreeReturnCode SyncObjectIsReady(signed char data_arg, float* animPosOverrideSecs);
    bool SetSyncObject(signed char data_arg, cXObject* owner_object);
    bool SyncObjectIsReady(float* animPosOverrideSecs);
    bool RunTree(ObjEntryPoint ep, short stackObjectID, short* locals);
    bool IsVehicle();
    bool IsPerson();
    void ClearAttributes();
    static void SimObjectPlaced(ISimInstance* pInstance);
    bool IsOwnedBy(Neighbor* n);
    CatalogResource* GetObjectCatalogResource();
    ELocString GetObjectCatalogName();
    ELocString GetObjectCatalogShortName();
    void SetObjAnimFlag(cXObject::ObjAnimFlags flag, bool on);
    void CalcRoomScoreImpact();
    void HandleError();
    void GetErrorText(StringBuffer& text);
    void ClearErrorFlags();
    bool AllowIdleOptimization();
    TreeReturnCode TryUserEvent(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryTestObjectType(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryIsPersonInArea(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryFindGoodLocation(StackElem* elem,
                                       XPrimParam* param,
                                       TFGL_ACTIONS* action,
                                       FTilePt* pStart,
                                       int* pLevel,
                                       short* relID);
    TreeReturnCode TrySetBalloon(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryCallNamedTree(StackElem* elem, XPrimParam* param);
    void ParseUIString(BString2& rawText,
                       StackElem* elem,
                       short* stackVars,
                       ObjSelector** stackObjType,
                       bool bUseDefaultReplace);
    TreeReturnCode TryMakeActionString(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryPushAction(StackElem* elem, XPrimParam* xparam);
    TreeReturnCode TryFind5WorstMotives(StackElem* elem, XPrimParam* xparam);
    TreeReturnCode TryRelationship2(StackElem* elem, XPrimParam* _param);
    TreeReturnCode TryRelationship(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryTutorial(StackElem* elem, XPrimParam* xparam);
    TreeReturnCode TryBurn(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryCreateObject(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryPreloadObject(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryDropOnto(StackElem* elem, XPrimParam* param);
    TreeReturnCode TrySnapObject(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryBudget(StackElem* elem, XPrimParam* param);
    TreeReturnCode TrySetToNext(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryFindFunctionalObject(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryCallFunctionalTree(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryGenericSimCall(StackElem* elem, XPrimParam* param);
    TreeReturnCode ShowAllObjectDialogs(StackElem* elem, XPrimParam*);
    void TransitionToLot(short target, short mode, short transitionID);
    void RewriteDialogParamIndices(DialogParam& dialogParam);
    TreeReturnCode TryDialog(StackElem* elem, XPrimParam* param, bool bParseUseDefaultReplace);
    TreeReturnCode TryKillObject(StackElem* elem, XPrimParam* param, short* pKillID);
    TreeReturnCode TryIdle(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryUpdate(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryGrab(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryTreeBreak(StackElem*, XPrimParam* param);
    TreeReturnCode TryRandom(StackElem*, XPrimParam* param);
    TreeReturnCode TryRoomEffect(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryCheckObject(StackElem*, XPrimParam* param);
    TreeReturnCode TryAnimateObject(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryCompleteGoal(StackElem*, CompleteGoalParam& goalParam);
    TreeReturnCode TryCameraControl(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryDistanceTo(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryDirectionTo(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryNotifyStackObject(StackElem* elem, XPrimParam*);
    TreeReturnCode TryParticleEffect(StackElem*, XPrimParam* param);
    TreeReturnCode TryMemory(StackElem* elem, XPrimParam* _param);
    TreeReturnCode TryPassiveInfluence(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryWantsAndFearsNotify(StackElem*, XPrimParam*);
    TreeReturnCode TryChangeWantFearTree(StackElem*, XPrimParam*);
    TreeReturnCode TrySetMotiveDelta(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryAnimate(StackElem* elem, const AnimateNewParam* param);
    TreeReturnCode TryKillSounds(StackElem* elem, KillSoundsParam* param);
    TreeReturnCode TryPlaySound(StackElem* elem, PlaySoundParam* param);
    bool RunTree(Behavior* beh, short stackObjectID, const char* name, short* locals);
    TreeReturnCode TryExpression(ExpressionParam* expression);
    void GetShortComboValue(unsigned char combo, short* owner, short* data);
    signed short GetValueFromShortOwnerCombo(unsigned char combo);
    void SetValueInShortOwnerCombo(unsigned char combo, short value);
    TreeReturnCode InterpValue(short ownerField,
                               short dataField,
                               const short** dataRef,
                               float** floatRef,
                               short* pResultValue,
                               short** dataRef2);
    TreeReturnCode InterpWriteValue(short ownerField, short dataField, const short** varToSet, short valueToWrite);
    TreeReturnCode TryDrop();
    TreeReturnCode TrySnap(StackElem* elem, XPrimParam* param);
    TreeReturnCode TrySnap(const FTilePt& loc,
                           int level,
                           cXObject* container,
                           int slotNum,
                           bool ignoreRooms,
                           int snapDirection,
                           bool useFootprint);
    TreeReturnCode TryHUDCreate(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryHUDAddItem(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryHUDManage(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryHUDData(StackElem*, XPrimParam*);
    TreeReturnCode TryCustomUI(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryLotTransition(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryFamilyInventory(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryListenForInput(StackElem* elem, XPrimParam* param);
    TreeReturnCode TrySyncAudio(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryNotifyPlans(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryManageClothing(StackElem* elem, XPrimParam* param);
    static void ChangeSelectedSimL();
    signed short CreateOOWObjectByGuid(int guid);

    static signed short overrideDialogReturnCode;

protected:
    signed short* fAttrs;
    int fNumAttr;
    signed short* fSemiAttrs;
    int fNumSemiAttr;
    signed short* fStaticAttrs;
    int fNumStaticAttr;
    signed short* fDynSpriteFlags;
    signed short fNumDynSprites;
    signed short fTemp[kNumTemps];
    EdithVariableSet fData;
    ObjectModule* fModule;
    cXObject* fNext;
    RelMatrix* fInstMatrix;
    signed short fID;
    FTilePt fLocation;
    float fElevation;
    FTileRect fRect;
    int fLevel;
    int fMiscFlags;
    ObjDefinition* fDef;
    ObjSelector* fObjSel;
    eastl::vector<ObjectSlot, eastl::allocator> fHierSlots;
    eastl::vector<RoutingSlot, eastl::allocator> fRoutingSlots;
    eastl::vector<SpriteSlot, eastl::allocator> fSpriteSlots;

private:
    friend class EdithVariableSet;
    friend class ObjectModule;

    bool m_bDirectControl;
    cXObject* m_SyncObject;
    float m_SyncTimeOut;
    bool m_WaitingForSync;
    int m_SyncAnimStartFrame;
    bool m_taggedGraphicsField;
    CatalogResource* fCatalogResource;

    static int sXDirTable[kTileDirectionCount + 1];
    static int sYDirTable[kTileDirectionCount + 1];
    static int gPersonWidth;
    static bool sFreeWill;
    static bool sFreeWillClassic;
    static BString2 sLastUserTypedName;
    static unsigned int sCameraAnimPending;
};

enum WallPlacementFlag
{
    kWallPlacementFlagRequireTopRight = 1 << 0,
    kWallPlacementFlagRequireBottomRight = 1 << 1,
    kWallPlacementFlagRequireBottomLeft = 1 << 2,
    kWallPlacementFlagRequireTopLeft = 1 << 3,
    kWallPlacementFlagProhibitCorner = 1 << 4,
    kWallPlacementFlagRequireCorner = 1 << 5,
    kWallPlacementFlagRequireDiagonal = 1 << 6,
    kWallPlacementFlagAllowDiagonal = 1 << 7,
    kWallPlacementFlagProhibitTopRight = 1 << 8,
    kWallPlacementFlagProhibitBottomRight = 1 << 9,
    kWallPlacementFlagProhibitBottomLeft = 1 << 10,
    kWallPlacementFlagProhibitTopLeft = 1 << 11,
    kWallPlacementFlagAllowFence = 1 << 12
};

enum RoomPlacement
{
    kRoomPlacementAnywhere = 0,
    kRoomPlacementOutside = 1,
    kRoomPlacementInside = 2
};

enum WallAdjacencyFlag
{
    kWallAdjacencyFlagTopLeft = 1 << 0,
    kWallAdjacencyFlagBottomRight = 1 << 1,
    kWallAdjacencyFlagTopRight = 1 << 2,
    kWallAdjacencyFlagBottomLeft = 1 << 3,
    kWallAdjacencyFlagMask = 0x3F
};

enum MovementFlag
{
    kMovementFlagUserCanMove = 1 << 1,
    kMovementFlagUserCanDelete = 1 << 3,
    kMovementFlagNotCloneable = 1 << 5
};

enum ExclusivePlacementFlag
{
    kExclusivePlacementFlagFloor = 1 << 0,
    kExclusivePlacementFlagWall = 1 << 1
};

enum PlacementError
{
    kPlacementErrorNone = 0,
    kPlacementErrorOutOfBounds = 1,
    kPlacementErrorBadLevel = 2,
    kPlacementErrorNotCentered = 3,
    kPlacementErrorRequiresCorner = 4,
    kPlacementErrorCannotBeInCorner = 5,
    kPlacementErrorRequiresWall = 6,
    kPlacementErrorWallInTheWay = 7,
    kPlacementErrorMustBeOutside = 9,
    kPlacementErrorMustBeInside = 10,
    kPlacementErrorObjectInTheWay = 11,
    kPlacementErrorObjectProhibitsWall = 12,
    kPlacementErrorNoSuchSlot = 13,
    kPlacementErrorTooHeavy = 14,
    kPlacementErrorMultiTileInSlot = 16,
    kPlacementErrorCannotBeOnFloor = 19,
    kPlacementErrorCannotBeOnGrass = 20,
    kPlacementErrorWallSegmentUnavailable = 22,
    kPlacementErrorRequiresDiagonalWall = 23,
    kPlacementErrorBadHeight = 24,
    kPlacementErrorCannotBeOnWater = 27,
    kPlacementErrorMustBeOnWater = 28,
    kPlacementErrorUnknown30 = 30,
    kPlacementErrorUnknown31 = 31,
    kPlacementErrorMustBeOnCounter = 36,
    kPlacementErrorNotMovable = 37,
    kPlacementErrorInUse = 38,
    kPlacementErrorCannotEditTile = 39
};

extern int gPlacementError;
extern cXObject* gPlacementConflict;

#endif

#ifndef TARGET_GAME_GLOBAL_H
#define TARGET_GAME_GLOBAL_H

#include "common/base/core/e_locstring.h"
#include "common/base/core/e_string.h"
#include "target/game/eorhouse.h"
#include "target/game/simulator/core/globs.h"

class AptViewer;
class BString2;
class CTilePt;
class CameraDirector;
class E3DWindow;
class ECheats;
struct ECntrMdlLkupTable;
class EGlobal;
class EHouse;
class EPictureInPicture;
class ERFont;
class ERQuickdata;
class ERShader;
class ESimsCam;
class ESpriteRender;
class ESpriteRenderMan;
class EVec2;
class EVec3;
class EVec4;
class EVibrate;
class EdithDialogPrimitive;
class FTilePt;
class Family;
struct FenceSet;
struct FloorSet;
struct FloorTile;
class G2DTarget;
class IBaseSimInstance;
class ISimInstance;
class InteractionList;
namespace Level
{
    struct LevelData;
}
namespace Level
{
    struct LightingSequence;
}
namespace Level
{
    struct WorldData;
}
class Logger;
class ObjSelector;
class ObjectModule;
class OptionsRecon;
struct RelationshipTable;
struct SpriteIdToResIdNode;
class SpriteSlot;
class TRCTarget;
class UIAUDIOTarget;
class UIAnalog;
struct UIDBData;
class UIDBTarget;
class UIQDTarget;
class UIRouter;
class UIScreenManager;
struct WallSet;
struct WallTile;
class WantFearManager;
class cXObject;
class cXPerson;

enum eDrawTransparentObjects
{
    eDrawTransparentObjects_none = 0,
    eDrawTransparentObjects_roof = 1,
    eDrawTransparentObjects_hut_objects = 2
};

enum WantCategoryID
{
    kWantCategoryObjectGroup = 1,
    kWantCategoryCareer = 2,
    kWantCategorySkill = 3,
    kWantCategoryRelationship = 5,
    kWantCategoryMotive = 6,
    kWantCategoryFoodEffect = 7,
    kWantCategoryPetGame = 8,
    kWantCategoryPetTrick = 9
};

enum PlanSkill
{
    kPlanSkillCleaning = 9,
    kPlanSkillCooking = 10,
    kPlanSkillCharisma = 11,
    kPlanSkillMechanical = 12,
    kPlanSkillCreativity = 15,
    kPlanSkillBody = 17,
    kPlanSkillLogic = 18
};

class EGameStateId
{
public:
    enum Id
    {
        kNone = 0,
        kLiveMode = 1,
        kDummyMode = 2
    };

    EGameStateId() : m_id(kNone) {}
    EGameStateId(const EGameStateId& p0) { m_id = p0.m_id; }
    ~EGameStateId() {}
    EGameStateId(unsigned int id) { m_id = id; }

    operator unsigned int() const { return m_id; }

protected:
    unsigned int m_id;
};

#define GAME_VERSION "1.00"
#define CHEAT_VERSION "1.05"

struct ECheatVariables
{
    static const int kNoDebugOverride = 255;

    char m_ps2SystemExeName[32];
    char m_ps2SystemGameVersion[8];
    char m_ps2SystemVideoStandard[8];
    char m_ps2SystemHddPower[12];
    char m_textTestString[256];
    char m_debugCheatVersion[8];
    unsigned char m_debugOverrideNghTutorialStage;
    unsigned char m_debugOverrideNghTutorialHouse;
    bool m_debugEnableDisplayAnimNames;
    bool m_debugEnableAnimPreloadChecks;
    bool m_debugDontCheckSavegameVersion;
    bool m_debugEnable3DWallFade;
    bool m_debugDisplayPerformanceMetrics;
    bool m_debugDisplayTextBoundaries;
    bool m_debugDisplayMotiveValues;
    bool m_debugDisableEdithDialogs;
    bool m_debugEnableModalDialogTimeout;
    bool m_debugDisableObjectHighlighting;
    bool m_debugEnableAllLotSelectMap;
    bool m_enableWin32EmulateXBoxButtons;
    bool m_enableWin32EmulateNGCButtons;
    bool m_enableWin32EmulatePS2AsiaButtons;
    bool m_debugEnableFlashBoundingBoxes;
    bool m_debugEnableFlashDebugMessages;
    bool m_debugEnableAptDebugger;
    bool m_debugEnableHDDSupport;
    unsigned char m_debugSkipToLot;
    bool m_debugWantsAndFearsLogAutoCapture;
    bool m_debugEnableDignostics;
    bool m_enableBuildPastFireCode;
    bool m_debugSkipAssertWaitForButton;
    bool m_debugDefaultVibrationOff;
    bool m_debugSequenceLots;
    float m_debugSequenceLotsMinSec;
    float m_debugSequenceLotsMaxSec;
    bool m_debugSequenceLotsFastForward;
    bool m_debugForceAutoSkinchange;
    bool m_debugShowMissingAssets;
    bool m_debugEnableOverride;
    bool m_enableAllInteractors;
    bool m_disablePetWantsBalloons;
    bool m_enablePlayerSelectablePets;
    bool m_disableAllPassiveInfluenceMotives;
    bool m_disable_PI_MFJH;
    bool m_disable_PI_AllButMFJH;
    bool m_traceSetMotiveDelta;
    bool m_enableUnevenTerrain;
    bool m_enableIK;
    bool m_disableAdditionalRayCasting;
    bool m_enableMidFadeFlags;
    bool m_cheatEnableFreeItems;
    bool m_cheatShowSelectorNames;
    bool m_cheatEnableClothingCatalog;
    bool m_cheatEnableAllObjectsMoveable;
    bool m_cheatEnableCheatMenu;
    bool m_cheatIgnoreDamage;
    int m_alternative_blueprint_grid;
    bool m_bUseAlternateMainMenu;
    bool m_casEnableDefaultAsMale;
    bool m_casEnableSimNpcEditing;
    bool m_casEnableIconEditing;
    bool m_casExtraDebugInfo;
    bool m_casEnableTweaking;
    bool m_disableShowerCurtain;
    bool m_casEnable;
    bool m_disableSlideShow;
    bool m_display_game_assets_in_cas;
    bool m_audioEnableSound;
    bool m_configForceSyncHeadRevisionQdata;
    bool m_configSkipStartupMovies;
    bool m_configSkipIntroMovie;
    bool m_configSkipMaxisLogo;
    bool m_configSkipStartScreen;
    bool m_configSkipLotIntro;
    bool m_configJuiceDisable;
    bool m_ShowFireCodeValues;
#if defined(EA_PLATFORM_REVOLUTION)
    bool m_StopReadingDPD;
    bool m_UseDpdPanning;
    bool m_UseMultiPassShaders;
    bool m_UseNewShaderSystem;
    bool m_UseCPUSmoothSkins;
    bool m_UseWiiVertexIntensity;
#else
    static const bool m_StopReadingDPD = true;
#endif
};

extern bool gbDrawUI;
extern bool gbUpdateUI;

class EGlobal
{
public:
    enum PlayerCheat
    {
        kPlayerCheatGnome = 0,
        kPlayerCheatMaxMotives = 1,
        kPlayerCheatAdvanceTime = 2,
        kPlayerCheatChangeSkill = 3,
        kPlayerCheatCreditsPhoto = 4,
        kPlayerCheatBonusBlouse1 = 5,
        kPlayerCheatBonusBlouse2 = 6,
        kPlayerCheatBonusJumpsuit = 7,
        kPlayerCheatTikiHead = 8,
        kPlayerCheatAllPlans = 9,
        kPlayerCheatAllTools = 10,
        kPlayerCheatFood = 11,
        kPlayerCheatResources = 12,
        kPlayerCheatMaxInventory = 13,
        kPlayerCheatAllLots = 14,
        kPlayerCheatMapPieces = 15,
        kPlayerCheatHieroglyphics = 16,
        kPlayerCheatMaxRelationship = 17,
        kPlayerCheatRepairObjects = 18,
        kPlayerCheatRepairClothing = 19,
        kPlayerCheatRegrowPlants = 20,
        kPlayerCheatEarthquake = 21,
        kPlayerCheatNonShipping = 22,
        kPlayerCheatUnknown23 = 23
    };

    static const int kNumCheats = 24;
    static const int kCheatLength = 6;

public:
    const FloorSet& GetFloorSet() const { return *_pFloorSet; }
    const WallSet& GetWallSet() const { return *_pWallSet; }
    const FenceSet& GetFenceSet() const { return *_pFenceSet; }
    void SetUIDrawEnable(bool enable) const { gbDrawUI = enable; }
    bool IsUIDrawEnabled() const { return gbDrawUI; }
    void SetUIUpdateEnable(bool enable) const { gbUpdateUI = enable; }
    bool IsUIUpdateEnabled() const { return gbUpdateUI; }
    void SetListenFlag(bool bListen) { m_bListenToController = bListen; }
    void SetTransitionType(Globs::TransitionType type) { m_TransitionType = type; }
    Globs::TransitionType GetTransitionType() const { return m_TransitionType; }
    bool IsTransitionLoad(Globs::TransitionType type)
    {
        bool isLoad = true;
        switch (type)
        {
            case Globs::kTTViaPortal:
            case Globs::kTTViaMap:
                return true;
            default:
                return false;
        }
        return isLoad;
    }
    bool IsTransitionLoad() { return IsTransitionLoad(m_TransitionType); }
    void SetPreviousLot(int lot) { m_PreviousLot = lot; }
    int GetPreviousLot() const { return m_PreviousLot; }
    void SetTransitionID(int id) { m_TransitionID = id; }
    int GetTransitionID() const { return m_TransitionID; }
    signed short GetTransitioningNeighborID() const { return m_nTransitionSelectedNeighborID; }
    void SetTransitioningNeighborID(short id) { m_nTransitionSelectedNeighborID = id; }
    void ClearPlayerCheats() { m_globPlayerCheats = 0; }
    unsigned short GetAllPlayerCheatsMask() const { return m_allCheatBtnMask; }
    unsigned short GetPlayerCheatsMask(int cheat) const { return m_globCheatMask[cheat]; }
    unsigned short GetPlayerCheatsSequence(int cheat, int btn) const { return m_globCheatSequence[cheat][btn]; }
    bool InNPCEditorBasedToolMode() { return Cheats.m_casEnableSimNpcEditing || Cheats.m_casEnableIconEditing; }
    bool IsFastForwardEnabled() { return m_fastForwardEnable; }
    void SetFastForwardEnable(bool enable) { m_fastForwardEnable = enable; }
    ~EGlobal();
    EGlobal();
    void SetAuthorModeCheats();
    unsigned int GetGameFontID() const;
    void LoadIntroRequirements();
    void LoadPreGlobalRequirements();
    void SetDefaults();
    static void SetupSubstitutionStrings();
    void Reset();
    void SetCurHouse(int house);
    void ClearCurHouse();
    E3DWindow* GetWin();
    void SetCam(ESimsCam*);
    ESimsCam* GetCam();
    void SetCameraDirector(CameraDirector*);
    void UpdateCamera();
    void TransformToWorld(const EVec2& vScreenIn, EVec3& vWorldOut);
    ELocString GetLiveModeMenuUIString(const char*) const;
    ELocString HouseNameText(const char* pRef);
    ELocString HouseIntroText(const char*) const;
    unsigned int GetHouseLevelId(const char* houseName);
    unsigned int GetHouseGrassShaderId(const char* houseName);
    const Level::LightingSequence* GetHouseLightingSequence(int lotNum) const;
    const Level::LightingSequence* GetCurrentHouseLightingSequence() const;
    const Level::LightingSequence* GetDefaultLightingSequence() const;
    const Level::LevelData* GetLevelData(int lotNum) const;
    const Level::LevelData* GetCurrentLevelData() const;
    const Level::WorldData* GetWorldData() const;
    ELocString GetNewUIString(const char* pRef, const char* pDefault);
    ELocString GetGenderString(const char* pRef, bool bMale);
    ELocString GetPDAString(const char* pRef);
    ELocString GetWantFearCategoryString(int categoryId, int itemId);
    RelationshipTable* GetRelationshipTableRow(unsigned int guid);
    ELocString GetMemCardString(const char* pRef);
    size_t ConvertToShiftJIS(const unsigned short* src, unsigned short* dst, size_t dstSize) const;
    void GetNghFamilyName(BString2& name) const;
    void GetNghHouseName(BString2& name);
    int GetFloorIndex(const FloorTile* pTile) const;
    int GetWallIndex(const WallTile* pTile) const;
    cXPerson* GetSelectedPerson() const;
    void SetSelectedPerson(cXPerson* newSelection);
    bool IsPlayerInSocialMode(int) const;
    int GetFamilyIndexOfPerson(ObjectModule* pObjMod, Family* family, const cXPerson* sel) const;
    cXPerson* FindNextInFamily(Family* family, int startIndex, cXPerson* sel, bool includeAtWork);
    void AdvanceSelectedPerson();
    cXPerson* FindNextSelectablePerson(cXPerson* sel, bool includeAtWork);
    bool SelectPrevInFamily(Family* family, int startIndex);
    void ReverseSelectedPerson();
    void GetCursorPosAsFtile(FTilePt& pOut) const;
    void DestroyInstance(IBaseSimInstance** ppInstance);
    void AllocInstance(cXObject* pObject);
    void AllocPersonInstance(cXPerson* pPerson) const;
    ESpriteRender* AllocSpriteRenderer(cXObject* pSprite);
    void FreeSpriteRenderer(cXObject* pObj);
    void UpdateSpriteRenderer(SpriteSlot* pSprite);
    const SpriteIdToResIdNode* ConvertSpriteIdToResId(unsigned int id);
    ECntrMdlLkupTable& GetCounterModelTable();
    void LoadSelectorData(ObjSelector* sel, bool bWait) const;
    void UnloadSelectorData(ObjSelector* sel) const;
    void RecalcHouse();
    void BeginSaveGame() const;
    void EndSaveGame() const;
    bool CheckForZeroExtentOverride(const CTilePt& pt, const cXObject* pObjToIgnore) const;
    bool CheckForZeroExtentOverride(cXObject* pObj) const;
    void SetBackgroundColor(float r, float g, float b) const;
    void ResetBackgroundColor() const;
    void UseOptionsScreenAdjustXY() const;
    unsigned int GetPlayerCheats() const;
    bool IsPlayerCheatOn(int nCheat) const;
    void TogglePlayerCheat(int cheat);
    void InitPlayerCheats();
    int TryAutoMapPlayer() const;
    bool IsSaveGameEnabled() const;
    void SetStartStallTimer();
    void TraceStallTimer(char*);

private:
    unsigned short m_allCheatBtnMask;
    unsigned short m_globCheatSequence[kNumCheats][kCheatLength];
    unsigned short m_globCheatMask[kNumCheats];
    unsigned int m_globPlayerCheats;

public:
    EGameStateId _curGameState;
    float _global_house_offx;
    float _global_house_offy;
    int ngh_offset;
    int m_casIntroCamType;
    AptViewer* _pAptViewer;
    unsigned char _playerInteractorType[2];
    cXPerson* _pSelectedSim;
    EHouse* _pCurHouse;
    int m_renderPass;
    ESimsCam* _pCurCam;
    const FloorSet* _pFloorSet;
    const WallSet* _pWallSet;
    const FenceSet* _pFenceSet;
    CameraDirector* _pCurCameraDirector;
    ERQuickdata* m_pUiData;
    ERQuickdata* m_pUrbzUiData;
    ERQuickdata* m_pSpriteIdToResId;
    ERQuickdata* m_pTileData;
    ERQuickdata* m_waveDataTable;
    ERQuickdata* m_pCASQuickdata;
    ERQuickdata* m_pWorldQuickdata;
    ERShader* m_pWhiteShader;
    ERShader* m_pBlackShader;
    ERFont* m_pFont;
    ERFont* m_pFontShadowed;
    ESpriteRenderMan* m_pSpriteMan;
    EPictureInPicture* m_pPiP;
    EVibrate* m_pVibrate;
    ECheats* m_pCheats;
    CameraDirector* m_pCameraDirector;
    WantFearManager* m_pWantFearMan;
    UIQDTarget* m_pUIQDTarget;
    UIDBTarget* m_pUIDBTarget;
    UIRouter* m_pRouter;
    UIAUDIOTarget* m_pUIAUDIOTarget;
    UIAnalog* m_pUIAnalog;
    G2DTarget* m_pG2DTarget;
    UIScreenManager* m_pUIScreenManager;
#if defined(EA_PLATFORM_REVOLUTION)
    TRCTarget* m_pTRCTarget;
#endif
    EdithDialogPrimitive* m_pEdithDialogPrim;
    OptionsRecon* m_pOptionsRecon;
#if defined(EA_PLATFORM_REVOLUTION)
    bool m_bCacheDataset;
#endif
    Logger* m_pSystemLogger;

private:
    Globs::TransitionType m_TransitionType;
    int m_PreviousLot;
    int m_TransitionID;
    bool m_fastForwardEnable;

public:
    eDrawTransparentObjects m_drawTransparentObjects;
    float m_vCameraRotDegrees;
    ECheatVariables Cheats;
    int m_playerFamilyNumber;
    bool m_loadLuaRunScript;
    EString m_luaScriptToRun;
    bool m_bGotoNeighborhoodMode;
    bool m_bGotoStartMode;
    bool m_bGotoTransportMode;
    int m_NeighborhoodHouseNum;
    bool m_bStoryModeTransferHouses;
    int m_StoryModeMoveIntoHouseNum;
    bool m_bStoryModeStart;
    bool m_bLanguageSelected;
    unsigned int m_aptUpdateCount;
    bool m_bDisableSave;
    bool m_bListenToController;
    unsigned int m_CheatCode;
    unsigned int m_lastSaveSize;
    unsigned int m_LastSavePercent;
    UIDBData* m_pTwoPlayerRecord;
    bool m_bKeepCurrentNGHLoaded;
    bool m_bAutotestIgnoreModalDialogs;
    bool m_bAutotestTurnOffTheDamnIntroCamBecauseItsFIngBROKEN;
    bool m_pauseMenuLockout;

private:
    signed short m_nTransitionSelectedNeighborID;

    static const int kInitialCheatValue = 0;
    static const int kFirstPlayerCheat = 10000;
};

void OrientObjectInstance(cXObject* pObj);
ISimInstance* GetObjectInstance(cXObject* pObj);
void CollectInteractionsForObject(cXObject* pXObj, InteractionList& mInteractions, int maxToAdd);
void CollectInteractionsForObject(cXObject* pXObj,
                                  InteractionList& mInteractions,
                                  cXPerson* pPerson,
                                  int maxToAdd,
                                  bool bSameTileOnlyInDC);
int GetSimulatorFunds();
bool SetSimulatorFunds(int funds);
int GetSimPetPoints();
void AddSimulatorFunds(int amount);
void SetUIStatusText(const char*, ...);
unsigned int GetClockCycleCount();
unsigned int LoadHousePreloadDataset(int n, char* s);
extern EGlobal _globals;
extern EVec4 _vBlueBack;
extern EVec4 _BLUEBLACK;
extern EVec4 _WHITE;
extern EVec4 _BLACK;
extern EVec4 _YELLOW;
extern EVec4 _BLUE;
extern EVec4 _RED;
extern EVec4 _GREEN;
extern EVec4 _CYAN;
extern EVec4 _MAJENTA;
extern EVec4 _GREAY;
extern EVec4 _LT_GREAY;
extern EVec4 _DK_GREAY;
extern EVec4 _ORANGE;
extern EVec4 _LT_BLUE;
extern EVec4 _PRESSED;

#endif

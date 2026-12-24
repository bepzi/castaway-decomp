#ifndef TARGET_GAME_UI_TARGETS_UISIMULATORSUPPORT_H
#define TARGET_GAME_UI_TARGETS_UISIMULATORSUPPORT_H

#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/core/uibase.h"
#include "common/base/core/e_nodelist.h"
#include "target/game/simulator/core/objselector_enums.h"

struct CatalogToken;
class ClothingItem;
struct FenceData;
class IGoalUnlock;
class ISimInstance;
struct IngredientToken;
class InventoryItem;
class InventoryItems;
struct InventoryTokens;
struct ObjDefinition;
class ObjSelector;
struct ObjectDefinition;
struct ResData;
namespace UISimulatorSupport
{
    class SelectorFilterFunctor;
}
class cXObject;

namespace UISimulatorSupport
{
    class TutorialGUIManager : public UIObjectBase
    {
    public:
        enum TutorialUnlockIndex
        {
            kTutorial_TutorialComplete = 0,
            kTutorial_PetVillageComplete = 1,
            kTutorial_WantsPanel = 32,
            kTutorial_ClassicControl = 33,
            kTutorial_BuildBuy = 34,
            kTutorial_PetInteraction = 35,
            kTutorial_PetWant = 36,
            kTutorial_PetTrick = 37,
            kTutorial_StoreUpgrade = 38,
            kTutorial_GoneToVillage = 39,
            kTutorial_BuildBuyWalls = 40,
            kTutorial_BuildBuyFloors = 41,
            kTutorial_PopupsDisabled = 42,
            kTutorial_PopupsPrompted = 43,
            kTutorial_OnPlaza = 44,
            kTutorial_StoreInteraction = 45,
            kTutorial_ATM = 46,
            kTutorial_Trainer = 47,
            kTutorial_PlazaUpgrade = 48,
            kTutorial_WelcomeWagon = 49,
            kTutorial_BuildBuyWallpaper = 50,
            kTutorial_WantsFears = 51,
            kTutorial_Relationships = 52,
            kTutorial_Career = 53,
            kTutorial_Skills = 54,
            kTutorial_Personality = 55
        };

    public:
        virtual ~TutorialGUIManager();
        virtual char* GetVariable(const char* szVar);
        TutorialGUIManager();
        void TryCreateTutorialDialog(UISimulatorSupport::TutorialGUIManager::TutorialUnlockIndex index,
                                     char* titleid,
                                     char* bodyid,
                                     bool bUseNewUIStrings,
                                     bool bMarkDialogAsViewed,
                                     void (*pTutorialDialogCallback)(int));
        void DialogSelectionCallback(int selection);
        void DialogClosedCallback();

    private:
        UIDialog m_UIDialog;
        bool m_TutorialIsActive;
        void (*m_pTutorialDialogCallback)(int);
    };
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    class FireMarshall
    {
    public:
        FireMarshall();
        static bool HasSavedWallFenceValue();
        static void GetSavedWallFenceValue(float& value);
        void EnforceFireCode();
        void LaunchWarnings();
        static float GetObjectFireValue(bool recalculate);
        static float GetCompositeFireValue(bool recalculate);
        bool AllowPlacement();
        void SpawnFirecodeDialog(char* bodyText);
        void UpdateFireCode();
        void DialogSelectionCallback(int);
        void DialogClosedCallback();

        static float m_SavedWallValue;
        static float m_SavedFenceValue;

    private:
        bool m_seenFireCodeFirstThreshold;
        bool m_seenFireCodeSecondThreshold;
        bool m_spawnFireCodeDialogFirstThreshold;
        bool m_spawnFireCodeDialogSecondThreshold;
        bool m_spawnFireCodeDialog;
        bool m_placedObjectAfterSecondWarning;
        bool m_hasDialogOpen;
        UIDialog m_UIDialog;
    };
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    class NumericalInputSpinner
    {
    public:
        NumericalInputSpinner();
        void Update(unsigned int filterID);
        void NotifyInputHappened();
        int GetFramesPressed();

    private:
        int m_framesPressed;
    };
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    class SelectorFilterFunctor
    {
    public:
        SelectorFilterFunctor();
        bool ObjectAllowed(ObjSelector* pObjSelector);

        signed short m_functionFlags;
        signed short m_maximumAspiration;
        signed short m_buildModeType;
        bool m_allowFlagZeroObjects;
        bool m_forceCorrectBMT;
    };
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    class UICatalogItemBase
    {
    public:
        static const int kNumMotives = 3;

    public:
        virtual ~UICatalogItemBase() {}
        virtual void GetName(unsigned short* dest) const = 0;
        virtual void GetDesc(unsigned short* dest) const = 0;
        virtual int GetPrice() const = 0;
        virtual int GetUnlockLevel() const = 0;
        virtual bool GetMotives(int*, int*) const = 0;
        virtual bool Get3DShader(ObjectDefinition*) { return false; }
        virtual bool GetBigShader(unsigned int*) { return false; }
        virtual ObjSelector* GetSelector() { return NULL; }
        virtual IngredientToken* GetIngredient() { return NULL; }
        virtual bool IsRecentlyUnlocked() const = 0;
        virtual bool IsEatFromInventory() const = 0;
        virtual bool IsPutInHand() const = 0;
        virtual bool IsCultivatable() const = 0;
        virtual bool IsClothing() const = 0;
        virtual bool IsCarriable() { return IsPutInHand(); }
        virtual bool CanAddToInventory(InventoryItems*) const = 0;
        virtual void AddToInventory(InventoryItems*) const = 0;
        virtual void AddToInventory(InventoryItems*, int) const = 0;
        virtual void SetRecentlyUnlockedStatus(bool) = 0;
        virtual ClothingItem* GetClothingItem() { return NULL; }
        UICatalogItemBase() { m_SmallShaderID = 0; }

        unsigned int GetSmallShader() const { return m_SmallShaderID; }

    protected:
        unsigned int m_SmallShaderID;
    };
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    class UICatalogItemObject : public UISimulatorSupport::UICatalogItemBase
    {
    public:
        virtual ~UICatalogItemObject() {}
        virtual void GetName(unsigned short* pDst) const;
        virtual void GetDesc(unsigned short* dest) const;
        virtual int GetPrice() const;
        virtual int GetUnlockLevel() const;
        virtual bool GetMotives(int* motiveValuesOut, int* b) const;
        virtual bool Get3DShader(ObjectDefinition* info);
        virtual ObjSelector* GetSelector() { return m_pObjSelector; }
        virtual bool IsRecentlyUnlocked() const;
        virtual bool IsEatFromInventory() const { return false; }
        virtual bool IsPutInHand() const;
        virtual bool IsCultivatable() const { return false; }
        virtual bool IsClothing() const { return false; }
        virtual bool CanAddToInventory(InventoryItems* pInventory) const;
        virtual void AddToInventory(InventoryItems* pInventory) const;
        virtual void AddToInventory(InventoryItems*, int) const {}
        virtual void SetRecentlyUnlockedStatus(bool);
        UICatalogItemObject();
        void Initialize(int guid);

    private:
        ObjSelector* m_pObjSelector;
    };
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    class UICatalogItemIngredient : public UISimulatorSupport::UICatalogItemBase
    {
    public:
        virtual ~UICatalogItemIngredient() {}
        virtual void GetName(unsigned short* dest) const;
        virtual void GetDesc(unsigned short* dest) const;
        virtual int GetPrice() const;
        virtual int GetUnlockLevel() const;
        virtual bool GetMotives(int* motiveValuesOut, int* motiveIDsOut) const;
        virtual bool GetBigShader(unsigned int* output);
        virtual IngredientToken* GetIngredient() { return (IngredientToken*)m_pIngredient; }
        virtual bool IsRecentlyUnlocked() const;
        virtual bool IsEatFromInventory() const { return false; }
        virtual bool IsPutInHand() const { return false; }
        virtual bool IsCultivatable() const { return false; }
        virtual bool IsClothing() const { return false; }
        virtual bool CanAddToInventory(InventoryItems*) const;
        virtual void AddToInventory(InventoryItems* pInventory) const;
        virtual void AddToInventory(InventoryItems* pInventory, int count) const;
        virtual void SetRecentlyUnlockedStatus(bool);
        UICatalogItemIngredient();
        void Initialize(short tokenID);
        void Initialize(const IngredientToken* pIngredient);

    private:
        const IngredientToken* m_pIngredient;
    };
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    class UICatalogItemInventoryToken : public UISimulatorSupport::UICatalogItemBase
    {
    public:
        virtual ~UICatalogItemInventoryToken() {}
        virtual void GetName(unsigned short* dest) const;
        virtual void GetDesc(unsigned short* dest) const;
        virtual int GetPrice() const;
        virtual int GetUnlockLevel() const;
        virtual bool GetMotives(int* motiveValuesOut, int* motiveIDsOut) const;
        virtual bool GetBigShader(unsigned int* output);
        virtual bool IsRecentlyUnlocked() const;
        virtual bool IsEatFromInventory() const;
        virtual bool IsPutInHand() const;
        virtual bool IsCultivatable() const;
        virtual const InventoryTokens* GetInventoryToken() { return m_pInventoryToken; }
        virtual bool IsClothing() const { return false; }
        virtual bool CanAddToInventory(InventoryItems*) const;
        virtual void AddToInventory(InventoryItems* items) const;
        virtual void AddToInventory(InventoryItems* items, int count) const;
        virtual void SetRecentlyUnlockedStatus(bool);
        UICatalogItemInventoryToken();
        void Initialize(const InventoryTokens* invToken);

    private:
        const InventoryTokens* m_pInventoryToken;
    };
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    class UICatalogItemClothing : public UISimulatorSupport::UICatalogItemBase
    {
    public:
        virtual ~UICatalogItemClothing() {}
        virtual void GetName(unsigned short* dest) const;
        virtual void GetDesc(unsigned short* dest) const;
        virtual int GetPrice() const;
        virtual int GetUnlockLevel() const;
        virtual bool GetMotives(int*, int*) const;
        virtual bool GetBigShader(unsigned int* output);
        virtual bool IsRecentlyUnlocked() const;
        virtual bool IsEatFromInventory() const { return false; }
        virtual bool IsPutInHand() const { return false; }
        virtual bool IsCultivatable() const { return false; }
        virtual bool IsClothing() const { return true; }
        virtual bool IsPlaceable() const { return false; }
        virtual bool CanAddToInventory(InventoryItems*) const;
        virtual void AddToInventory(InventoryItems* items) const;
        virtual void AddToInventory(InventoryItems* items, int) const;
        virtual void SetRecentlyUnlockedStatus(bool);
        virtual ClothingItem* GetClothingItem() { return m_pClothingItem; }
        UICatalogItemClothing();
        void Initialize(InventoryItem* pInventoryItem);

    private:
        ClothingItem* m_pClothingItem;
        const CatalogToken* m_pCatalogToken;
    };
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    static const int kNumCatalogGridCells = 25;
    static const int kSkillCatalogRatingValue = 99;
} // namespace UISimulatorSupport
namespace UISimulatorSupport
{
    void MakeCatalogMoneyString(unsigned short* pDst, int price, bool isRed);
}
namespace UISimulatorSupport
{
    void MakeCatalogPriceMoneyString(unsigned short* dest, int price, bool isRed);
}
namespace UISimulatorSupport
{
    void MakeCatalogPricePetpointString(unsigned short* dest, int price, bool isRed);
}
namespace UISimulatorSupport
{
    void ConvertSpacesToUnderscores(unsigned short* widestring);
}
namespace UISimulatorSupport
{
    bool get_motive_text(ObjSelector* pSel, unsigned short* pDst);
}
namespace UISimulatorSupport
{
    bool get_name(ObjSelector* pSel, unsigned short* pDst);
}
namespace UISimulatorSupport
{
    bool get_desc(ObjSelector* pSel, unsigned short* pDst);
}
namespace UISimulatorSupport
{
    ObjSelector* get_obj_selector(int guid);
}
namespace UISimulatorSupport
{
    ObjDefinition* get_definition(ObjSelector* pSel);
}
namespace UISimulatorSupport
{
    const FenceData* GetFenceDataFromWallStyle(int wallstyle);
}
namespace UISimulatorSupport
{
    int get_price(ObjSelector* pSel);
}
namespace UISimulatorSupport
{
    bool IsSkillCatalogRating(int rating);
}
namespace UISimulatorSupport
{
    bool IsPlazaShopObject(unsigned short a, unsigned short b);
}
namespace UISimulatorSupport
{
    bool IsPlazaShopCategory(unsigned short c);
}
namespace UISimulatorSupport
{
    bool SelectedSimIsPet();
}
namespace UISimulatorSupport
{
    bool IsG2DSpawned();
}
namespace UISimulatorSupport
{
    int GetSimoleonsPerPetPoint();
}
namespace UISimulatorSupport
{
    float GetPlazaSellBackRate();
}
namespace UISimulatorSupport
{
    int GetObjectValue(cXObject* pObject);
}
namespace UISimulatorSupport
{
    bool set_interactor_to_null();
}
namespace UISimulatorSupport
{
    void SellObjectInHand();
}
namespace UISimulatorSupport
{
    void DeleteObjectInHand();
}
namespace UISimulatorSupport
{
    bool PlaceObjectInHandToCurrentFamilyInventory();
}
namespace UISimulatorSupport
{
    void NotifyInventoryOfObjectDeletion(cXObject* pObject);
}
namespace UISimulatorSupport
{
    void RecordPetPointsSpent(short numSpent);
}
namespace UISimulatorSupport
{
    InventoryItems* GetInventoryFromCurrentFamily();
}
namespace UISimulatorSupport
{
    bool get_motives(ObjSelector* pSel, unsigned int num_motives, int* motiveValuesOut, int* motiveIDsOut);
}
namespace UISimulatorSupport
{
    ObjSelector* FindSelectorContainingResData(ObjSelector* pObjSelector);
}
namespace UISimulatorSupport
{
    ResData* GetResDataFromSelector(ObjSelector* pSel);
}
namespace UISimulatorSupport
{
    unsigned int GetObjectIconFromSelector(ObjSelector* pSel);
}
namespace UISimulatorSupport
{
    unsigned int GetObjectIconFromObject(cXObject* pObject);
}
namespace UISimulatorSupport
{
    bool GetObjSelector3dDisplayInfo(ObjSelector* pSel, ObjectDefinition* info);
}
namespace UISimulatorSupport
{
    void CreateObjectFolderSelectorArray(ObjSelector*** output, unsigned int* count);
}
namespace UISimulatorSupport
{
    void CreateFilteredObjectFolderSelectorArray(ObjSelector*** filteredOutput,
                                                 unsigned int* filteredOutputCount,
                                                 ObjSelector** unfilteredInput,
                                                 unsigned int unfilteredCount,
                                                 UISimulatorSupport::SelectorFilterFunctor* filter);
}
namespace UISimulatorSupport
{
    bool play_sound(unsigned int resid);
}
namespace UISimulatorSupport
{
    bool IsBookUnlocked(int num);
}
namespace UISimulatorSupport
{
    bool IsPageUnlocked(int booknum, int pagenum);
}
namespace UISimulatorSupport
{
    enum GoalState
    {
        kGoalStateUnused = -1,
        kGoalStateNotCompleted = 0,
        kGoalStateCompleted = 1
    };

    int GetGoalState(int booknum, int pagenum, int goalnum);
} // namespace UISimulatorSupport
namespace UISimulatorSupport
{
    bool IsMotiveUnlocked(int motive);
}
namespace UISimulatorSupport
{
    bool IsDeathImminentOrNoSim();
}
namespace UISimulatorSupport
{
    bool ClearActionMenu();
}
namespace UISimulatorSupport
{
    IGoalUnlock* GetUnlockManagerFromFamily();
}
namespace UISimulatorSupport
{
    extern const unsigned int MotiveShaderIDs[kCatalogRatingCount];
}
namespace UISimulatorSupport
{
    extern const unsigned int RedMotiveShaderIDs[kCatalogRatingCount];
}
namespace UISimulatorSupport
{
    extern const unsigned short* const COLOR_RedText;
    bool CreateGrabObjectMenu(TNodeList<ISimInstance*>& objlist);
} // namespace UISimulatorSupport

#endif

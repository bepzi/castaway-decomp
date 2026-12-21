#ifndef TARGET_GAME_UI_TARGETS_PCTTARGET_H
#define TARGET_GAME_UI_TARGETS_PCTTARGET_H

#include "common/base/core/e_vector.h"
#include <EASTL/internal/red_black_tree.h>
#include <EASTL/map.h>
#include <EASTL/utility.h>
#include "target/game/interactor/interactormanager.h"
#include "target/game/ui/targets/bbhtarget.h"
#include "target/game/interactor/floortile.h"
#include "target/game/walltile.h"
#include "target/game/ui/targets/fencedata.h"
#include "target/game/simulator/core/wallstyles_enums.h"
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/ui/targets/bbhtarget.h"
#include "target/game/ui/core/helpdialog.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/targets/uisimulatorsupport.h"
#include "target/game/ui/targets/tsupport.h"
#include "target/game/interactor/interactor.h"
#include "target/game/simulator/core/objselector.h"
#include "common/engine/manager/e_datasetman.h"
#include "common/engine/resource/e_rdataset.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/wii/e_wiictrlmanager.h"
#include "target/game/interactor/blueprintmode.h"
#include "target/game/interactor/hutplacemanipulator.h"
#include "target/game/interactor/wallmanipulator.h"
#include "target/game/interactor/wallpainter.h"
#include "target/game/interactor/floorpainter.h"
#include "target/game/objectdefinition.h"
#include "target/game/simulator/core/house.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/optionsrecon.h"
#include "common/engine/utility/e_vibrate.h"
#include "common/base/core/wcharutil.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/simulator/core/objectmodule.h"
#include <string.h>
#include "target/game/camera.h"
#include "target/game/eorhouse.h"
#include "target/game/gamedata.h"
#include "target/game/global.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/interactor/wallmanipulator_enums.h"
#include "common/base/stdio/ea_printf.h"

class BBHTarget;
class EController;
struct FenceData;
struct FloorTile;
class ObjSelector;
struct WallTile;
class cXObject;


enum eBBTButtonID
{
    kBBTButton_ObjectCatalog = 100,
    kBBTButton_ObjectGrab = 102,
    kBBTButton_ObjectClone = 103,
    kBBTButton_AddWall = 200,
    kBBTButton_DeleteWall = 201,
    kBBTButton_AddWallpaper = 300,
    kBBTButton_DeleteWallpaper = 301,
    kBBTButton_AddFloor = 400,
    kBBTButton_DeleteFloor = 401,
    kBBTButton_ToolMenu = 600,
    kBBTButton_Huts = 700
};

enum ePCTInteractorState
{
    kPCTIS_Other = 0,
    kPCTIS_ObjectIdle = 1,
    kPCTIS_ObjectInHand = 2,
    kPCTIS_WallIdle = 3,
    kPCTIS_WallAnchored = 4,
    kPCTIS_FloorIdle = 5,
    kPCTIS_FloorAnchored = 6,
    kPCTIS_PaperIdle = 7,
    kPCTIS_PaperAnchored = 8
};


class PCTTarget : public UIObjectBase
{
public:
    static const size_t kNumMotiveRatings = 4;

    enum ePCTMode
    {
        kPCTMode_Tools = 0,
        kPCTMode_ObjectCatalog = 1
    };
    enum ePCTType
    {
        kPCTType_None = 0,
        kPCTType_Object = 1,
        kPCTType_Wall = 2,
        kPCTType_Wallpaper = 3,
        kPCTType_Floor = 4,
        kPCTType_HutObject = 5,

        kPCTType_COUNT
    };

public:
    struct PCTTabInfo;
    class cCellInfo;
    struct PCTTabInfo
    {
        PCTTarget::ePCTType mPCTType;
        signed short mBuildModeType;
        signed short mFunctionFlags;
        int mIconID;
        const char* mTabNameString;
        const char* mShaderName;
    };
    class cCellInfo
    {
    public:
        cCellInfo();
        bool Init(ObjSelector* pObjSelector, PCTTarget::ePCTType type);
        bool Init(int itemID, const FenceData* pData);
        bool Init(int itemID, const WallTile* pData);
        bool Init(int itemID, const FloorTile* pData);
        int GetPrice() const;
        bool GetName(unsigned short* pDst) const;
        bool GetDesc(unsigned short* pDst) const;

        PCTTarget::ePCTType mPCTType;
        int mItemID;
        unsigned int mShaderID;
        bool mIsLocked;
        bool mIsNew;

        union
        {
            ObjSelector* mpObjSelector;
            const FenceData* mpFenceData;
            const WallTile* mpWallTile;
            const FloorTile* mpFloorTile;
        };
    };

    virtual ~PCTTarget();
    virtual void SetVariable(const char* zVarName, const char* zValue);
    virtual char* GetVariable(const char* zVarName);
    virtual unsigned short* GetLocalizable(const char* zVarName);
    virtual void Update();
    virtual void ZeroInputCallback();
    virtual void DialogClosedCallback();
    static void static_GrabManipulatorCallback(const InteractorModule::Interactor::CallbackData* pData);
    static void static_PlaceManipulatorCallback(const InteractorModule::Interactor::CallbackData* pData);
    static void static_HutPlaceManipulatorCallback(const InteractorModule::Interactor::CallbackData* pData);
    static void static_WallManipulatorCallback(const InteractorModule::Interactor::CallbackData* pData);
    static void static_WallPainterCallback(const InteractorModule::Interactor::CallbackData* pData);
    static void static_FloorPainterCallback(const InteractorModule::Interactor::CallbackData* pData);
    static bool InitializeStaticData();
    PCTTarget(PCTTarget::ePCTMode pctmode);
    size_t get_cell_info_array_index(size_t gridindex) const;
    PCTTarget::cCellInfo* get_cell_info_at_gridindex(size_t gridindex) const;
    bool on_tab_changed();
    bool on_tab_changed_objects(PCTTarget::ePCTType type);
    bool on_tab_changed_wall();
    bool on_tab_changed_wallpaper();
    bool on_tab_changed_floor();
    bool on_selection_changed();
    bool on_PCT_EnterPlaceMode();
    bool on_PCT_SetVisible(bool visible);
    bool update_object_shader();
    bool calc_motive_ratings();
    bool get_motive_rating_value(size_t index, unsigned short* pDst) const;
    bool set_control_visible(const char*, bool);
    bool set_dialog_visible(bool visible, bool, bool flowForward);
    bool can_afford_selection() const;
    bool on_PCT_ShowHelp(int);
    bool enter_tool_mode(PCTTarget::ePCTType t, bool bSetStartPos);
    bool GrabManipulatorCallback(const InteractorModule::Interactor::CallbackData* pData);
    void delete_dialog_selection_callback(int selection);
    void sell_dialog_selection_callback(int selection);
    bool enter_hut_place_mode(InteractorModule::HutPlaceManipulator::HutPlaceManipulatorParams* pParams);
    bool enter_place_mode(PCTTarget::cCellInfo* pCellInfo);
    bool PickedUpObject(cXObject* pObject, bool bIsCloneMode);
    bool PlaceModeCallback(const InteractorModule::Interactor::CallbackData* pData);
    bool HutPlaceModeCallback(const InteractorModule::Interactor::CallbackData* pData);
    void NotifyWantsFearsSystemOfPurchase(ObjSelector*);
    bool enter_wall_mode(PCTTarget::cCellInfo* pCellInfo, bool bIsPlaceMode);
    bool WallManipulatorCallback(const InteractorModule::Interactor::CallbackData* pData);
    BBHPriceInfo calc_wall_value(const InteractorModule::Interactor::CallbackData* pData);
    bool enter_hut_mode(PCTTarget::cCellInfo*, bool bIsPlaceMode);
    bool enter_wallpaper_mode(PCTTarget::cCellInfo* pCellInfo, bool bIsPlaceMode);
    BBHPriceInfo calc_wallpaper_value(const InteractorModule::Interactor::CallbackData* pData);
    bool WallPainterCallback(const InteractorModule::Interactor::CallbackData* pData);
    bool enter_floor_mode(PCTTarget::cCellInfo* pCellInfo, bool bIsPlaceMode);
    bool FloorPainterCallback(const InteractorModule::Interactor::CallbackData* pData);
    BBHPriceInfo calc_floor_tile_value(const InteractorModule::Interactor::CallbackData* pData);
    ePCTInteractorState get_interactor_state() const;
    bool onToolMenuItemSelected(int buttonID);
    bool exit_build_buy();
    bool on_undo();
    bool launch_bbs();
    bool install_bbs_icons(const PCTTarget::PCTTabInfo* pTabInfo, int count);
    static bool FlashScreenReady();

private:
    UIStringGenerator m_GridShaderTable;
    UIStringGenerator m_MotiveShaderTable;
    unsigned int m_ControllerFilterID;
    PCTTarget::ePCTMode m_PCTMode;
    bool m_IsCancelled;
    int m_SortType;
    unsigned int m_SelectorCount;
    ObjSelector** m_pSelectorArray;
    const PCTTarget::PCTTabInfo* m_pTabInfo;
    unsigned int m_TabCount;
    unsigned int m_CurrentTabIndex;
    unsigned int m_CurrentColumnIndex;
    unsigned int m_CurrentGridIndex;
    PCTTarget::cCellInfo* m_pCellInfo;
    unsigned int m_CellInfoCount;
    bool m_bShowObjDisp2D;
    bool m_bShowObjDisp3D;
    int m_MotiveRatingIDs[kNumMotiveRatings];
    int m_MotiveRatingValues[kNumMotiveRatings];
    bool m_IsPlaceMode;
    bool m_IsVisible;
    bool m_bUIDialogExecuting;
    UIDialog m_UIDialog;
    HelpDialog m_HelpDialog;
    bool m_CanAffordObject;
    int m_BuildItemPrice;
    unsigned int m_BuildItemShaderID;
    BBHTarget* m_pBBHTarget;
    eastl::vector<short, eastl::allocator> m_ViewedGoalIDs;
    UISimulatorSupport::FireMarshall m_FireMarshall;
    EController* m_pController;
    bool m_IsShiftKeyDown;
    int m_BBTButtonID;
    bool m_ResetCatalog;
    bool m_RestoreColumnIndex;
    int m_PrevCameraMode;
    float m_PrevZoom;
    float m_PrevTilt;
    float m_PrevMinZoom;
    float m_PrevMaxZoom;
    float m_PrevMinTilt;
    float m_PrevMaxTilt;
    int m_BBSSelectionIndex;
    unsigned int m_BBSControllerFilterID;
    bool m_BBS_OpenAsChild;
    bool m_bFlashFlowForward;
    unsigned int m_GrassShaderID;
    int m_SecondaryCURRefID;

    static int m_SavedToolIndex;
    static int m_SavedObjectTabIndex;
    static int m_SavedPaperTabIndex;
    static int m_SavedFloorTabIndex;
    static int m_SavedHutTabIndex;
};

#endif

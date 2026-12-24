#include "target/game/ui/targets/pcttarget.h"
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
#include "target/game/ui/core/helpdialog.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/targets/uisimulatorsupport.h"
#include "target/game/ui/targets/tsupport.h"
#include "target/game/interactor/interactor.h"
#include "target/game/simulator/core/objselector.h"
#include "common/engine/manager/e_datasetman.h"
#include "target/game/iobject.h"
#include "common/engine/manager/e_ctrlmanager.h"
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
#include "target/game/simulator/core/world.h"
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
#include "target/game/ui/targets/hutio.h"
#include "target/game/interactor/interactorutils.h"
#include "target/game/assets/binaries.h"
#include "target/game/assets/datasets.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"

int PCTTarget::m_SavedToolIndex = 0;
int PCTTarget::m_SavedObjectTabIndex = 0;
int PCTTarget::m_SavedPaperTabIndex = 0;
int PCTTarget::m_SavedFloorTabIndex = 0;
int PCTTarget::m_SavedHutTabIndex = 0;

static const char* const kUserDefined = "UserDefined";
static const char* const PCTTargetName = "PCTTarget";
static const char* const CAT_exists = "CAT_exists";
static const char* const CAT_GetTabCount = "CAT_GetTabCount";
static const char* const CAT_GetInitialTab = "CAT_GetInitialTab";
static const char* const CAT_HiliteMoney = "CAT_HiliteMoney";
static const char* const CAT_HilitePoints = "CAT_HilitePoints";
static const char* const CAT_ImageRotation = "CAT_ImageRotation";
static const char* const CAT_InitVisible = "CAT_InitVisible";
static const char* const CAT_ItemCount = "CAT_ItemCount";
static const char* const CAT_SelectedCell = "CAT_SelectedCell";
static const char* const CAT_SelectedTab = "CAT_SelectedTab";
static const char* const CAT_ShowObjDisp2D = "CAT_ShowObjDisp2D";
static const char* const CAT_ShowObjDisp3D = "CAT_ShowObjDisp3D";
static const char* const CAT_UseFirstInfoLine = "CAT_UseFirstInfoLine";
static const char* const CAT_UseSecondInfoLine = "CAT_UseSecondInfoLine";
static const char* const CAT_UseGridBuyAni = "CAT_UseGridBuyAni";
static const char* const CAT_MotiveBoxCount = "CAT_MotiveBoxCount";
static const char* const CAT_UseMotiveText0 = "CAT_UseMotiveText0";
static const char* const CAT_UseMotiveText1 = "CAT_UseMotiveText1";
static const char* const CAT_UseMotiveText2 = "CAT_UseMotiveText2";
static const char* const CAT_UseMotiveText3 = "CAT_UseMotiveText3";
static const char* const CAT_FlowForward = "CAT_FlowForward";
static const char* const CAT_TotInv = "CAT_TotInv";
static const char* const CAT_NewInv = "CAT_NewInv";
static const char* const CAT_UnavInv = "CAT_UnavInv";
static const char* const CAT_Accept = "CAT_Accept";
static const char* const CAT_Cancel = "CAT_Cancel";
static const char* const CAT_CurrTab = "CAT_CurrTab";
static const char* const CAT_HideCallback = "CAT_HideCallback";
static const char* const CAT_Pause = "CAT_Pause";
static const char* const CAT_ShowCallback = "CAT_ShowCallback";
static const char* const CAT_ShowHelp = "CAT_ShowHelp";
static const char* const CAT_TabsReady = "CAT_TabsReady";
static const char* const CAT_Hi = "CAT_Hi";
static const char* const CAT_ScrollCB = "CAT_ScrollCB";
static const char* const CAT_ShadMax = "CAT_ShadMax";
static const char* const CAT_ShadToItem = "CAT_ShadToItem";
static const char* const CAT_Money = "CAT_Money";
static const char* const CAT_MotiveValue0 = "CAT_MotiveValue0";
static const char* const CAT_MotiveValue1 = "CAT_MotiveValue1";
static const char* const CAT_MotiveValue2 = "CAT_MotiveValue2";
static const char* const CAT_MotiveValue3 = "CAT_MotiveValue3";
static const char* const CAT_ObjDescription = "CAT_ObjDescription";
static const char* const CAT_ObjInfo1 = "CAT_ObjInfo1";
static const char* const CAT_ObjInfo2 = "CAT_ObjInfo2";
static const char* const CAT_ObjName = "CAT_ObjName";
static const char* const CAT_ObjPrice = "CAT_ObjPrice";
static const char* const CAT_Points = "CAT_Points";
static const char* const CAT_ScreenTitle = "CAT_ScreenTitle";
static const char* const CAT_TabName = "CAT_TabName";
static const char* const CAT_TitleIcon = "CAT_TitleIcon";
static const char* const CAT_ObjDisp2D = "CAT_ObjDisp2D";
static const char* const CAT_ObjDisp3D = "CAT_ObjDisp3D";
static const char* const tsc5_catalog_sections_ready = "tsc5_catalog_sections_ready";
static const char* const BBS_Hilite = "BBS_Hilite";
static const char* const BBS_Hit = "BBS_Hit";
static const char* const BBS_Cancel = "BBS_Cancel";
static const char* const BBS_exists = "BBS_exists";
static const char* const BBS_config = "BBS_config";
static const char* const BBS_iniSelect = "BBS_iniSelect";
static const char* const BBS_horiz = "BBS_horiz";
static const char* const BBS_noTitle = "BBS_noTitle";
static const char* const BBS_OpenAsChild = "BBS_OpenAsChild";
static const char* const BBS_title = "BBS_title";
static const char* const BBS_item = "BBS_item";
static const char* const BBS_section0 = "BBS_section0";
static const char* const BBS_section1 = "BBS_section1";
static const char* const BBS_section = "BBS_section";
static const char* const BBS_icn_0_00 = "BBS_icn_0_00";
static const char* const BBS_icn_0_01 = "BBS_icn_0_01";
static const char* const BBS_icn_0_02 = "BBS_icn_0_02";
static const char* const BBS_icn_0_03 = "BBS_icn_0_03";
static const char* const BBS_icn_0_04 = "BBS_icn_0_04";
static const char* const BBS_icn_0_05 = "BBS_icn_0_05";
static const char* const BBS_icn_0_06 = "BBS_icn_0_06";
static const char* const BBS_icn_0_07 = "BBS_icn_0_07";
static const char* const BBS_icn_0_08 = "BBS_icn_0_08";
static const char* const BBS_icn_0_09 = "BBS_icn_0_09";
static const char* const BBS_icn_0_10 = "BBS_icn_0_10";
static const char* const BBS_icn_0_11 = "BBS_icn_0_11";
static const char* const BBS_icn_1_00 = "BBS_icn_1_00";
static const char* const BBS_icn_1_01 = "BBS_icn_1_01";
static const char* const BBS_icn_1_02 = "BBS_icn_1_02";
static const char* const BBS_icn_1_03 = "BBS_icn_1_03";
static const char* const BBS_icn_1_04 = "BBS_icn_1_04";
static const char* const BBS_icn_1_05 = "BBS_icn_1_05";
static const char* const BBS_icn_1_06 = "BBS_icn_1_06";
static const char* const BBS_icn_1_07 = "BBS_icn_1_07";
static const char* const BBS_usable_0_00 = "BBS_usable_0_00";
static const char* const BBS_usable_0_01 = "BBS_usable_0_01";
static const char* const BBS_usable_0_02 = "BBS_usable_0_02";
static const char* const BBS_usable_0_03 = "BBS_usable_0_03";
static const char* const BBS_usable_0_04 = "BBS_usable_0_04";
static const char* const BBS_usable_0_05 = "BBS_usable_0_05";
static const char* const BBS_usable_0_06 = "BBS_usable_0_06";
static const char* const BBS_usable_0_07 = "BBS_usable_0_07";
static const char* const BBS_usable_0_08 = "BBS_usable_0_08";
static const char* const BBS_usable_0_09 = "BBS_usable_0_09";
static const char* const BBS_usable_1_00 = "BBS_usable_1_00";
static const char* const BBS_usable_1_01 = "BBS_usable_1_01";
static const char* const BBS_usable_1_02 = "BBS_usable_1_02";
static const char* const BBS_usable_1_03 = "BBS_usable_1_03";
static const char* const BBS_usable_1_04 = "BBS_usable_1_04";
static const char* const BBS_usable_1_05 = "BBS_usable_1_05";
static const char* const BBS_usable_1_06 = "BBS_usable_1_06";
static const char* const BBS_usable_1_07 = "BBS_usable_1_07";

enum CatalogSortType
{
    kCatalogSortByName = 1,
    kCatalogSortByCost = 2
};

enum ObjectCatalogSection
{
    kObjectCatalogSectionBuy = 0,
    kObjectCatalogSectionBuild = 1
};

static const int kNumBuyTabs = 12;
static const int kNumBuildTabs = 7;
static const int kCellsPerColumn = 6;
static const int kTestPlotSize = 3;
static const bool kTestHutRecipe = false;
static const bool kTestCatalogObjects = false;

static const PCTTarget::PCTTabInfo BB5TabInfoForObjects[kNumBuyTabs + kNumBuildTabs] = {
    { PCTTarget::kPCTType_Object, kBuildModeTypeNone, kObjFunctionFlagSeating, kShader_cat_seating, "cat_tab_seating",
      BBS_icn_0_00 },
    { PCTTarget::kPCTType_Object, kBuildModeTypeNone, kObjFunctionFlagAppliances, kShader_cat_appliances,
      "cat_tab_appliances", BBS_icn_0_01 },
    { PCTTarget::kPCTType_Object, kBuildModeTypeNone, kObjFunctionFlagSurfaces, kShader_cat_surfaces,
      "cat_tab_surfaces", BBS_icn_0_02 },
    { PCTTarget::kPCTType_Object, kBuildModeTypeNone, kObjFunctionFlagBeds, kShader_cat_beds, "cat_tab_beds",
      BBS_icn_0_03 },
    { PCTTarget::kPCTType_Object, kBuildModeTypeNone, kObjFunctionFlagElectronics, kShader_cat_electronics,
      "cat_tab_electronics", BBS_icn_0_04 },
    { PCTTarget::kPCTType_Object, kBuildModeTypeNone, kObjFunctionFlagPlumbing, kShader_cat_plumbing,
      "cat_tab_plumbing", BBS_icn_0_05 },
    { PCTTarget::kPCTType_Object, kBuildModeTypeNone, kObjFunctionFlagPetSupplies, kShader_cat_pet_supplies,
      "header_pet_supplies", BBS_icn_0_06 },
    { PCTTarget::kPCTType_Object, kBuildModeTypeNone, kObjFunctionFlagSkill, kShader_cat_skill, "cat_tab_skill",
      BBS_icn_0_07 },
    { PCTTarget::kPCTType_Object, kBuildModeTypeNone, kObjFunctionFlagMisc, kShader_cat_misc, "cat_tab_misc",
      BBS_icn_0_08 },
    { PCTTarget::kPCTType_Object, kBuildModeTypeDecor, kDecorFunctionFlagLighting, kShader_cat_lighting,
      "cat_tab_lighting", BBS_icn_0_09 },
    { PCTTarget::kPCTType_Object, kBuildModeTypeDecor, kDecorFunctionFlagPlants, kShader_cat_plants, "cat_tab_plants",
      BBS_icn_0_10 },
    { PCTTarget::kPCTType_Object, kBuildModeTypeDecor, kDecorFunctionFlagDecorative, kShader_cat_decorative,
      "cat_tab_decorative", BBS_icn_0_11 },
    { PCTTarget::kPCTType_Object, kBuildModeTypeDoor, 0, kShader_cat_doors, "cat_tab_doors", BBS_icn_1_00 },
    { PCTTarget::kPCTType_Object, kBuildModeTypeWindow, 0, kShader_cat_windows, "cat_tab_windows", BBS_icn_1_01 },
    { PCTTarget::kPCTType_Object, kBuildModeTypeFireplace, 0, kShader_cat_fireplaces, "cat_tab_fire", BBS_icn_1_02 },
    { PCTTarget::kPCTType_Object, kBuildModeTypeDecor, kDecorFunctionFlagLightingOutdoor, kShader_cat_lighting_out,
      "cat_tab_lighting_out", BBS_icn_1_03 },
    { PCTTarget::kPCTType_Object, kBuildModeTypeDecor, kDecorFunctionFlagLandscaping, kShader_cat_landscaping,
      "cat_tab_landscaping", BBS_icn_1_04 },
    { PCTTarget::kPCTType_Object, kBuildModeTypeDecor, kDecorFunctionFlagDecorativeOutdoor, kShader_cat_decorative_out,
      "cat_tab_decorative_out", BBS_icn_1_05 },
    { PCTTarget::kPCTType_Object, kBuildModeTypeHutPart, 0, kShader_ico_hutparts, "cat_tab_hutparts", BBS_icn_1_06 },
};

static const PCTTarget::PCTTabInfo BB5TabInfoForHutObjects[1] = {
    { PCTTarget::kPCTType_HutObject, kBuildModeTypeHut, 0, kShader_ico_huts, "cat_tab_huts", BBS_icn_0_00 },
};

static const PCTTarget::PCTTabInfo BB5TabInfoForWalls[1] = {
    { PCTTarget::kPCTType_Wall, 0, 0, kShader_empty, "cat_tab_walls", NULL },
};

static const PCTTarget::PCTTabInfo BB5TabInfoForWallpaper[5] = {
    { PCTTarget::kPCTType_Wallpaper, WallTile::kWallTile_IndoorDrywall, 0, kShader_cat_wallpaper_indoor,
      "cat_tab_wallpaper_drywall", BBS_icn_0_00 },
    { PCTTarget::kPCTType_Wallpaper, WallTile::kWallTile_IndoorWallpaper, 0, kShader_cat_wallpaper,
      "cat_tab_wallpaper_in", BBS_icn_0_01 },
    { PCTTarget::kPCTType_Wallpaper, WallTile::kWallTile_IndoorPanel, 0, kShader_cat_wallpaper_panel,
      "cat_tab_wallpaper_panel", BBS_icn_0_02 },
    { PCTTarget::kPCTType_Wallpaper, WallTile::kWallTile_IndoorTile, 0, kShader_cat_wallpaper_tile,
      "cat_tab_wallpaper_tile", BBS_icn_0_03 },
    { PCTTarget::kPCTType_Wallpaper, WallTile::kWallTile_Outdoor, 0, kShader_cat_wallpaper_outdoor,
      "cat_tab_wallpaper_out", BBS_icn_0_04 },
};

static const PCTTarget::PCTTabInfo BB5TabInfoForFloors[4] = {
    { PCTTarget::kPCTType_Floor, FloorTile::kFloorTile_Tiles, 0, kShader_cat_floors_tile, "cat_tab_floors_tile",
      BBS_icn_0_00 },
    { PCTTarget::kPCTType_Floor, FloorTile::kFloorTile_Carpet, 0, kShader_cat_floors_carpet, "cat_tab_floors_carpet",
      BBS_icn_0_01 },
    { PCTTarget::kPCTType_Floor, FloorTile::kFloorTile_Hardwood, 0, kShader_cat_floors_hardwood, "cat_tab_floors_wood",
      BBS_icn_0_02 },
    { PCTTarget::kPCTType_Floor, FloorTile::kFloorTile_Landscape, 0, kShader_cat_floors_landscape,
      "cat_tab_floors_landscape", BBS_icn_0_03 },
};

static const PCTTarget::PCTTabInfo BB5TabInfoForTools[10] = {
    { PCTTarget::kPCTType_None, kBBTButton_ObjectCatalog, 0, kShader_object_catalog, "catalog_objects", BBS_icn_0_00 },
    { PCTTarget::kPCTType_None, kBBTButton_ObjectGrab, 0, kShader_ico_grab_mode, "cat_tool_object_grab", BBS_icn_0_01 },
    { PCTTarget::kPCTType_None, kBBTButton_AddWall, 0, kShader_ico_add_wall, "cat_tool_wall", BBS_icn_0_02 },
    { PCTTarget::kPCTType_None, kBBTButton_DeleteWall, 0, kShader_ico_delete_wall, "cat_tool_wall_remove",
      BBS_icn_0_03 },
    { PCTTarget::kPCTType_None, kBBTButton_AddWallpaper, 0, kShader_ico_add_wallpaper, "cat_tool_wallpaper",
      BBS_icn_0_04 },
    { PCTTarget::kPCTType_None, kBBTButton_DeleteWallpaper, 0, kShader_ico_delete_wallpaper,
      "cat_tool_wallpaper_remove", BBS_icn_0_05 },
    { PCTTarget::kPCTType_None, kBBTButton_AddFloor, 0, kShader_ico_add_floor, "cat_tool_floor", BBS_icn_0_06 },
    { PCTTarget::kPCTType_None, kBBTButton_DeleteFloor, 0, kShader_ico_delete_floor, "cat_tool_floor_remove",
      BBS_icn_0_07 },
    { PCTTarget::kPCTType_None, kBBTButton_Huts, 0, kShader_ico_huts, "cat_tab_huts", BBS_icn_0_08 },
    { PCTTarget::kPCTType_None, kBBTButton_Huts, 0, kShader_ico_huts, "cat_tab_huts", BBS_icn_0_09 },
};

bool get_person_selector_name(ObjSelector* pObjSelector, char* pDst)
{
    if (!pDst)
    {
        return false;
    }

    pDst[0] = 0;
    if (!pObjSelector)
    {
        return false;
    }

    const BString2& lastname = pObjSelector->GetUserLastName();
    UCS2ToUTF8((const unsigned short*)lastname.c_str(), lastname.length(), pDst);
    pDst[lastname.length()] = ',';

    const BString2& firstname = pObjSelector->GetUserName();
    UCS2ToUTF8((const unsigned short*)firstname.c_str(), firstname.length() + 1, pDst + lastname.length() + 1);
    return true;
}

int sort_selectors_by_name(const void* pCellInfoAsVoid1, const void* pCellInfoAsVoid2)
{
    if (pCellInfoAsVoid1 == pCellInfoAsVoid2)
    {
        return 0;
    }

    ObjSelector* const pObjSelector1 =
        ((const PCTTarget::cCellInfo*)pCellInfoAsVoid1)->mpObjSelector->GetMasterSelector();
    ObjSelector* const pObjSelector2 =
        ((const PCTTarget::cCellInfo*)pCellInfoAsVoid2)->mpObjSelector->GetMasterSelector();

    const unsigned short* const pCatalogName1 = pObjSelector1->GetSelectorCatalogName();
    const unsigned short* pName1 = pCatalogName1;
    const unsigned short* const pCatalogName2 = pObjSelector2->GetSelectorCatalogName();
    const unsigned short* pName2 = pCatalogName2;

    if (pCatalogName1 == pCatalogName2)
    {
        return 0;
    }
    if (!pCatalogName1)
    {
        return -1;
    }
    if (!pCatalogName2)
    {
        return 1;
    }

    if (*pName1 == L'"')
    {
        pName1++;
    }
    if (*pName2 == L'"')
    {
        pName2++;
    }

    return ewcscmp(pName1, pName2);
}

int sort_selectors_by_selector_name(const void* pCellInfoAsVoid1, const void* pCellInfoAsVoid2)
{
    if (pCellInfoAsVoid1 == pCellInfoAsVoid2)
    {
        return 0;
    }

    ObjSelector* const pObjSelector1 =
        ((const PCTTarget::cCellInfo*)pCellInfoAsVoid1)->mpObjSelector->GetMasterSelector();
    ObjSelector* const pObjSelector2 =
        ((const PCTTarget::cCellInfo*)pCellInfoAsVoid2)->mpObjSelector->GetMasterSelector();

    const char* pName1 = pObjSelector1->GetName();
    const char* pName2 = pObjSelector2->GetName();
    char tempbuff1[1024];
    char tempbuff2[1024];

    if (pObjSelector1->GetIsPerson() && strcmp(pName1, kUserDefined) == 0)
    {
        get_person_selector_name(pObjSelector1, tempbuff1);
        pName1 = tempbuff1;
    }
    if (pObjSelector2->GetIsPerson() && strcmp(pName2, kUserDefined) == 0)
    {
        get_person_selector_name(pObjSelector2, tempbuff2);
        pName2 = tempbuff2;
    }

    return stricmp(pName1, pName2);
}

static int sort_cellinfo_by_cost(const void* pCellInfoAsVoid1, const void* pCellInfoAsVoid2)
{
    if (pCellInfoAsVoid1 == pCellInfoAsVoid2)
    {
        return 0;
    }

    int value1 = ((const PCTTarget::cCellInfo*)pCellInfoAsVoid1)->GetPrice();
    int value2 = ((const PCTTarget::cCellInfo*)pCellInfoAsVoid2)->GetPrice();
    if (value1 == value2)
    {
        return 0;
    }

    return value1 < value2 ? -1 : 1;
}

static int sort_walls_by_name(const void* pCellInfoAsVoid1, const void* pCellInfoAsVoid2)
{
    if (pCellInfoAsVoid1 == pCellInfoAsVoid2)
    {
        return 0;
    }

    const FenceData* pObj1 = ((const PCTTarget::cCellInfo*)pCellInfoAsVoid1)->mpFenceData;
    const FenceData* pObj2 = ((const PCTTarget::cCellInfo*)pCellInfoAsVoid2)->mpFenceData;
    const unsigned short* pName1 = pObj1->name;
    const unsigned short* pName2 = pObj2->name;
    return ewcscmp(pName1, pName2);
}

static int sort_wallpaper_by_name(const void* pCellInfoAsVoid1, const void* pCellInfoAsVoid2)
{
    if (pCellInfoAsVoid1 == pCellInfoAsVoid2)
    {
        return 0;
    }

    const WallTile* pObj1 = ((const PCTTarget::cCellInfo*)pCellInfoAsVoid1)->mpWallTile;
    const WallTile* pObj2 = ((const PCTTarget::cCellInfo*)pCellInfoAsVoid2)->mpWallTile;
    const unsigned short* pName1 = pObj1->name;
    const unsigned short* pName2 = pObj2->name;
    return ewcscmp(pName1, pName2);
}

static int sort_wallpaper_by_cost(const void* pCellInfoAsVoid1, const void* pCellInfoAsVoid2)
{
    if (pCellInfoAsVoid1 == pCellInfoAsVoid2)
    {
        return 0;
    }

    int value1 = ((const PCTTarget::cCellInfo*)pCellInfoAsVoid1)->GetPrice();
    int value2 = ((const PCTTarget::cCellInfo*)pCellInfoAsVoid2)->GetPrice();
    if (value1 == value2)
    {
        return sort_wallpaper_by_name(pCellInfoAsVoid1, pCellInfoAsVoid2);
    }

    return value1 < value2 ? -1 : 1;
}

static int sort_floors_by_name(const void* pCellInfoAsVoid1, const void* pCellInfoAsVoid2)
{
    if (pCellInfoAsVoid1 == pCellInfoAsVoid2)
    {
        return 0;
    }

    const FloorTile* pObj1 = ((const PCTTarget::cCellInfo*)pCellInfoAsVoid1)->mpFloorTile;
    const FloorTile* pObj2 = ((const PCTTarget::cCellInfo*)pCellInfoAsVoid2)->mpFloorTile;
    const unsigned short* pName1 = pObj1->name;
    const unsigned short* pName2 = pObj2->name;
    return ewcscmp(pName1, pName2);
}

static int sort_floors_by_cost(const void* pCellInfoAsVoid1, const void* pCellInfoAsVoid2)
{
    if (pCellInfoAsVoid1 == pCellInfoAsVoid2)
    {
        return 0;
    }

    int value1 = ((const PCTTarget::cCellInfo*)pCellInfoAsVoid1)->GetPrice();
    int value2 = ((const PCTTarget::cCellInfo*)pCellInfoAsVoid2)->GetPrice();
    if (value1 == value2)
    {
        return sort_floors_by_name(pCellInfoAsVoid1, pCellInfoAsVoid2);
    }

    return value1 < value2 ? -1 : 1;
}

void PCTTarget::static_GrabManipulatorCallback(const InteractorModule::Interactor::CallbackData* pData)
{
    PCTTarget* pThis = (PCTTarget*)pData->uiUserData;
    if (pThis)
    {
        pThis->GrabManipulatorCallback(pData);
    }
}

void PCTTarget::static_PlaceManipulatorCallback(const InteractorModule::Interactor::CallbackData* pData)
{
    PCTTarget* pThis = (PCTTarget*)pData->uiUserData;
    if (pThis)
    {
        pThis->PlaceModeCallback(pData);
    }
}

void PCTTarget::static_HutPlaceManipulatorCallback(const InteractorModule::Interactor::CallbackData* pData)
{
    PCTTarget* pThis = (PCTTarget*)pData->uiUserData;
    if (pThis)
    {
        pThis->HutPlaceModeCallback(pData);
    }
}

void PCTTarget::static_WallManipulatorCallback(const InteractorModule::Interactor::CallbackData* pData)
{
    PCTTarget* pThis = (PCTTarget*)pData->uiUserData;
    if (pThis)
    {
        pThis->WallManipulatorCallback(pData);
    }
}

void PCTTarget::static_WallPainterCallback(const InteractorModule::Interactor::CallbackData* pData)
{
    PCTTarget* pThis = (PCTTarget*)pData->uiUserData;
    if (pThis)
    {
        pThis->WallPainterCallback(pData);
    }
}

void PCTTarget::static_FloorPainterCallback(const InteractorModule::Interactor::CallbackData* pData)
{
    PCTTarget* pThis = (PCTTarget*)pData->uiUserData;
    if (pThis)
    {
        pThis->FloorPainterCallback(pData);
    }
}

PCTTarget::cCellInfo::cCellInfo()
{
    mPCTType = kPCTType_None;
    mItemID = 0;
    mShaderID = 0;
    mIsLocked = false;
    mIsNew = false;
    mpObjSelector = NULL;
}

bool PCTTarget::cCellInfo::Init(ObjSelector* pObjSelector, PCTTarget::ePCTType type)
{
    if (!pObjSelector)
    {
        return false;
    }

    mPCTType = type;
    mpObjSelector = pObjSelector;
    mItemID = pObjSelector->GetGUID();
    mIsLocked = false;
    mIsNew = false;

    mShaderID = UISimulatorSupport::GetObjectIconFromSelector(pObjSelector);
    if (mShaderID == 0)
    {
        mShaderID = kShader_shd_____;
    }
    return true;
}

bool PCTTarget::cCellInfo::Init(int itemID, const FenceData* pData)
{
    if (!pData)
    {
        return false;
    }

    mpFenceData = pData;
    mPCTType = PCTTarget::kPCTType_Wall;
    mItemID = itemID;

    mShaderID = pData->shaderID;
    if (mShaderID == 0)
    {
        mShaderID = kShader_shd_____;
    }
    return true;
}

bool PCTTarget::cCellInfo::Init(int itemID, const WallTile* pData)
{
    if (!pData)
    {
        return false;
    }

    mPCTType = PCTTarget::kPCTType_Wallpaper;
    mpWallTile = pData;
    mItemID = itemID;

    mShaderID = pData->shaderID;
    if (mShaderID == 0)
    {
        mShaderID = kShader_shd_____;
    }
    return true;
}

bool PCTTarget::cCellInfo::Init(int itemID, const FloorTile* pData)
{
    if (!pData)
    {
        return false;
    }

    mPCTType = PCTTarget::kPCTType_Floor;
    mpFloorTile = pData;
    mItemID = itemID;

    mShaderID = pData->shaderID;
    if (mShaderID == 0)
    {
        mShaderID = kShader_shd_____;
    }
    return true;
}

int PCTTarget::cCellInfo::GetPrice() const
{
    switch (mPCTType)
    {
        case kPCTType_Object:
            return UISimulatorSupport::get_price(mpObjSelector);
        case kPCTType_Wall:
            if (!mpFenceData)
            {
                return 0;
            }
            return mpFenceData->cost;
        case kPCTType_Wallpaper:
            if (!mpWallTile)
            {
                return 0;
            }
            return mpWallTile->cost;
        case kPCTType_Floor:
            if (!mpFloorTile)
            {
                return 0;
            }
            return mpFloorTile->cost;
        case kPCTType_None:
        default:
            return 0;
    }
}

bool PCTTarget::cCellInfo::GetName(unsigned short* pDst) const
{
    switch (mPCTType)
    {
        case kPCTType_Object:
        case kPCTType_HutObject:
            return UISimulatorSupport::get_name(mpObjSelector, pDst);
        case kPCTType_Wall:
            if (!mpFenceData)
            {
                return false;
            }
            ewcscpy(pDst, mpFenceData->name);
            return true;
        case kPCTType_Wallpaper:
            if (!mpWallTile)
            {
                return false;
            }
            ewcscpy(pDst, mpWallTile->name);
            return true;
        case kPCTType_Floor:
            if (!mpFloorTile)
            {
                return false;
            }
            ewcscpy(pDst, mpFloorTile->name);
            return true;
        case kPCTType_None:
        default:
            return false;
    }
}

bool PCTTarget::cCellInfo::GetDesc(unsigned short* pDst) const
{
    switch (mPCTType)
    {
        case kPCTType_Object:
        case kPCTType_HutObject:
            return UISimulatorSupport::get_desc(mpObjSelector, pDst);
        default:
            return false;
    }
}

bool PCTTarget::InitializeStaticData()
{
    PCTTarget::m_SavedToolIndex = 0;
    PCTTarget::m_SavedObjectTabIndex = 0;
    PCTTarget::m_SavedPaperTabIndex = 0;
    PCTTarget::m_SavedFloorTabIndex = 0;
    return true;
}

PCTTarget::PCTTarget(PCTTarget::ePCTMode pctmode)
    : m_GridShaderTable("CAT_item%s", UISimulatorSupport::kNumCatalogGridCells, 2)
    , m_MotiveShaderTable("CAT_MotiveIcon%s", kNumMotiveRatings, 1)
    , m_PCTMode(pctmode)
    , m_IsCancelled(false)
    , m_SortType(kCatalogSortByCost)
    , m_SelectorCount(0)
    , m_pSelectorArray(NULL)
    , m_pTabInfo(NULL)
    , m_TabCount(0)
    , m_CurrentTabIndex(0)
    , m_CurrentColumnIndex(0)
    , m_CurrentGridIndex(0)
    , m_pCellInfo(NULL)
    , m_CellInfoCount(0)
    , m_bShowObjDisp2D(false)
    , m_bShowObjDisp3D(false)
    , m_IsPlaceMode(true)
    , m_IsVisible(true)
    , m_bUIDialogExecuting(false)
    , m_CanAffordObject(false)
    , m_BuildItemPrice(0)
    , m_BuildItemShaderID(0)
    , m_pController(NULL)
    , m_IsShiftKeyDown(false)
    , m_BBTButtonID(kBBTButton_ObjectGrab)
    , m_ResetCatalog(true)
    , m_RestoreColumnIndex(false)
    , m_PrevCameraMode(0)
    , m_PrevMinZoom(0.0f)
    , m_PrevMaxZoom(0.0f)
    , m_PrevMinTilt(0.0f)
    , m_PrevMaxTilt(0.0f)
    , m_BBSSelectionIndex(0)
    , m_BBSControllerFilterID(0)
    , m_BBS_OpenAsChild(true)
    , m_bFlashFlowForward(true)
    , m_GrassShaderID(0)
    , m_SecondaryCURRefID(0)
{
    UI_OBJECT_BASE_INIT(PCTTarget, PCTTargetName);

    _gd.SetBuildBuyMode(true);
    if (_gd.IsAuthorMode())
    {
        HUTIO hutio;
        if (kTestHutRecipe)
        {
            HutRecipe* pHutRecipe = new HutRecipe();
            hutio.ReadHutRecipe(pHutRecipe, kBinary_hut_recipe_01_bin);
            hutio.MakeHutPlacementObject(pHutRecipe);

            CTilePt cPlacePt;
            bool bFound = false;
            for (int y = 0; y < GetFixedWorld()->GetYSize() && !bFound; y++)
            {
                for (int x = 0; x < GetFixedWorld()->GetXSize() && !bFound; x++)
                {
                    CTilePt cTilePt(x, y, 1);
                    if (hutio.IsValidFinalHutLocation(pHutRecipe, cTilePt, 0))
                    {
                        cPlacePt = cTilePt;
                        bFound = true;
                    }
                }
            }

            hutio.DeleteHutPlacementObject();
            if (bFound)
            {
                hutio.PlaceHut(pHutRecipe, cPlacePt, 0);
            }
            delete pHutRecipe;
        }
    }

    EResource* pTemp = (EResource*)_datasetman.AddRef(kDataset_buildbuy, NULL, 0);
    if (pTemp)
    {
        pTemp->DelRef();
    }

    memset(m_MotiveRatingIDs, 0, sizeof(m_MotiveRatingIDs));
    memset(m_MotiveRatingValues, 0, sizeof(m_MotiveRatingValues));

    const char* zHouseName = _globals._pCurHouse ? _globals._pCurHouse->GetHouseName() : "";
    m_GrassShaderID = _globals.GetHouseGrassShaderId(zHouseName);

    UISimulatorSupport::ClearActionMenu();
    InstallUpdate(UIUpdateTable::eHighPriority);
    m_pController = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    m_ControllerFilterID = pushAptButtonFilterALL(PCTTargetName);

    size_t index;
    ObjectFolder* pObjectFolder = GetObjectFolder();
    if (pObjectFolder)
    {
        m_SelectorCount = pObjectFolder->CountSelectors();
        m_pSelectorArray = new ObjSelector*[m_SelectorCount];

        ObjSelector* pObjSelector = NULL;
        index = 0;
        while (true)
        {
            pObjSelector = pObjectFolder->GetNextSelector(pObjSelector);
            if (!pObjSelector)
            {
                break;
            }

            m_pSelectorArray[index] = pObjSelector;
            index++;
        }
    }

    InstallSetVariableCommand(tsc5_catalog_sections_ready);
    InstallSetVariableCommand(BBS_Hilite);
    InstallSetVariableCommand(BBS_Hit);
    InstallSetVariableCommand(BBS_Cancel);

    InstallGetVariableCommand(BBS_exists);
    InstallGetVariableCommand(BBS_iniSelect);
    InstallGetVariableCommand(BBS_config);
    InstallGetVariableCommand(BBS_horiz);
    InstallGetVariableCommand(BBS_noTitle);

    InstallGetLocalizableCommand(BBS_title);
    InstallGetLocalizableCommand(BBS_section0);
    InstallGetLocalizableCommand(BBS_section1);
    InstallGetLocalizableCommand(BBS_section);

    InstallAudio("CAT_SND_TAB_CHNG", kSample_ui_panel_scroll);
    InstallAudio("CAT_SND_BROWSE", kSample_ui_browse);
    InstallAudio("CAT_SND_SEL", kSample_ui_select);
    InstallAudio("CAT_SND_CANCEL", kSample_ui_cancel);

    InstallGetVariableCommand(CAT_exists);
    InstallGetVariableCommand(CAT_GetInitialTab);
    InstallGetVariableCommand(CAT_GetTabCount);
    InstallGetVariableCommand(CAT_HiliteMoney);
    InstallGetVariableCommand(CAT_HilitePoints);
    InstallGetVariableCommand(CAT_ImageRotation);
    InstallGetVariableCommand(CAT_InitVisible);
    InstallGetVariableCommand(CAT_ItemCount);
    InstallGetVariableCommand("CAT_ShowGrab");
    InstallGetVariableCommand(CAT_MotiveBoxCount);
    InstallGetVariableCommand(CAT_SelectedCell);
    InstallGetVariableCommand(CAT_SelectedTab);
    InstallGetVariableCommand(CAT_ShowObjDisp2D);
    InstallGetVariableCommand(CAT_ShowObjDisp3D);
    InstallGetVariableCommand(CAT_UseFirstInfoLine);
    InstallGetVariableCommand(CAT_UseSecondInfoLine);
    InstallGetVariableCommand(CAT_UseGridBuyAni);
    InstallGetVariableCommand(CAT_UseMotiveText0);
    InstallGetVariableCommand(CAT_UseMotiveText1);
    InstallGetVariableCommand(CAT_UseMotiveText2);
    InstallGetVariableCommand(CAT_UseMotiveText3);
    InstallGetVariableCommand(CAT_FlowForward);
    InstallGetVariableCommand(BBS_OpenAsChild);
    InstallGetVariableCommand(CAT_TotInv);
    InstallGetVariableCommand(CAT_NewInv);
    InstallGetVariableCommand(CAT_UnavInv);

    InstallSetVariableCommand(CAT_Accept);
    InstallSetVariableCommand(CAT_Cancel);
    InstallSetVariableCommand(CAT_CurrTab);
    InstallSetVariableCommand(CAT_HideCallback);
    InstallSetVariableCommand(CAT_Pause);
    InstallSetVariableCommand(CAT_ShowCallback);
    InstallSetVariableCommand(CAT_ShowHelp);
    InstallSetVariableCommand(CAT_TabsReady);
    InstallSetVariableCommand(CAT_Hi);
    InstallSetVariableCommand(CAT_ScrollCB);
    InstallSetVariableCommand(CAT_ShadMax);
    InstallSetVariableCommand(CAT_ShadToItem);

    InstallGetLocalizableCommand(CAT_Money);
    InstallGetLocalizableCommand(CAT_MotiveValue0);
    InstallGetLocalizableCommand(CAT_MotiveValue1);
    InstallGetLocalizableCommand(CAT_MotiveValue2);
    InstallGetLocalizableCommand(CAT_MotiveValue3);
    InstallGetLocalizableCommand(CAT_ObjDescription);
    InstallGetLocalizableCommand(CAT_ObjInfo1);
    InstallGetLocalizableCommand(CAT_ObjInfo2);
    InstallGetLocalizableCommand(CAT_ObjName);
    InstallGetLocalizableCommand(CAT_ObjPrice);
    InstallGetLocalizableCommand(CAT_Points);
    InstallGetLocalizableCommand(CAT_ScreenTitle);
    InstallGetLocalizableCommand(CAT_TabName);

    for (index = 0; index < m_GridShaderTable.Size(); index++)
    {
        Install2DObject(m_GridShaderTable[index], kShader_empty, 0);
    }

    Install2DObject(CAT_ObjDisp2D, kShader_empty, 0);

    for (index = 0; index < m_MotiveShaderTable.Size(); index++)
    {
        Install2DObject(m_MotiveShaderTable[index], kShader_empty, 0);
    }

    Install2DObject(CAT_TitleIcon, kShader_main_buildbuy_hi, 0);

    m_TabCount = EAArrayCount(BB5TabInfoForObjects);
    m_pTabInfo = BB5TabInfoForObjects;
    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_InventoryScreen);
    m_pBBHTarget = new BBHTarget(false);
    Install2DObject("BBS_titleIcn", kShader_main_buildbuy_hi, 0);

    switch (m_PCTMode)
    {
        case kPCTMode_ObjectCatalog:
            m_IsVisible = false;
            m_BBTButtonID = kBBTButton_ObjectCatalog;
            m_BBSSelectionIndex = m_SavedObjectTabIndex;
            m_TabCount = EAArrayCount(BB5TabInfoForObjects);
            m_pTabInfo = BB5TabInfoForObjects;
            launch_bbs();

#if defined(EA_PLATFORM_REVOLUTION)
            if (!_globals.Cheats.m_StopReadingDPD)
            {
                CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "PCTTarget::ShowCursor");
                CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
            }
#endif
            break;
        case kPCTMode_Tools:
        default:
            m_IsVisible = false;
            m_BBTButtonID = kBBTButton_ToolMenu;
            m_BBSSelectionIndex = m_SavedToolIndex;
            m_BBSControllerFilterID = pushAptButtonFilterALL("BBS");
            m_pTabInfo = BB5TabInfoForTools;
            m_TabCount = EAArrayCount(BB5TabInfoForTools);
            install_bbs_icons(m_pTabInfo, EAArrayCount(BB5TabInfoForTools));
            _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_BuildBuySections);

#if defined(EA_PLATFORM_REVOLUTION)
            if (!_globals.Cheats.m_StopReadingDPD)
            {
                CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "PCTTarget::ShowCursor");
                CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
            }
#else
            CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "PCTTarget BBS");
#endif
            break;
    }

    ESimsCam* pSimsCam = _gd.GetPlayerCamera();
    if (pSimsCam)
    {
        m_PrevCameraMode = pSimsCam->GetMode();

        SimsCameraParameters* pParams = pSimsCam->m_params;
        m_PrevZoom = pSimsCam->GetZoom();
        m_PrevTilt = pSimsCam->GetTilt();
        m_PrevMinZoom = pParams->m_minZoom;
        m_PrevMaxZoom = pParams->m_maxZoom;
        m_PrevMinTilt = pParams->m_minTilt;
        m_PrevMaxTilt = pParams->m_maxTilt;

        pParams->m_minZoom = 8.0f;
        pParams->m_maxZoom = 20.0f;
        pParams->m_minTilt = 20.0f;
        pParams->m_maxTilt = 60.0f;

        if (pSimsCam->GetZoom() < pParams->m_minZoom)
        {
            pSimsCam->SetZoom(pParams->m_minZoom);
        }
        else if (pSimsCam->GetZoom() > pParams->m_maxZoom)
        {
            pSimsCam->SetZoom(pParams->m_maxZoom);
        }

        if (pSimsCam->GetTilt() < pParams->m_minTilt)
        {
            pSimsCam->SetTilt(pParams->m_minTilt);
        }
        else if (pSimsCam->GetTilt() > pParams->m_maxTilt)
        {
            pSimsCam->SetTilt(pParams->m_maxTilt);
        }
    }

    if (InteractorModule::IsCameraDirectorInControl() && _globals.m_pCameraDirector)
    {
        _globals.m_pCameraDirector->ReleaseCurrentCamera();
    }

    if (_gd.m_pH2DTarget)
    {
        H2DTarget::IncPause(false);
    }
}

PCTTarget::~PCTTarget()
{
    UIObjectBaseClean();

    _gd.SetBuildBuyMode(false);
    m_FireMarshall.EnforceFireCode();
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_InventoryScreen);

    SAFE_DELETE_ARR(m_pSelectorArray);
    SAFE_DELETE_ARR(m_pCellInfo);
    SAFE_DELETE(m_pBBHTarget);

    if (m_ControllerFilterID)
    {
        popAptButtonFilter(m_ControllerFilterID);
        m_ControllerFilterID = 0;
    }

    if (m_SecondaryCURRefID)
    {
        CURTarget::Instance()->AddVisibilityRef(m_SecondaryCURRefID, "Secondary PCT BBS add from ~");
    }

#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "PCTTarget::~PCTTarget");
    }
#endif

    _gd.SetBuildBuyPlayer(-1);
    InteractorModule::BlueprintInteractor::BlueprintNotifyQuittingBuildbuy();

    ESimsCam* pSimsCam = _gd.GetPlayerCamera();
    if (pSimsCam)
    {
        SimsCameraParameters* pParams = pSimsCam->m_params;
        pParams->m_minZoom = m_PrevMinZoom;
        pParams->m_maxZoom = m_PrevMaxZoom;
        pParams->m_minTilt = m_PrevMinTilt;
        pParams->m_maxTilt = m_PrevMaxTilt;

        pSimsCam->SetMode((ESimsCam::CameraMode)m_PrevCameraMode);
        pSimsCam->SetZoom(m_PrevZoom);
        pSimsCam->SetTilt(m_PrevTilt);
        pSimsCam->CenterOnSelectedSim();
    }

    if (_gd.m_pH2DTarget)
    {
        _gd.m_pH2DTarget->ReleasePause(false);
    }
}

void PCTTarget::SetVariable(const char* zVarName, const char* zValue)
{
    int tempint;
    int scanresult;
    int gridindex;
    int cellindex;

    if (varcmp(CAT_Accept, zVarName))
    {
        if (!m_IsCancelled && !on_PCT_EnterPlaceMode())
        {
            UISimulatorSupport::play_sound(kSample_ui_error);
        }
    }
    else if (varcmp(CAT_Cancel, zVarName))
    {
        m_BBS_OpenAsChild = false;
        m_IsPlaceMode = false;
        set_dialog_visible(false, false, false);
    }
    else if (varcmp(CAT_CurrTab, zVarName)) {}
    else if (varcmp(CAT_ShowCallback, zVarName))
    {
        on_PCT_SetVisible(true);
    }
    else if (varcmp(CAT_HideCallback, zVarName))
    {
        on_PCT_SetVisible(false);
    }
    else if (varcmp(CAT_Pause, zVarName)) {}
    else if (varcmp(CAT_ShowHelp, zVarName))
    {
        if (!m_IsCancelled)
        {
            tempint = 0;
            scanresult = Sscanf(zValue, "%d", &tempint);
            if (scanresult == 1)
            {
                on_PCT_ShowHelp(tempint);
            }
        }
    }
    else if (varcmp(CAT_TabsReady, zVarName)) {}
    else if (varcmp(CAT_Hi, zVarName))
    {
        if (!m_IsCancelled)
        {
            tempint = 0;
            scanresult = Sscanf(zValue, "%d", &tempint);
            if (scanresult == 1)
            {
                m_CurrentGridIndex = tempint;
                on_selection_changed();
            }
        }
    }
    else if (varcmp(CAT_ScrollCB, zVarName)) {}
    else if (varcmp(CAT_ShadMax, zVarName)) {}
    else if (varcmp(CAT_ShadToItem, zVarName))
    {
        unsigned int shaderid = kShader_empty;
        gridindex = -1;
        cellindex = -1;
        scanresult = Sscanf(zValue, "%d,%d", &gridindex, &cellindex);

        if (scanresult == 2 && gridindex >= 0)
        {
            if (cellindex < m_CellInfoCount)
            {
                cCellInfo* pCellInfo = &m_pCellInfo[cellindex];
                if (pCellInfo)
                {
#ifdef FORCE_WII_MATCH
                    *(unsigned int*)&shaderid = pCellInfo->mShaderID;
#else
                    shaderid = pCellInfo->mShaderID;
#endif
                }
            }

            Install2DObject(m_GridShaderTable[gridindex], shaderid, 0);
        }
    }
    else if (varcmp(tsc5_catalog_sections_ready, zVarName))
    {
        install_bbs_icons(m_pTabInfo, m_TabCount);
    }
    else if (varcmp(BBS_Hilite, zVarName))
    {
        m_CurrentGridIndex = 0;
        m_CurrentColumnIndex = 0;
        UISimulatorSupport::play_sound(kSample_ui_browse);

#if defined(EA_PLATFORM_REVOLUTION)
        if (_globals.m_pOptionsRecon->m_bRumble)
        {
            _globals.m_pVibrate->VibrateMotorOne(0, 1.0f, 0.05f);
        }
#endif

        int category = 0;
        int subcategory = 0;
        scanresult = Sscanf(zValue, "%d_%d", &category, &subcategory);
        if (scanresult == 2)
        {
            m_BBSSelectionIndex = 0;
            if (category == kObjectCatalogSectionBuild)
            {
                m_BBSSelectionIndex = kNumBuyTabs;
            }

            m_BBSSelectionIndex += subcategory;

            switch (m_BBTButtonID)
            {
                case kBBTButton_ToolMenu:
                    m_SavedToolIndex = m_BBSSelectionIndex;
                    break;
                case kBBTButton_ObjectCatalog:
                    m_SavedObjectTabIndex = m_BBSSelectionIndex;
                    break;
                case kBBTButton_AddWallpaper:
                    m_SavedPaperTabIndex = m_BBSSelectionIndex;
                    break;
                case kBBTButton_AddFloor:
                    m_SavedFloorTabIndex = m_BBSSelectionIndex;
                    break;
                case kBBTButton_Huts:
                    m_SavedHutTabIndex = m_BBSSelectionIndex;
                    break;
            }
        }
    }
    else if (varcmp(BBS_Hit, zVarName))
    {
        UISimulatorSupport::play_sound(kSample_ui_select);
        m_BBS_OpenAsChild = true;

        if (m_BBTButtonID == kBBTButton_ToolMenu)
        {
            if (m_pTabInfo && m_BBSSelectionIndex < m_TabCount)
            {
                const PCTTabInfo* pInfo = &m_pTabInfo[m_BBSSelectionIndex];

                _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_BuildBuySections);
                if (!_globals.Cheats.m_StopReadingDPD)
                {
                    CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "PCTTarget BBS");
                }
                else
                {
                    CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "PCTTarget BBS");
                }

                popAptButtonFilter(m_BBSControllerFilterID);
                m_BBSControllerFilterID = 0;

                m_BBTButtonID = pInfo->mBuildModeType;
                if (m_BBTButtonID == kBBTButton_AddWall)
                {
                    Install2DObject(CAT_TitleIcon, pInfo->mIconID, 0);
                }

                onToolMenuItemSelected(pInfo->mBuildModeType);
            }
        }
        else
        {
            m_CurrentTabIndex = m_BBSSelectionIndex;
            if (m_CurrentTabIndex >= m_TabCount)
            {
                m_CurrentTabIndex = 0;
            }

            Install2DObject(CAT_TitleIcon, m_pTabInfo[m_CurrentTabIndex].mIconID, 0);
            on_tab_changed();

            _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_BuildBuySections);
            if (!_globals.Cheats.m_StopReadingDPD)
            {
                CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "PCTTarget BBS");
            }
            else
            {
                CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "PCTTarget BBS");
            }

            UISimulatorSupport::set_interactor_to_null();
            set_dialog_visible(true, m_ResetCatalog, true);
        }
    }
    else if (varcmp(BBS_Cancel, zVarName))
    {
        m_BBS_OpenAsChild = false;
        UISimulatorSupport::play_sound(kSample_ui_back);
        _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_BuildBuySections);
        popAptButtonFilter(m_BBSControllerFilterID);
        m_BBSControllerFilterID = 0;
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "PCTTarget BBS");

        if (m_BBTButtonID == kBBTButton_ToolMenu)
        {
            exit_build_buy();
        }
        else if (m_PCTMode == kPCTMode_ObjectCatalog && m_BBTButtonID == kBBTButton_ObjectCatalog)
        {
            exit_build_buy();
        }
        else
        {
            m_BBTButtonID = kBBTButton_ToolMenu;
            m_BBSSelectionIndex = m_SavedToolIndex;
            m_pTabInfo = BB5TabInfoForTools;
            m_TabCount = EAArrayCount(BB5TabInfoForTools);
            launch_bbs();
        }
    }
}

char* PCTTarget::GetVariable(const char* zVarName)
{
    char* pResult = (char*)SimsAptMalloc(kReturnStringSize);
    if (!pResult)
    {
        return NULL;
    }
    pResult[0] = 0;

    if (varcmp(CAT_exists, zVarName))
    {
        strcpy(pResult, "loaded");
    }
    else if (varcmp(CAT_GetTabCount, zVarName))
    {
        strcpy(pResult, "0");
    }
    else if (varcmp(CAT_GetInitialTab, zVarName))
    {
        strcpy(pResult, "0");
    }
    else if (varcmp(CAT_HiliteMoney, zVarName))
    {
        strcpy(pResult, "1");
    }
    else if (varcmp(CAT_ImageRotation, zVarName))
    {
        if (m_CurrentTabIndex < m_TabCount)
        {
            const PCTTabInfo* pCurrTabInfo = &m_pTabInfo[m_CurrentTabIndex];
            if (pCurrTabInfo)
            {
                int rotation;
                if (pCurrTabInfo->mPCTType == kPCTType_Wallpaper)
                {
                    rotation = 3;
                }
                else
                {
                    rotation = 0;
                }

                Sprintf(pResult, "%d", rotation);
            }
        }
    }
    else if (varcmp(CAT_HilitePoints, zVarName))
    {
        strcpy(pResult, "0");
    }
    else if (varcmp(CAT_InitVisible, zVarName))
    {
        strcpy(pResult, "0");
    }
    else if (varcmp("CAT_ShowGrab", zVarName))
    {
        if (GetObjectModule()->IsBuyAndBuildDisabled())
        {
            strcpy(pResult, "0");
        }
        else
        {
            strcpy(pResult, "1");
        }
    }
    else if (varcmp(CAT_ItemCount, zVarName))
    {
        strcpy(pResult, "-1");
    }
    else if (varcmp(CAT_SelectedCell, zVarName))
    {
        Sprintf(pResult, "%d", m_CurrentColumnIndex * 4 + m_CurrentGridIndex);
    }
    else if (varcmp(CAT_SelectedTab, zVarName))
    {
        strcpy(pResult, "0");
    }
    else if (varcmp(CAT_ShowObjDisp2D, zVarName))
    {
        Sprintf(pResult, "%d", m_bShowObjDisp2D ? 1 : 0);
    }
    else if (varcmp(CAT_ShowObjDisp3D, zVarName))
    {
        Sprintf(pResult, "%d", m_bShowObjDisp3D ? 1 : 0);
    }
    else if (varcmp(CAT_UseFirstInfoLine, zVarName))
    {
        strcpy(pResult, "1");
    }
    else if (varcmp(CAT_UseSecondInfoLine, zVarName))
    {
        strcpy(pResult, "0");
    }
    else if (varcmp(CAT_UseGridBuyAni, zVarName))
    {
        strcpy(pResult, "0");
    }
    else if (varcmp(CAT_MotiveBoxCount, zVarName))
    {
        int count;
        for (count = 0; count < (int)kNumMotiveRatings; count++)
        {
            if (!m_MotiveRatingValues[count])
            {
                break;
            }
        }

        Sprintf(pResult, "%d", count);
    }
    else if (varcmp(CAT_UseMotiveText0, zVarName))
    {
        strcpy(pResult, UISimulatorSupport::IsSkillCatalogRating(m_MotiveRatingIDs[0]) ? "0" : "1");
    }
    else if (varcmp(CAT_UseMotiveText1, zVarName))
    {
        strcpy(pResult, UISimulatorSupport::IsSkillCatalogRating(m_MotiveRatingIDs[1]) ? "0" : "1");
    }
    else if (varcmp(CAT_UseMotiveText2, zVarName))
    {
        strcpy(pResult, UISimulatorSupport::IsSkillCatalogRating(m_MotiveRatingIDs[2]) ? "0" : "1");
    }
    else if (varcmp(CAT_UseMotiveText3, zVarName))
    {
        strcpy(pResult, UISimulatorSupport::IsSkillCatalogRating(m_MotiveRatingIDs[3]) ? "0" : "1");
    }
    else if (varcmp(CAT_TotInv, zVarName))
    {
        Sprintf(pResult, "%d", m_CellInfoCount);
    }
    else if (varcmp(CAT_NewInv, zVarName)) {}
    else if (varcmp(CAT_UnavInv, zVarName)) {}
    else if (varcmp(CAT_FlowForward, zVarName))
    {
        strcpy(pResult, m_bFlashFlowForward ? "1" : "0");
    }
    else if (varcmp(BBS_exists, zVarName))
    {
        strcpy(pResult, "loaded");
    }
    else if (varcmp(BBS_config, zVarName))
    {
        if (m_BBTButtonID == kBBTButton_ObjectGrab || m_BBTButtonID == kBBTButton_ObjectCatalog)
        {
            Sprintf(pResult, "%d,%d", kNumBuyTabs, kNumBuildTabs);
        }
        else
        {
            Sprintf(pResult, "%d", m_TabCount);
        }
    }
    else if (varcmp(BBS_horiz, zVarName))
    {
        strcpy(pResult, "0");
    }
    else if (varcmp(BBS_iniSelect, zVarName))
    {
        if (m_BBTButtonID == kBBTButton_ObjectGrab || m_BBTButtonID == kBBTButton_ObjectCatalog)
        {
            if (m_BBSSelectionIndex < kNumBuyTabs)
            {
                Sprintf(pResult, "%d_%02d", kObjectCatalogSectionBuy, m_BBSSelectionIndex);
            }
            else
            {
                Sprintf(pResult, "%d_%02d", kObjectCatalogSectionBuild, m_BBSSelectionIndex - kNumBuyTabs);
            }
        }
        else
        {
            Sprintf(pResult, "%d_%02d", 0, m_BBSSelectionIndex);
        }
    }
    else if (varcmp(BBS_noTitle, zVarName))
    {
        strcpy(pResult, m_BBTButtonID == kBBTButton_ObjectCatalog ? "0" : "1");
    }
    else if (varcmp(BBS_OpenAsChild, zVarName))
    {
        strcpy(pResult, m_BBS_OpenAsChild ? "1" : "0");
    }

    E_ASSERT(strlen(pResult) < kReturnStringSize);
    return pResult;
}

unsigned short* PCTTarget::GetLocalizable(const char* zVarName)
{
    const unsigned short* pString;
    unsigned short widestring[kLocalizableStringSize] = { 0 };

    if (varcmp(CAT_Money, zVarName))
    {
        int funds = GetSimulatorFunds();
        makeMoneyString(funds, widestring, false);
    }
    else if (varcmp(CAT_MotiveValue0, zVarName))
    {
        if (!get_motive_rating_value(0, widestring))
        {
            return NULL;
        }
    }
    else if (varcmp(CAT_MotiveValue1, zVarName))
    {
        if (!get_motive_rating_value(1, widestring))
        {
            return NULL;
        }
    }
    else if (varcmp(CAT_MotiveValue2, zVarName))
    {
        if (!get_motive_rating_value(2, widestring))
        {
            return NULL;
        }
    }
    else if (varcmp(CAT_MotiveValue3, zVarName))
    {
        if (!get_motive_rating_value(3, widestring))
        {
            return NULL;
        }
    }
    else if (varcmp(CAT_ObjDescription, zVarName))
    {
        cCellInfo* pCellInfo = get_cell_info_at_gridindex(m_CurrentGridIndex);
        if (!pCellInfo)
        {
            return NULL;
        }

        if (pCellInfo->mIsLocked)
        {
            if (pCellInfo->mPCTType == kPCTType_Object)
            {
                const ObjDefinition* pObjDefinition = UISimulatorSupport::get_definition(pCellInfo->mpObjSelector);
                if (!pObjDefinition)
                {
                    return NULL;
                }

                unsigned short numberstring[64];
                ewcscpy(numberstring, UISimulatorSupport::COLOR_RedText);
                makeMoneyString(pObjDefinition->aspirationThreshhold * 100,
                                numberstring + ewcslen(UISimulatorSupport::COLOR_RedText), false);
                UIDB::UIDBSetString("unlock_aspiration_points", numberstring);

                pString = _globals.GetPDAString("cat_locked_msg");
                if (!pString)
                {
                    return NULL;
                }
                ewcscpy(widestring, pString);
            }
            else
            {
                pCellInfo->GetDesc(widestring);
            }
        }
        else
        {
            pCellInfo->GetDesc(widestring);
        }
    }
    else if (varcmp(CAT_ObjInfo1, zVarName))
    {
        cCellInfo* pCellInfo = get_cell_info_at_gridindex(m_CurrentGridIndex);
        if (!pCellInfo)
        {
            return NULL;
        }

        int price = pCellInfo->GetPrice();
        bool bIsRed = price > GetSimulatorFunds();
        UISimulatorSupport::MakeCatalogPriceMoneyString(widestring, price, bIsRed);
    }
    else if (varcmp(CAT_ObjInfo2, zVarName)) {}
    else if (varcmp(CAT_ObjName, zVarName))
    {
        cCellInfo* pCellInfo = get_cell_info_at_gridindex(m_CurrentGridIndex);
        if (!pCellInfo)
        {
            return NULL;
        }

        if (_globals.Cheats.m_cheatShowSelectorNames)
        {
            if (pCellInfo->mPCTType == kPCTType_Object)
            {
                const char* zName = pCellInfo->mpObjSelector->GetName();
                char tempbuff[1024];
                if (!zName)
                {
                    zName = "";
                }

                if (pCellInfo->mpObjSelector->GetIsPerson() && strcmp(zName, kUserDefined) == 0)
                {
                    get_person_selector_name(pCellInfo->mpObjSelector, tempbuff);
                    zName = tempbuff;
                }

                UTF8ToUCS2(zName, strlen(zName) + 1, widestring);
            }
            else if (pCellInfo->mPCTType == kPCTType_Wallpaper || pCellInfo->mPCTType == kPCTType_Floor)
            {
                pCellInfo->GetName(widestring);

                size_t len = ewcslen(widestring);
                widestring[len] = L' ';
                len++;
                makeNumberString(pCellInfo->mItemID, &widestring[len]);
            }
            else if (!pCellInfo->GetName(widestring))
            {
                return NULL;
            }
        }
        else if (!pCellInfo->GetName(widestring))
        {
            return NULL;
        }
    }
    else if (varcmp(CAT_ObjPrice, zVarName)) {}
    else if (varcmp(CAT_Points, zVarName))
    {
        makeMoneyString(GetSimPetPoints(), widestring, false);
    }
    else if (varcmp(CAT_ScreenTitle, zVarName))
    {
        if (!m_pTabInfo)
        {
            return NULL;
        }

        const PCTTabInfo* pInfo = &m_pTabInfo[m_BBSSelectionIndex];
        if (!pInfo)
        {
            return NULL;
        }

        pString = _globals.GetPDAString(pInfo->mTabNameString);
        if (!pString)
        {
            return NULL;
        }
        ewcscpy(widestring, pString);
    }
    else if (varcmp(CAT_TabName, zVarName))
    {
        return NULL;
    }
    else if (varcmp(BBS_title, zVarName))
    {
        switch (m_BBTButtonID)
        {
            case kBBTButton_ToolMenu:
                pString = _globals.GetPDAString("main_buildbuy");
                break;
            case kBBTButton_ObjectCatalog:
                pString = _globals.GetPDAString("catalog_objects");
                break;
            case kBBTButton_Huts:
                pString = _globals.GetPDAString("cat_tab_huts");
                break;
            case kBBTButton_AddWallpaper:
                pString = _globals.GetPDAString("cat_tab_wallpaper");
                break;
            case kBBTButton_AddFloor:
                pString = _globals.GetPDAString("cat_tab_floors");
                break;
            default:
                pString = _globals.GetPDAString("header_catalog_buildbuy");
                break;
        }

        if (!pString)
        {
            return NULL;
        }
        ewcscpy(widestring, pString);
    }
    else if (varcmp(BBS_section0, zVarName))
    {
        pString = _globals.GetPDAString("main_catalog_buy");
        if (!pString)
        {
            return NULL;
        }
        ewcscpy(widestring, pString);
    }
    else if (varcmp(BBS_section1, zVarName))
    {
        pString = _globals.GetPDAString("main_catalog_build");
        if (!pString)
        {
            return NULL;
        }
        ewcscpy(widestring, pString);
    }
    else if (varcmp(BBS_section, zVarName))
    {
        if (!m_pTabInfo)
        {
            return NULL;
        }

        const PCTTabInfo* pInfo = &m_pTabInfo[m_BBSSelectionIndex];
        if (!pInfo)
        {
            return NULL;
        }

        pString = _globals.GetPDAString(pInfo->mTabNameString);
        if (!pString)
        {
            return NULL;
        }
        ewcscpy(widestring, pString);
    }
    else
    {
        return NULL;
    }

    E_ASSERT(ewcslen(widestring) < kLocalizableStringSize);
    doUIQDStringSubstitution(widestring);
    size_t len = ewcslen(widestring);

    unsigned short* pResultString = (unsigned short*)SimsAptMalloc((ewcslen(widestring) + 1) * sizeof(*pResultString));
    ewcscpy(pResultString, widestring);
    return pResultString;
}

void PCTTarget::Update()
{
    ePCTInteractorState s = get_interactor_state();
    switch (s)
    {
        case kPCTIS_ObjectInHand:
        case kPCTIS_WallAnchored:
        case kPCTIS_FloorAnchored:
        case kPCTIS_PaperAnchored:
            break;
        default:
            if (m_pController->GetCmdDown(ECTRL_CMD_PAUSE, m_ControllerFilterID))
            {
                UISimulatorSupport::play_sound(kSample_ui_back);
                exit_build_buy();
            }
            break;
    }

    if (m_pBBHTarget && m_pBBHTarget->IsBuildBuyHUDActive())
    {
        m_pBBHTarget->UpdateBuildBuyHUD();
    }

    m_FireMarshall.LaunchWarnings();

    if (kTestCatalogObjects)
    {
        static int plotX = 1;
        static int plotY = 1;
        cFixedWorld* pWorld = GetFixedWorld();
        static int worldSizeX = pWorld->GetXSize();
        static int worldSizeY = pWorld->GetYSize();
        static int plotPattern[kTestPlotSize * kTestPlotSize][2] = {
            { -1, 1 }, { 0, 0 }, { 1, 0 }, { 1, -1 }, { 0, -1 }, { -1, -1 }, { -1, 0 }, { 0, 1 }, { 1, 1 },
        };
        static int plotIndex = 0;
        static size_t selectorIndex = 0;
        static cXObject* pObject = NULL;

        if (!pObject && selectorIndex < m_SelectorCount)
        {
            pObject = InteractorModule::CreateObjectFromGUID(m_pSelectorArray[selectorIndex]->GetGUID());
            selectorIndex++;
        }

        if (pObject && plotY < worldSizeY)
        {
            FTilePt tile(plotX + plotPattern[plotIndex][0], plotY + plotPattern[plotIndex][1]);
            bool bCanPlace = pObject->UserCanPlace(tile, 1, NULL, 0);
            if (bCanPlace)
            {
                pObject->UserPlace(tile, 1, NULL, 0);
            }

            plotIndex++;
            if (bCanPlace || plotIndex == EAArrayCount(plotPattern))
            {
                if (!bCanPlace)
                {
                    GetObjectModule()->KillObject(pObject->GetID());
                }

                pObject = NULL;
                plotIndex = 0;
                plotX += kTestPlotSize;
                if (plotX >= worldSizeX)
                {
                    plotX = 1;
                    plotY += kTestPlotSize;
                }
            }
        }
    }
}

size_t PCTTarget::get_cell_info_array_index(size_t gridindex) const
{ return m_CurrentColumnIndex * kCellsPerColumn + gridindex; }

PCTTarget::cCellInfo* PCTTarget::get_cell_info_at_gridindex(size_t gridindex) const
{
    const size_t cellinfoindex = get_cell_info_array_index(gridindex);
    if (cellinfoindex >= m_CellInfoCount)
    {
        return NULL;
    }
    return &m_pCellInfo[cellinfoindex];
}

bool PCTTarget::on_tab_changed()
{
    // POTENTIAL RETAIL BUG: off by one
    if (m_CurrentTabIndex > m_TabCount)
    {
        return false;
    }

    SAFE_DELETE_ARR(m_pCellInfo);
    m_CellInfoCount = 0;

    const PCTTabInfo* pCurrTabInfo = &m_pTabInfo[m_CurrentTabIndex];
    switch (pCurrTabInfo->mPCTType)
    {
        case kPCTType_Object:
            on_tab_changed_objects(kPCTType_Object);
            break;
        case kPCTType_HutObject:
            on_tab_changed_objects(kPCTType_HutObject);
            break;
        case kPCTType_Wall:
            on_tab_changed_wall();
            break;
        case kPCTType_Wallpaper:
            on_tab_changed_wallpaper();
            break;
        case kPCTType_Floor:
            on_tab_changed_floor();
            break;
        case kPCTType_None:
        default:
            break;
    }

    return true;
}

static bool filter_object(const PCTTarget::PCTTabInfo* pTabInfo, ObjSelector* pObjSelector)
{
    if (!pObjSelector || pObjSelector->GetIsMultiTileSubObject())
    {
        return false;
    }

    const ObjDefinition* pObjDefinition = UISimulatorSupport::get_definition(pObjSelector);
    if (!pObjDefinition)
    {
        return false;
    }

    if (pObjDefinition->buildModeType != pTabInfo->mBuildModeType)
    {
        return false;
    }
    if (pTabInfo->mFunctionFlags != 0 && !(pObjDefinition->functionFlags & pTabInfo->mFunctionFlags))
    {
        return false;
    }

    return true;
}

bool PCTTarget::on_tab_changed_objects(PCTTarget::ePCTType type)
{
    const PCTTabInfo* pCurrTabInfo = &m_pTabInfo[m_CurrentTabIndex];
    if (!pCurrTabInfo)
    {
        return false;
    }

    size_t selectorindex;
    for (selectorindex = 0; selectorindex < m_SelectorCount; selectorindex++)
    {
        if (filter_object(pCurrTabInfo, m_pSelectorArray[selectorindex]))
        {
            m_CellInfoCount++;
        }
    }

    if (m_CellInfoCount == 0)
    {
        return true;
    }

    size_t cellinfoindex = 0;
    m_pCellInfo = new cCellInfo[m_CellInfoCount];
    for (selectorindex = 0; selectorindex < m_SelectorCount && cellinfoindex < m_CellInfoCount; selectorindex++)
    {
        if (filter_object(pCurrTabInfo, m_pSelectorArray[selectorindex]))
        {
            m_pCellInfo[cellinfoindex++].Init(m_pSelectorArray[selectorindex], type);
        }
    }

    int (*pQSortFunc)(const void*, const void*) = NULL;
    switch (m_SortType)
    {
        case kCatalogSortByName:
            if (_globals.Cheats.m_cheatShowSelectorNames)
            {
                pQSortFunc = sort_selectors_by_selector_name;
            }
            else
            {
                pQSortFunc = sort_selectors_by_name;
            }
            break;
        case kCatalogSortByCost:
            pQSortFunc = sort_cellinfo_by_cost;
            break;
    }

    if (pQSortFunc)
    {
        qsort(m_pCellInfo, m_CellInfoCount, sizeof(cCellInfo), pQSortFunc);
    }

    return true;
}

bool PCTTarget::on_tab_changed_wall()
{
    const FenceSet& fenceset = _globals.GetFenceSet();
    m_CellInfoCount = fenceset.size() + 1;
    m_pCellInfo = new cCellInfo[m_CellInfoCount];
    m_pCellInfo[0].Init(kNormalStyle, UISimulatorSupport::GetFenceDataFromWallStyle(kNormalStyle));

    size_t cellinfoindex = 1;
    for (FenceData* const* it = fenceset.begin(); it != fenceset.end(); ++it)
    {
        const FenceData* pFenceData = *it;
        if (pFenceData)
        {
            m_pCellInfo[cellinfoindex].Init(pFenceData->type, pFenceData);
            cellinfoindex++;
        }
    }

    int (*pQSortFunc)(const void*, const void*) = NULL;
    switch (m_SortType)
    {
        case kCatalogSortByName:
            pQSortFunc = sort_walls_by_name;
            break;
        case kCatalogSortByCost:
            pQSortFunc = sort_cellinfo_by_cost;
            break;
    }

    if (pQSortFunc)
    {
        qsort(m_pCellInfo + 1, m_CellInfoCount - 1, sizeof(cCellInfo), pQSortFunc);
    }

    return true;
}

static bool filter_wallpaper(WallTile::CATEGORY category, WallTile* pWallTile)
{
    if (!pWallTile)
    {
        return false;
    }
    if (pWallTile->category != category)
    {
        return false;
    }

    return pWallTile->displayInCatalog != 0;
}

bool PCTTarget::on_tab_changed_wallpaper()
{
    const PCTTabInfo* pCurrTabInfo = &m_pTabInfo[m_CurrentTabIndex];
    if (!pCurrTabInfo)
    {
        return false;
    }

    const WallSet& wallset = _globals.GetWallSet();
    m_CellInfoCount = 0;
    WallTile* const* it;
    for (it = wallset.begin(); it != wallset.end(); ++it)
    {
        if (filter_wallpaper((WallTile::CATEGORY)pCurrTabInfo->mBuildModeType, *it))
        {
            m_CellInfoCount++;
        }
    }

    if (m_CellInfoCount == 0)
    {
        return true;
    }

    m_pCellInfo = new cCellInfo[m_CellInfoCount];
    int wallpaperid = 0;
    size_t cellinfoindex = 0;
    for (it = wallset.begin(); it != wallset.end() && cellinfoindex < m_CellInfoCount; ++it, ++wallpaperid)
    {
        if (filter_wallpaper((WallTile::CATEGORY)pCurrTabInfo->mBuildModeType, *it))
        {
            m_pCellInfo[cellinfoindex].Init(wallpaperid, *it);
            cellinfoindex++;
        }
    }

    int (*pQSortFunc)(const void*, const void*) = NULL;
    switch (m_SortType)
    {
        case kCatalogSortByName:
            pQSortFunc = sort_wallpaper_by_name;
            break;
        case kCatalogSortByCost:
            pQSortFunc = sort_wallpaper_by_cost;
            break;
    }

    if (pQSortFunc)
    {
        qsort(m_pCellInfo, m_CellInfoCount, sizeof(cCellInfo), pQSortFunc);
    }

    return true;
}

static bool filter_floor(int floorid, unsigned int grassid, FloorTile::CATEGORY category, FloorTile* pFloorTile)
{
    if (!pFloorTile)
    {
        return false;
    }
    if (floorid == 0)
    {
        return false;
    }
    if (pFloorTile->shaderID == grassid)
    {
        return false;
    }
    if (pFloorTile->category != category)
    {
        return false;
    }

    return pFloorTile->displayInCatalog != 0;
}

bool PCTTarget::on_tab_changed_floor()
{
    const PCTTabInfo* pCurrTabInfo = &m_pTabInfo[m_CurrentTabIndex];
    if (!pCurrTabInfo)
    {
        return false;
    }

    const FloorSet& floorset = _globals.GetFloorSet();
    m_CellInfoCount = 0;
    size_t floorid = 0;
    FloorTile* const* it;
    for (it = floorset.begin(); it != floorset.end(); ++it, ++floorid)
    {
        if (filter_floor(floorid, m_GrassShaderID, (FloorTile::CATEGORY)pCurrTabInfo->mBuildModeType, *it))
        {
            m_CellInfoCount++;
        }
    }

    if (m_CellInfoCount == 0)
    {
        return true;
    }

    m_pCellInfo = new cCellInfo[m_CellInfoCount];
    size_t cellindex = 0;
    floorid = 0;
    for (it = floorset.begin(); it != floorset.end() && cellindex < m_CellInfoCount; ++it, ++floorid)
    {
        if (filter_floor(floorid, m_GrassShaderID, (FloorTile::CATEGORY)pCurrTabInfo->mBuildModeType, *it))
        {
            m_pCellInfo[cellindex].Init(floorid, *it);
            cellindex++;
        }
    }

    int (*pQSortFunc)(const void*, const void*) = NULL;
    switch (m_SortType)
    {
        case kCatalogSortByName:
            pQSortFunc = sort_floors_by_name;
            break;
        case kCatalogSortByCost:
            pQSortFunc = sort_floors_by_cost;
            break;
    }

    if (pQSortFunc)
    {
        qsort(m_pCellInfo, m_CellInfoCount, sizeof(cCellInfo), pQSortFunc);
    }

    return true;
}

bool PCTTarget::on_selection_changed()
{
    calc_motive_ratings();

    for (size_t index = 0; index < kNumMotiveRatings; index++)
    {
        if (m_MotiveRatingValues[index])
        {
            unsigned int shaderid = UISimulatorSupport::MotiveShaderIDs[m_MotiveRatingIDs[index]];
            Install2DObject(m_MotiveShaderTable[index], shaderid, 0);
        }
    }

    cCellInfo* pCellInfo = get_cell_info_at_gridindex(m_CurrentGridIndex);
    m_bShowObjDisp2D = false;
    m_bShowObjDisp3D = false;
    if (update_object_shader() && pCellInfo)
    {
        switch (pCellInfo->mPCTType)
        {
            case kPCTType_None:
                break;
            case kPCTType_Object:
            case kPCTType_HutObject:
                m_bShowObjDisp3D = true;
                break;
            case kPCTType_Wall:
            case kPCTType_Wallpaper:
            case kPCTType_Floor:
                m_bShowObjDisp2D = true;
                break;
        }
    }

    m_CanAffordObject = can_afford_selection();
    set_control_visible(CAT_ObjDisp2D, m_bShowObjDisp2D);
    if (!m_bShowObjDisp2D && m_pUi2d->ContainsEntry(CAT_ObjDisp2D))
    {
        UnInstall2DObject(CAT_ObjDisp2D);
    }

    set_control_visible(CAT_ObjDisp3D, m_bShowObjDisp3D);
    if (!m_bShowObjDisp3D && m_pUi3d->ContainsEntry(CAT_ObjDisp3D))
    {
        UnInstall3DObject(CAT_ObjDisp3D);
    }

    return true;
}

bool PCTTarget::on_PCT_EnterPlaceMode()
{
    cCellInfo* pCellInfo = get_cell_info_at_gridindex(m_CurrentGridIndex);
    if (!pCellInfo)
    {
        return false;
    }

    int type = pCellInfo->mPCTType;
    if (pCellInfo->mPCTType != kPCTType_None && type >= 0 && type < kPCTType_COUNT)
    {
        if (!m_FireMarshall.AllowPlacement())
        {
            return false;
        }

        if (!_globals.Cheats.m_cheatEnableFreeItems && pCellInfo->GetPrice() > GetSimulatorFunds())
        {
            return false;
        }

        m_IsPlaceMode = true;
        return set_dialog_visible(false, false, true);
    }

    return false;
}

bool PCTTarget::on_PCT_SetVisible(bool visible)
{
    m_IsVisible = visible;
    if (visible)
    {
        m_pBBHTarget->HideBuildBuyHUD();

        if (m_BBSControllerFilterID)
        {
            popAptButtonFilter(m_BBSControllerFilterID);
            m_BBSControllerFilterID = 0;
        }

#if defined(EA_PLATFORM_REVOLUTION)
        if (!m_SecondaryCURRefID)
        {
            CURTarget::Instance()->DelVisibilityRef(m_SecondaryCURRefID, "Secondary PCT BBS del");
        }
#endif
    }
    else
    {
        if (m_IsCancelled)
        {
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU);
            return true;
        }

        if (m_IsPlaceMode)
        {
            m_pBBHTarget->ShowBuildBuyHUD();
            cCellInfo* pCellInfo = get_cell_info_at_gridindex(m_CurrentGridIndex);
            return enter_place_mode(pCellInfo);
        }

        if (m_TabCount == 1)
        {
            m_BBTButtonID = kBBTButton_ToolMenu;
            m_BBSSelectionIndex = m_SavedToolIndex;
            m_pTabInfo = BB5TabInfoForTools;
            m_TabCount = EAArrayCount(BB5TabInfoForTools);
            launch_bbs();
        }
        else
        {
            m_BBSControllerFilterID = pushAptButtonFilterALL("BBS");
            _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_BuildBuySections);

            if (m_SecondaryCURRefID)
            {
                CURTarget::Instance()->AddVisibilityRef(m_SecondaryCURRefID, "Secondary PCT BBS add");
            }

            CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "PCT - Push To Top");
        }
    }

    return true;
}

bool PCTTarget::update_object_shader()
{
    const size_t cellinfoindex = get_cell_info_array_index(m_CurrentGridIndex);
    if (cellinfoindex >= m_CellInfoCount)
    {
        return false;
    }

    cCellInfo* pCellInfo = m_pCellInfo + cellinfoindex;
    if (!pCellInfo)
    {
        return false;
    }

    ObjectDefinition info;
    switch (pCellInfo->mPCTType)
    {
        case kPCTType_Object:
        case kPCTType_HutObject:
            if (UISimulatorSupport::GetObjSelector3dDisplayInfo(pCellInfo->mpObjSelector, &info) == false)
            {
                return false;
            }
            return Install3DObject(CAT_ObjDisp3D, info.characterID, info.modelID, info.animationID, 0) != false;
        case kPCTType_Wall:
        case kPCTType_Wallpaper:
        case kPCTType_Floor:
            if (pCellInfo->mShaderID == 0)
            {
                return false;
            }
            return Install2DObject(CAT_ObjDisp2D, pCellInfo->mShaderID, 0) != false;
        case kPCTType_None:
        default:
            return false;
    }
}

bool PCTTarget::calc_motive_ratings()
{
    memset(m_MotiveRatingIDs, 0, sizeof(m_MotiveRatingIDs));
    memset(m_MotiveRatingValues, 0, sizeof(m_MotiveRatingValues));

    const size_t cellinfoindex = get_cell_info_array_index(m_CurrentGridIndex);
    if (cellinfoindex >= m_CellInfoCount)
    {
        return false;
    }

    cCellInfo* pCellInfo = m_pCellInfo + cellinfoindex;
    if (!pCellInfo)
    {
        return false;
    }
    if (pCellInfo->mPCTType != kPCTType_Object)
    {
        return false;
    }

    ObjSelector* pObjSelector = pCellInfo->mpObjSelector;
    if (!pObjSelector)
    {
        return false;
    }

    pObjSelector = pObjSelector->GetMasterSelector();
    if (!pObjSelector)
    {
        return false;
    }

    eastl::multimap<int, int, eastl::greater<int> > intmap;
    int index;
    for (index = 0; index < kCatalogRatingCount; index++)
    {
        int ratingvalue = pObjSelector->GetCatalogRating(index);
        if (UISimulatorSupport::IsSkillCatalogRating(index) && ratingvalue != 0)
        {
            ratingvalue = UISimulatorSupport::kSkillCatalogRatingValue;
        }

        intmap.insert(eastl::pair<const int, int>(ratingvalue, index));
    }

    size_t motivedisplaycount = kNumMotiveRatings;
    if (intmap.size() < kNumMotiveRatings)
    {
        motivedisplaycount = intmap.size();
    }

    index = 0;
    eastl::multimap<int, int, eastl::greater<int>, eastl::allocator>::const_iterator it = intmap.begin();
    for (index = 0; index < (int)motivedisplaycount; index++, ++it)
    {
        m_MotiveRatingIDs[index] = (*it).second;
        m_MotiveRatingValues[index] = (*it).first;
    }

    return true;
}

bool PCTTarget::get_motive_rating_value(size_t index, unsigned short* pDst) const
{
    if (!m_MotiveRatingValues[index])
    {
        return false;
    }
    if (UISimulatorSupport::IsSkillCatalogRating(m_MotiveRatingIDs[index]))
    {
        return false;
    }

    makeNumberString(m_MotiveRatingValues[index], pDst);
    return true;
}

bool PCTTarget::set_control_visible(const char*, bool) { return true; }

bool PCTTarget::set_dialog_visible(bool visible, bool, bool flowForward)
{
    m_bFlashFlowForward = flowForward;
    if (visible)
    {
        UISimulatorSupport::ClearActionMenu();
        AptViewer_CallFunction("catShow", NULL, NULL, 0, NULL);
    }
    else
    {
        AptViewer_CallFunction("catHide", NULL, NULL, 0, NULL);
    }

    return true;
}

bool PCTTarget::can_afford_selection() const
{
    cCellInfo* pCellInfo = get_cell_info_at_gridindex(m_CurrentGridIndex);
    if (!pCellInfo)
    {
        return false;
    }

    int funds = GetSimulatorFunds();
    int price = pCellInfo->GetPrice();
    bool result = funds >= price;

    if (pCellInfo->mIsLocked)
    {
        result = false;
    }
    if (_globals.Cheats.m_cheatEnableFreeItems)
    {
        result = true;
    }

    return result;
}

bool PCTTarget::on_PCT_ShowHelp(int)
{
    switch (m_BBTButtonID)
    {
        case kBBTButton_ObjectCatalog:
        case kBBTButton_ObjectGrab:
        case kBBTButton_ObjectClone:
        case kBBTButton_Huts:
            m_HelpDialog.SpawnHelpDialog("cat_grab_help", NULL, false, NULL);
            break;
        case kBBTButton_AddWall:
        case kBBTButton_AddWallpaper:
        case kBBTButton_AddFloor:
            m_HelpDialog.SpawnHelpDialog("cat_build_help", NULL, false, NULL);
            break;
        case kBBTButton_DeleteWall:
        case kBBTButton_DeleteWallpaper:
        case kBBTButton_DeleteFloor:
            m_HelpDialog.SpawnHelpDialog("cat_removal_help", NULL, false, NULL);
            break;
        default:
            return false;
    }

    return true;
}

bool PCTTarget::enter_tool_mode(PCTTarget::ePCTType t, bool bSetStartPos)
{
    SetUIStatusText(NULL);
    m_BuildItemPrice = 0;
    m_BuildItemShaderID = 0;

    if (m_pBBHTarget)
    {
        m_pBBHTarget->ShowBuildBuyHUD();
        m_pBBHTarget->SetCurrentPriceAndShaderID(NULL, 0);
        m_pBBHTarget->SetSellingPig(false);
    }

    switch (t)
    {
        case kPCTType_Object:
        {
            if (m_pBBHTarget)
            {
                m_pBBHTarget->SetBBHMode(BBHTarget::eBBHMode_Grab);
            }

            InteractorModule::GrabManipulator::GrabManipulatorParams params;
            params.iPlayerID = 0;
            params.m_pFireMarshall = &m_FireMarshall;
            params.fnNotificationCallBack =
                (void (*)(InteractorModule::Interactor::CallbackData*))static_GrabManipulatorCallback;
            params.uiCallbackUserData = (int)this;

            if (bSetStartPos)
            {
                InteractorModule::Interactor* pInteractor =
                    InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(
                        0, InteractorModule::PLACE_MANIPULATOR);
                if (pInteractor)
                {
                    params.m_UseStartPos = true;
                    params.m_StartPos = pInteractor->GetPos();
                }
            }

            bool result = InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
            return result;
        }

        case kPCTType_HutObject:
            return enter_hut_mode(NULL, false);

        case kPCTType_Wall:
            return enter_wall_mode(NULL, false);

        case kPCTType_Wallpaper:
            return enter_wallpaper_mode(NULL, false);

        case kPCTType_Floor:
            return enter_floor_mode(NULL, false);

        case kPCTType_None:
        default:
            return false;
    }
}

bool PCTTarget::GrabManipulatorCallback(const InteractorModule::Interactor::CallbackData* pData)
{
    const InteractorModule::GrabManipulator::CallbackData* pGrabData =
        (const InteractorModule::GrabManipulator::CallbackData*)pData;

    switch (pData->state)
    {
        case InteractorModule::Interactor::CNS_SESSION_CANCEL:
            UISimulatorSupport::set_interactor_to_null();
            set_dialog_visible(true, false, false);
            SetUIStatusText(NULL);
            UISimulatorSupport::play_sound(kSample_ui_back);
            return true;

        case InteractorModule::Interactor::CNS_OPERATION_STATE_CANCEL:
            if (m_pBBHTarget)
            {
                m_pBBHTarget->SetBBHMode(BBHTarget::eBBHMode_Grab);
                m_pBBHTarget->SetCurrentPriceAndShaderID(NULL, 0);
                m_pBBHTarget->SetSellingPig(false);
            }

            SetUIStatusText(NULL);
            return true;

        case InteractorModule::Interactor::CNS_OPERATION_STATE_SUCCESS:
            GetHouse()->ComputeAndStoreLotData();

            if (m_pBBHTarget)
            {
                m_pBBHTarget->SetBBHMode(BBHTarget::eBBHMode_Grab);
                m_pBBHTarget->SetCurrentPriceAndShaderID(NULL, 0);
                m_pBBHTarget->SetSellingPig(false);
            }

            if (pGrabData->m_IsCloneMode)
            {
                if (!_globals.Cheats.m_cheatEnableFreeItems)
                {
                    NotifyWantsFearsSystemOfPurchase(pGrabData->m_pCurrentObject->GetSelector());
                    int price = UISimulatorSupport::get_price(pGrabData->m_pCurrentObject->GetSelector());
                    int newfunds = GetSimulatorFunds() - price;
                    SetSimulatorFunds(newfunds);
                }

                UISimulatorSupport::play_sound(kSample_ui_place_object);
            }
            else
            {
                UISimulatorSupport::play_sound(kSample_ui_place_object);
            }

            SetUIStatusText(NULL);
            return true;

        case InteractorModule::Interactor::CNS_OPERATION_STATE_GRAB_PICKUP:
            PickedUpObject(pGrabData->m_pCurrentObject, pGrabData->m_IsCloneMode);
            return true;

        case InteractorModule::Interactor::CNS_OPERATION_STATE_GRAB_REMOVE_FROM_WORLD:
            if (pGrabData->m_pCurrentObject)
            {
                bool bWasPlacedFromInventory = pGrabData->m_pCurrentObject->GetWasPlacedByPlayer();
                if (_globals.Cheats.m_cheatEnableFreeItems)
                {
                    bWasPlacedFromInventory = true;
                }

                m_UIDialog.continueType = 1;
                m_UIDialog.timeoutEnabled = 0;

                if (bWasPlacedFromInventory)
                {
                    m_UIDialog.number_of_selections = 3;
                    m_UIDialog.preselected = UIDialog::kSelection2;
                    m_UIDialog.title = _globals.GetPDAString("cat_sell_dialog_title");
                    m_UIDialog.body = _globals.GetPDAString("cat_sell_dialog_body");
                    m_UIDialog.selection0 = _globals.GetNewUIString("yes", NULL);
                    m_UIDialog.selection1 = _globals.GetNewUIString("dlg_add_to_inventory", NULL);
                    m_UIDialog.selection2 = _globals.GetNewUIString("no", NULL);

                    m_UIDialog.m_cbFtor =
                        makeFunctor((CBFunctor1<int>*)NULL, *this, &PCTTarget::sell_dialog_selection_callback);
                    m_UIDialog.m_cbFtorZeroInputs =
                        makeFunctor((CBFunctor0*)NULL, m_UIDialog, &UIDialog::ZeroInputCallback);
                    m_UIDialog.m_cbFtorDialogClosed =
                        makeFunctor((CBFunctor0*)NULL, m_UIDialog, &UIDialog::DialogClosedCallback);
                }
                else
                {
                    m_UIDialog.number_of_selections = 2;
                    m_UIDialog.preselected = UIDialog::kSelection1;
                    m_UIDialog.title = _globals.GetPDAString("inv_add_reject_delete_title");
                    m_UIDialog.body = _globals.GetPDAString("inv_add_reject_delete_query");
                    m_UIDialog.selection0 = _globals.GetNewUIString("yes", NULL);
                    m_UIDialog.selection1 = _globals.GetNewUIString("no", NULL);

                    m_UIDialog.m_cbFtor =
                        makeFunctor((CBFunctor1<int>*)NULL, *this, &PCTTarget::delete_dialog_selection_callback);
                    m_UIDialog.m_cbFtorZeroInputs =
                        makeFunctor((CBFunctor0*)NULL, *this, &PCTTarget::ZeroInputCallback);
                    m_UIDialog.m_cbFtorDialogClosed =
                        makeFunctor((CBFunctor0*)NULL, *this, &PCTTarget::DialogClosedCallback);
                }

                m_bUIDialogExecuting = true;
                m_UIDialog.SpawnDialog();
            }

            return true;

        case InteractorModule::Interactor::CNS_SHOW_CATALOG:
            launch_bbs();
            return true;

        case InteractorModule::Interactor::CNS_EXIT_TOOL:
            UISimulatorSupport::play_sound(kSample_ui_back);
            UISimulatorSupport::set_interactor_to_null();
            if (m_BBTButtonID == kBBTButton_ObjectCatalog)
            {
                set_dialog_visible(true, false, false);
            }
            else
            {
                m_BBTButtonID = kBBTButton_ToolMenu;
                m_pTabInfo = BB5TabInfoForTools;
                m_TabCount = EAArrayCount(BB5TabInfoForTools);
                launch_bbs();
            }
            return true;

        case InteractorModule::Interactor::CNS_EVENT_UNDO:
            return on_undo();

        default:
            return false;
    }
}

void PCTTarget::delete_dialog_selection_callback(int selection)
{
    m_bUIDialogExecuting = false;

    if (selection != UIDialog::kSelection0)
    {
        return;
    }

    UISimulatorSupport::DeleteObjectInHand();
    UISimulatorSupport::play_sound(kSample_ui_remove_object);

    if (m_pBBHTarget)
    {
        m_pBBHTarget->SetBBHMode(BBHTarget::eBBHMode_Grab);
        m_pBBHTarget->SetSellingPig(false);
        m_pBBHTarget->SetCurrentPriceAndShaderID(NULL, 0);
    }

    m_FireMarshall.UpdateFireCode();
}

void PCTTarget::sell_dialog_selection_callback(int selection)
{
    m_bUIDialogExecuting = false;

    if (selection == UIDialog::kSelection0)
    {
        UISimulatorSupport::SellObjectInHand();
    }
    else if (selection == UIDialog::kSelection1)
    {
        if (!UISimulatorSupport::PlaceObjectInHandToCurrentFamilyInventory())
        {
            m_HelpDialog.SpawnHelpDialog("inv_full_dlg_title_shp", "inv_full_dlg_text_shp", NULL, true, "ok");
        }
        else
        {
            UISimulatorSupport::play_sound(kSample_ui_remove_object);
        }
    }
    else
    {
        return;
    }

    m_CanAffordObject = can_afford_selection();
    if (m_pBBHTarget)
    {
        m_pBBHTarget->SetBBHMode(BBHTarget::eBBHMode_Grab);
        m_pBBHTarget->SetSellingPig(false);
        m_pBBHTarget->SetCurrentPriceAndShaderID(NULL, 0);
    }
}

bool PCTTarget::enter_place_mode(PCTTarget::cCellInfo* pCellInfo)
{
    bool result;

    SetUIStatusText(NULL);
    if (!pCellInfo)
    {
        return false;
    }

    if (m_pBBHTarget)
    {
        m_pBBHTarget->ShowBuildBuyHUD();
        m_pBBHTarget->SetSellingPig(false);
    }

    m_BuildItemPrice = pCellInfo->GetPrice();
    m_BuildItemShaderID = pCellInfo->mShaderID;
    UISimulatorSupport::play_sound(kSample_ui_select);

    switch (pCellInfo->mPCTType)
    {
        case kPCTType_Object:
        {
            if (m_pBBHTarget)
            {
                BBHPriceInfo priceInfo(pCellInfo->GetPrice(), 0, true);
                m_pBBHTarget->SetCurrentPriceAndShaderID(&priceInfo, pCellInfo->mShaderID);
                m_pBBHTarget->SetBBHMode(BBHTarget::eBBHMode_Place);
            }

            InteractorModule::PlaceManipulator::PlaceManipulatorParams params;
            params.iPlayerID = 0;
            params.m_pFireMarshall = &m_FireMarshall;
            params.fnNotificationCallBack =
                (void (*)(InteractorModule::Interactor::CallbackData*))static_PlaceManipulatorCallback;
            params.uiCallbackUserData = (int)this;
            params.m_ObjectGUID = pCellInfo->mpObjSelector->GetGUID();
            params.m_ColorIndex = 0;

            result = InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
            return result;
        }

        case kPCTType_HutObject:
        {
            if (m_pBBHTarget)
            {
                BBHPriceInfo priceInfo(pCellInfo->GetPrice(), 0, true);
                m_pBBHTarget->SetCurrentPriceAndShaderID(&priceInfo, pCellInfo->mShaderID);
                m_pBBHTarget->SetBBHMode(BBHTarget::eBBHMode_HutPlace);
            }

            InteractorModule::HutPlaceManipulator::HutPlaceManipulatorParams params;
            params.iPlayerID = 0;
            params.m_pFireMarshall = &m_FireMarshall;
            params.fnNotificationCallBack =
                (void (*)(InteractorModule::Interactor::CallbackData*))static_HutPlaceManipulatorCallback;
            params.uiCallbackUserData = (int)this;
            params.m_ObjectGUID = pCellInfo->mpObjSelector->GetGUID();
            params.m_ColorIndex = 0;

            result = InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
            return result;
        }

        case kPCTType_Wall:
            return enter_wall_mode(pCellInfo, true);

        case kPCTType_Wallpaper:
            return enter_wallpaper_mode(pCellInfo, true);

        case kPCTType_Floor:
            return enter_floor_mode(pCellInfo, true);

        default:
            return false;
    }
}

bool PCTTarget::PickedUpObject(cXObject* pObject, bool bIsCloneMode)
{
    bool showpig = true;
    int price = 0;

    if (pObject)
    {
        if (pObject->GetWasPlacedByPlayer() || bIsCloneMode)
        {
            price = UISimulatorSupport::GetObjectValue(pObject);
            showpig = true;
        }
        else
        {
            price = 0;
            showpig = false;
        }
    }

    if (m_pBBHTarget)
    {
        if (bIsCloneMode)
        {
            m_pBBHTarget->SetBBHMode(BBHTarget::eBBHMode_Clone);
        }
        else
        {
            m_pBBHTarget->SetBBHMode(BBHTarget::eBBHMode_Place);
        }

        unsigned int shaderid = UISimulatorSupport::GetObjectIconFromObject(pObject);
        BBHPriceInfo priceInfo(price, 0, true);
        m_pBBHTarget->SetSellingPig(showpig);
        m_pBBHTarget->SetCurrentPriceAndShaderID(&priceInfo, shaderid);
    }

    return true;
}

bool PCTTarget::PlaceModeCallback(const InteractorModule::Interactor::CallbackData* pData)
{
    const InteractorModule::PlaceManipulator::CallbackData* pPlaceData =
        (const InteractorModule::PlaceManipulator::CallbackData*)pData;

    switch (pData->state)
    {
        case InteractorModule::Interactor::CNS_SESSION_CANCEL:
            UISimulatorSupport::set_interactor_to_null();
            set_dialog_visible(true, false, false);
            SetUIStatusText(NULL);
            UISimulatorSupport::play_sound(kSample_ui_back);
            return true;

        case InteractorModule::Interactor::CNS_OPERATION_STATE_SUCCESS:
        {
            GetHouse()->ComputeAndStoreLotData();

            ObjSelector* pObjSelector = UISimulatorSupport::get_obj_selector(pPlaceData->m_ObjSelectorGUID);
            int price = UISimulatorSupport::get_price(pObjSelector);
            NotifyWantsFearsSystemOfPurchase(pObjSelector);
            bool bRestartPlacement = false;

            if (_globals.Cheats.m_cheatEnableFreeItems)
            {
                m_CanAffordObject = true;
            }
            else
            {
                int newfunds = GetSimulatorFunds() - price;
                SetSimulatorFunds(newfunds);
                if (newfunds < price)
                {
                    bRestartPlacement = false;
                }

                m_CanAffordObject = can_afford_selection();
            }

            UISimulatorSupport::play_sound(kSample_ui_place_object);
            m_FireMarshall.UpdateFireCode();

            if (bRestartPlacement && !m_FireMarshall.AllowPlacement())
            {
                bRestartPlacement = false;
            }

            pPlaceData->m_RestartPlacement = bRestartPlacement;

            if (!bRestartPlacement)
            {
                if (m_pBBHTarget)
                {
                    m_pBBHTarget->SetCurrentPriceAndShaderID(NULL, 0);
                }

                enter_tool_mode(kPCTType_Object, true);
            }

            return true;
        }

        case InteractorModule::Interactor::CNS_SHOW_CATALOG:
            launch_bbs();
            return true;

        case InteractorModule::Interactor::CNS_EXIT_TOOL:
            UISimulatorSupport::play_sound(kSample_ui_back);
            UISimulatorSupport::set_interactor_to_null();
            if (m_BBTButtonID == kBBTButton_ObjectCatalog)
            {
                set_dialog_visible(true, false, false);
            }
            else
            {
                m_BBTButtonID = kBBTButton_ToolMenu;
                m_pTabInfo = BB5TabInfoForTools;
                m_TabCount = EAArrayCount(BB5TabInfoForTools);
                launch_bbs();
            }
            return true;

        case InteractorModule::Interactor::CNS_EVENT_UNDO:
            return on_undo();

        default:
            return false;
    }
}

bool PCTTarget::HutPlaceModeCallback(const InteractorModule::Interactor::CallbackData* pData)
{
    const InteractorModule::HutPlaceManipulator::CallbackData* pPlaceData =
        (const InteractorModule::HutPlaceManipulator::CallbackData*)pData;

    switch (pData->state)
    {
        case InteractorModule::Interactor::CNS_SESSION_CANCEL:
            UISimulatorSupport::set_interactor_to_null();
            set_dialog_visible(true, false, false);
            SetUIStatusText(NULL);
            UISimulatorSupport::play_sound(kSample_ui_back);
            return true;

        case InteractorModule::Interactor::CNS_OPERATION_STATE_SUCCESS:
        {
            GetHouse()->ComputeAndStoreLotData();

            ObjSelector* pObjSelector = UISimulatorSupport::get_obj_selector(pPlaceData->m_ObjSelectorGUID);
            int price = UISimulatorSupport::get_price(pObjSelector);
            NotifyWantsFearsSystemOfPurchase(pObjSelector);
            bool bRestartPlacement = false;

            if (_globals.Cheats.m_cheatEnableFreeItems)
            {
                m_CanAffordObject = true;
            }
            else
            {
                int newfunds = GetSimulatorFunds() - price;
                SetSimulatorFunds(newfunds);
                if (newfunds < price)
                {
                    bRestartPlacement = false;
                }

                m_CanAffordObject = can_afford_selection();
            }

            UISimulatorSupport::play_sound(kSample_ui_place_object);
            m_FireMarshall.UpdateFireCode();

            if (bRestartPlacement && !m_FireMarshall.AllowPlacement())
            {
                bRestartPlacement = false;
            }

            pPlaceData->m_RestartPlacement = bRestartPlacement;

            if (!bRestartPlacement)
            {
                if (m_pBBHTarget)
                {
                    m_pBBHTarget->SetCurrentPriceAndShaderID(NULL, 0);
                }

                enter_tool_mode(kPCTType_Object, true);
            }

            return true;
        }

        case InteractorModule::Interactor::CNS_SHOW_CATALOG:
            launch_bbs();
            return true;

        case InteractorModule::Interactor::CNS_EXIT_TOOL:
            UISimulatorSupport::play_sound(kSample_ui_back);
            UISimulatorSupport::set_interactor_to_null();
            set_dialog_visible(true, false, false);
            return true;

        case InteractorModule::Interactor::CNS_EVENT_UNDO:
            return on_undo();

        default:
            return false;
    }
}

void PCTTarget::NotifyWantsFearsSystemOfPurchase(ObjSelector*) {}

bool PCTTarget::enter_wall_mode(PCTTarget::cCellInfo* pCellInfo, bool bIsPlaceMode)
{
    InteractorModule::WallManipulator::WallManipulatorParams params;
    bool result = false;
    params.iPlayerID = 0;
    params.fnNotificationCallBack =
        (void (*)(InteractorModule::Interactor::CallbackData*))static_WallManipulatorCallback;
    params.uiCallbackUserData = (int)this;
    params.m_pFireMarshall = &m_FireMarshall;

    if (!pCellInfo || pCellInfo->mItemID == kNormalStyle)
    {
        params.m_inFenceMode = false;
        params.m_fenceData.id = kNormalStyle;
        params.m_fenceData.fenceData = UISimulatorSupport::GetFenceDataFromWallStyle(kNormalStyle);
    }
    else
    {
        if (pCellInfo->mPCTType != kPCTType_Wall || !pCellInfo->mpFenceData)
        {
            return false;
        }

        params.m_inFenceMode = true;
        params.m_fenceData.id = pCellInfo->mItemID;
        params.m_fenceData.fenceData = pCellInfo->mpFenceData;
    }

    params.m_segmentsThatCanBeBuilt =
        InteractorModule::WallManipulator::CalculateAvailableItemCount(pCellInfo ? pCellInfo->GetPrice() : 0);

    m_IsPlaceMode = bIsPlaceMode;
    if (bIsPlaceMode)
    {
        params.m_inSellMode = false;
    }
    else
    {
        params.m_inSellMode = true;
    }

    if (m_pBBHTarget)
    {
        if (bIsPlaceMode)
        {
            m_pBBHTarget->SetBBHMode(BBHTarget::eBBHMode_Wall);
        }
        else
        {
            m_pBBHTarget->SetBBHMode(BBHTarget::eBBHMode_Wall_Remove);
        }
    }

    result = InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
    return result;
}

bool PCTTarget::WallManipulatorCallback(const InteractorModule::Interactor::CallbackData* pData)
{
    if (!pData)
    {
        return false;
    }

    switch (pData->state)
    {
        case InteractorModule::Interactor::CNS_SESSION_CANCEL:
            UISimulatorSupport::set_interactor_to_null();
            set_dialog_visible(true, false, false);
            UISimulatorSupport::play_sound(kSample_ui_back);
            SetUIStatusText(NULL);
            return true;

        case InteractorModule::Interactor::CNS_SESSION_SWAP_TOOLS:
            enter_wallpaper_mode(NULL, false);
            SetUIStatusText(NULL);
            return true;

        case InteractorModule::Interactor::CNS_OPERATION_STATE_SUCCESS:
        {
            int value = calc_wall_value(pData).value;
            if (m_IsPlaceMode)
            {
                int newfunds = GetSimulatorFunds() - value;
                SetSimulatorFunds(newfunds);
                UISimulatorSupport::play_sound(kSample_ui_place_wall);
            }
            else
            {
                value = (float)value;
                int newfunds = GetSimulatorFunds() + value;
                SetSimulatorFunds(newfunds);
                UISimulatorSupport::play_sound(kSample_ui_sell_item);
            }

            m_CanAffordObject = can_afford_selection();
            if (m_pBBHTarget)
            {
                m_pBBHTarget->SetCurrentPriceAndShaderID(NULL, 0);
                m_pBBHTarget->SetSellingPig(false);
            }

            SetUIStatusText(NULL);
            return true;
        }

        case InteractorModule::Interactor::CNS_EVENT_AVAILABLE_BUILD_ITEM_COUNT_CHANGED:
        {
            const InteractorModule::WallManipulator::CallbackData* pWallData =
                (const InteractorModule::WallManipulator::CallbackData*)pData;

            BBHPriceInfo priceInfo = calc_wall_value(pWallData);
            if (!m_IsPlaceMode)
            {
                priceInfo.value = (float)priceInfo.value;
            }

            if (m_pBBHTarget)
            {
                m_pBBHTarget->SetCurrentPriceAndShaderID(&priceInfo, m_BuildItemShaderID);
                m_pBBHTarget->SetSellingPig(priceInfo.value != 0);
            }

            SetUIStatusText("WallManipulator: %d segments, $%d\n", pWallData->m_numChangeInNumSegments,
                            priceInfo.value);
            return true;
        }

        case InteractorModule::Interactor::CNS_SHOW_CATALOG:
            m_CurrentTabIndex = 0;
            on_tab_changed();
            UISimulatorSupport::set_interactor_to_null();
            set_dialog_visible(true, m_ResetCatalog, true);
            return true;

        case InteractorModule::Interactor::CNS_EVENT_EYEDROPPER_ACTIVATED:
            if (m_pBBHTarget)
            {
                m_pBBHTarget->SetBBHMode(BBHTarget::eBBHMode_Wall);

                const InteractorModule::WallManipulator::CallbackData* pWallData =
                    (const InteractorModule::WallManipulator::CallbackData*)pData;
                if (pWallData->m_pWallData && pWallData->m_pWallData->fenceData)
                {
                    m_BuildItemPrice = pWallData->m_pWallData->fenceData->cost;
                    m_BuildItemShaderID = pWallData->m_pWallData->fenceData->shaderID;
                }
            }
            return true;

        case InteractorModule::Interactor::CNS_EXIT_TOOL:
            UISimulatorSupport::play_sound(kSample_ui_back);
            UISimulatorSupport::set_interactor_to_null();
            if (m_BBTButtonID == kBBTButton_AddWall)
            {
                set_dialog_visible(true, false, false);
            }
            else
            {
                m_BBTButtonID = kBBTButton_ToolMenu;
                m_BBSSelectionIndex = m_SavedToolIndex;
                m_pTabInfo = BB5TabInfoForTools;
                m_TabCount = EAArrayCount(BB5TabInfoForTools);
                launch_bbs();
            }
            return true;

        case InteractorModule::Interactor::CNS_EVENT_UNDO:
            return on_undo();

        default:
            return false;
    }
}

inline int get_price_from_wall_style(const FenceSet& fenceset, WallStyle wallstyle)
{
    if (wallstyle == kNormalStyle)
    {
        return 1;
    }

    for (FenceData* const* it = fenceset.begin(); it != fenceset.end(); ++it)
    {
        const FenceData* pFenceData = *it;
        if (pFenceData && pFenceData->type == wallstyle)
        {
            return pFenceData->cost;
        }
    }

    return 0;
}

BBHPriceInfo PCTTarget::calc_wall_value(const InteractorModule::Interactor::CallbackData* pData)
{
    BBHPriceInfo retInfo;
    if (!pData)
    {
        return retInfo;
    }

    const InteractorModule::WallManipulator::CallbackData* pWallData =
        (const InteractorModule::WallManipulator::CallbackData*)pData;

    retInfo.toolActive = pWallData->m_IsArmed;

    if (m_IsPlaceMode)
    {
        retInfo.value = EABS(pWallData->m_numChangeInNumSegments * m_BuildItemPrice);
        retInfo.count = EABS(pWallData->m_numChangeInNumSegments);
        retInfo.unitValue = m_BuildItemPrice;
    }
    else
    {
        const eastl::vector<InteractorModule::FenceSellCount, eastl::allocator>& fenceinfolist =
            pWallData->m_returnedFenceSellList;
        const InteractorModule::FenceSellCount* it = fenceinfolist.begin();
        const FenceSet& fenceset = _globals.GetFenceSet();

        for (; it != fenceinfolist.end(); ++it)
        {
            int currprice = get_price_from_wall_style(fenceset, it->fenceStyle);
            retInfo.value += currprice * it->sellCount;
            retInfo.count += it->sellCount;
        }
    }

    return retInfo;
}

bool PCTTarget::enter_hut_mode(PCTTarget::cCellInfo*, bool bIsPlaceMode)
{
    InteractorModule::HutPlaceManipulator::HutPlaceManipulatorParams params;
    params.iPlayerID = 0;
    params.fnNotificationCallBack =
        (void (*)(InteractorModule::Interactor::CallbackData*))static_HutPlaceManipulatorCallback;
    params.uiCallbackUserData = (int)this;
    params.m_pFireMarshall = &m_FireMarshall;

    m_IsPlaceMode = bIsPlaceMode;
    if (m_pBBHTarget)
    {
        m_pBBHTarget->SetBBHMode(BBHTarget::eBBHMode_HutPlace);
    }

    bool result = InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
    return result;
}

bool PCTTarget::enter_wallpaper_mode(PCTTarget::cCellInfo* pCellInfo, bool bIsPlaceMode)
{
    InteractorModule::WallPainter::WallPainterParams params;
    bool result = false;
    params.iPlayerID = 0;
    params.fnNotificationCallBack = (void (*)(InteractorModule::Interactor::CallbackData*))static_WallPainterCallback;
    params.uiCallbackUserData = (int)this;

    if (pCellInfo)
    {
        params.m_paperData.id = pCellInfo->mItemID;
        params.m_paperData.wallTile = pCellInfo->mpWallTile;
    }
    else
    {
        const WallSet paperSet = _globals.GetWallSet();
        params.m_paperData.wallTile = paperSet[0];
        params.m_paperData.id = 0;
    }

    params.m_segmentsThatCanBeBuilt =
        InteractorModule::WallPainter::CalculateAvailableItemCount(pCellInfo ? pCellInfo->GetPrice() : 0);

    m_IsPlaceMode = bIsPlaceMode;
    if (bIsPlaceMode)
    {
        params.m_inRemoveMode = false;
    }
    else
    {
        params.m_inRemoveMode = true;
    }

    if (bIsPlaceMode)
    {
        m_pBBHTarget->SetBBHMode(BBHTarget::eBBHMode_Wallpaper);
    }
    else
    {
        m_pBBHTarget->SetBBHMode(BBHTarget::eBBHMode_Wallpaper_Remove);
    }

    result = InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
    return result;
}

BBHPriceInfo PCTTarget::calc_wallpaper_value(const InteractorModule::Interactor::CallbackData* pData)
{
    BBHPriceInfo retInfo;
    if (!pData)
    {
        return retInfo;
    }

    const InteractorModule::WallPainter::CallbackData* pWallpaperData =
        (const InteractorModule::WallPainter::CallbackData*)pData;

    retInfo.toolActive = pWallpaperData->m_IsArmed;

    if (m_IsPlaceMode)
    {
        retInfo.value = EABS(pWallpaperData->m_numChangeInNumSegments * m_BuildItemPrice);
        retInfo.count = pWallpaperData->m_numChangeInNumSegments;
        retInfo.unitValue = m_BuildItemPrice;
    }
    else
    {
        const WallSet& wallpaperset = _globals.GetWallSet();
        int wallpapersetsize = wallpaperset.size();
        const eastl::vector<InteractorModule::PatternSellCount, eastl::allocator>& soldpaper =
            pWallpaperData->m_returnedSellList;

        for (const InteractorModule::PatternSellCount* it = soldpaper.begin(); it != soldpaper.end(); ++it)
        {
            if (it->pattern >= wallpapersetsize)
            {
                continue;
            }

            const WallTile* pWallpaper = wallpaperset[it->pattern];
            if (pWallpaper)
            {
                retInfo.value += pWallpaper->cost * it->sellCount;
                retInfo.count += it->sellCount;
            }
        }
    }

    return retInfo;
}

bool PCTTarget::WallPainterCallback(const InteractorModule::Interactor::CallbackData* pData)
{
    if (!pData)
    {
        return false;
    }

    switch (pData->state)
    {
        case InteractorModule::Interactor::CNS_SESSION_CANCEL:
            UISimulatorSupport::set_interactor_to_null();
            set_dialog_visible(true, false, false);
            UISimulatorSupport::play_sound(kSample_ui_back);
            SetUIStatusText(NULL);
            return true;

        case InteractorModule::Interactor::CNS_OPERATION_STATE_SUCCESS:
        {
            BBHPriceInfo priceInfo = calc_wallpaper_value(pData);
            if (!m_IsPlaceMode)
            {
                priceInfo.value = (float)priceInfo.value;
            }

            if (priceInfo.value != 0)
            {
                int newfunds = GetSimulatorFunds();
                unsigned int soundid;
                if (m_IsPlaceMode)
                {
                    soundid = kSample_ui_place_wallpaper;
                    newfunds -= priceInfo.value;
                }
                else
                {
                    soundid = kSample_ui_sell_item;
                    newfunds += priceInfo.value;
                }

                SetSimulatorFunds(newfunds);
                UISimulatorSupport::play_sound(soundid);
            }

            m_CanAffordObject = can_afford_selection();
            if (m_pBBHTarget)
            {
                m_pBBHTarget->SetCurrentPriceAndShaderID(NULL, 0);
                m_pBBHTarget->SetSellingPig(false);
            }

            SetUIStatusText(NULL);
            return true;
        }

        case InteractorModule::Interactor::CNS_SESSION_SWAP_TOOLS:
            enter_floor_mode(NULL, false);
            SetUIStatusText(NULL);
            return true;

        case InteractorModule::Interactor::CNS_EVENT_AVAILABLE_BUILD_ITEM_COUNT_CHANGED:
        {
            BBHPriceInfo priceInfo = calc_wallpaper_value(pData);
            if (!m_IsPlaceMode)
            {
                priceInfo.value = (float)priceInfo.value;
            }

            if (m_pBBHTarget)
            {
                m_pBBHTarget->SetCurrentPriceAndShaderID(&priceInfo, m_BuildItemShaderID);
                m_pBBHTarget->SetSellingPig(priceInfo.value != 0);
            }

            return true;
        }

        case InteractorModule::Interactor::CNS_SHOW_CATALOG:
            launch_bbs();
            return true;

        case InteractorModule::Interactor::CNS_EVENT_EYEDROPPER_ACTIVATED:
            if (m_pBBHTarget)
            {
                m_pBBHTarget->SetBBHMode(BBHTarget::eBBHMode_Wallpaper);

                const InteractorModule::WallPainter::CallbackData* pWallData =
                    (const InteractorModule::WallPainter::CallbackData*)pData;
                if (pWallData->m_pWallPaperData && pWallData->m_pWallPaperData->wallTile)
                {
                    m_BuildItemPrice = pWallData->m_pWallPaperData->wallTile->cost;
                    m_BuildItemShaderID = pWallData->m_pWallPaperData->wallTile->shaderID;
                }

                m_IsPlaceMode = true;
            }
            return true;

        case InteractorModule::Interactor::CNS_EXIT_TOOL:
            UISimulatorSupport::play_sound(kSample_ui_back);
            UISimulatorSupport::set_interactor_to_null();
            if (m_BBTButtonID == kBBTButton_AddWallpaper)
            {
                set_dialog_visible(true, false, false);
            }
            else
            {
                m_BBTButtonID = kBBTButton_ToolMenu;
                m_BBSSelectionIndex = m_SavedToolIndex;
                m_pTabInfo = BB5TabInfoForTools;
                m_TabCount = EAArrayCount(BB5TabInfoForTools);
                launch_bbs();
            }
            return true;

        case InteractorModule::Interactor::CNS_EVENT_UNDO:
            return on_undo();

        default:
            return false;
    }
}

bool PCTTarget::enter_floor_mode(PCTTarget::cCellInfo* pCellInfo, bool bIsPlaceMode)
{
    InteractorModule::FloorPainter::FloorPainterParams params;
    bool result = false;
    params.iPlayerID = 0;
    params.fnNotificationCallBack = (void (*)(InteractorModule::Interactor::CallbackData*))static_FloorPainterCallback;
    params.uiCallbackUserData = (int)this;
    params.pInvStockChanges = NULL;
    params.bIsPlaceMode = bIsPlaceMode;

    if (pCellInfo)
    {
        params.floorData.id = pCellInfo->mItemID;
        params.floorData.floorTile = pCellInfo->mpFloorTile;
    }
    else
    {
        const FloorSet floorSet = _globals.GetFloorSet();
        params.floorData.floorTile = floorSet[0];
        params.floorData.id = 0;
    }

    params.tileCount =
        InteractorModule::FloorPainter::CalculateAvailableItemCount(pCellInfo ? pCellInfo->GetPrice() : 0);

    m_IsPlaceMode = bIsPlaceMode;
    if (bIsPlaceMode)
    {
        m_pBBHTarget->SetBBHMode(BBHTarget::eBBHMode_Floor);
    }
    else
    {
        m_pBBHTarget->SetBBHMode(BBHTarget::eBBHMode_Floor_Remove);
    }

    result = InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
    return result;
}

bool PCTTarget::FloorPainterCallback(const InteractorModule::Interactor::CallbackData* pData)
{
    if (!pData)
    {
        return false;
    }

    switch (pData->state)
    {
        case InteractorModule::Interactor::CNS_SESSION_CANCEL:
            UISimulatorSupport::set_interactor_to_null();
            set_dialog_visible(true, false, false);
            SetUIStatusText(NULL);
            UISimulatorSupport::play_sound(kSample_ui_back);
            return true;

        case InteractorModule::Interactor::CNS_SESSION_SWAP_TOOLS:
            SetUIStatusText(NULL);
            enter_wall_mode(NULL, false);
            return true;

        case InteractorModule::Interactor::CNS_OPERATION_STATE_SUCCESS:
        {
            BBHPriceInfo priceInfo = calc_floor_tile_value(pData);
            if (priceInfo.value == 0)
            {
                return true;
            }

            if (((const InteractorModule::FloorPainter::CallbackData*)pData)->m_IsRemoveMode)
            {
                priceInfo.value = -priceInfo.value;
                UISimulatorSupport::play_sound(kSample_ui_sell_item);
            }
            else
            {
                UISimulatorSupport::play_sound(kSample_ui_place_floor);
            }

            int newfunds = GetSimulatorFunds() - priceInfo.value;
            SetSimulatorFunds(newfunds);
            m_CanAffordObject = can_afford_selection();

            if (m_pBBHTarget)
            {
                m_pBBHTarget->SetCurrentPriceAndShaderID(NULL, 0);
            }

            return true;
        }

        case InteractorModule::Interactor::CNS_EVENT_AVAILABLE_BUILD_ITEM_COUNT_CHANGED:
        {
            BBHPriceInfo priceInfo = calc_floor_tile_value(pData);
            if (m_pBBHTarget)
            {
                m_pBBHTarget->SetCurrentPriceAndShaderID(&priceInfo, m_BuildItemShaderID);
                m_pBBHTarget->SetSellingPig(priceInfo.value != 0);
            }

            return true;
        }

        case InteractorModule::Interactor::CNS_SHOW_CATALOG:
            launch_bbs();
            return true;

        case InteractorModule::Interactor::CNS_EVENT_EYEDROPPER_ACTIVATED:
            if (m_pBBHTarget)
            {
                m_pBBHTarget->SetBBHMode(BBHTarget::eBBHMode_Floor);

                const InteractorModule::FloorPainter::CallbackData* pFloorCallbackData =
                    (const InteractorModule::FloorPainter::CallbackData*)pData;
                if (pFloorCallbackData->m_pFloorData && pFloorCallbackData->m_pFloorData->floorTile)
                {
                    m_BuildItemPrice = pFloorCallbackData->m_pFloorData->floorTile->cost;
                    m_BuildItemShaderID = pFloorCallbackData->m_pFloorData->floorTile->shaderID;
                }
            }
            return true;

        case InteractorModule::Interactor::CNS_EXIT_TOOL:
            UISimulatorSupport::play_sound(kSample_ui_back);
            UISimulatorSupport::set_interactor_to_null();
            if (m_BBTButtonID == kBBTButton_AddFloor)
            {
                set_dialog_visible(true, false, false);
            }
            else
            {
                m_BBTButtonID = kBBTButton_ToolMenu;
                m_BBSSelectionIndex = m_SavedToolIndex;
                m_pTabInfo = BB5TabInfoForTools;
                m_TabCount = EAArrayCount(BB5TabInfoForTools);
                launch_bbs();
            }
            return true;

        case InteractorModule::Interactor::CNS_EVENT_UNDO:
            return on_undo();

        default:
            return false;
    }
}

BBHPriceInfo PCTTarget::calc_floor_tile_value(const InteractorModule::Interactor::CallbackData* pData)
{
    BBHPriceInfo retInfo;
    if (!pData)
    {
        return retInfo;
    }

    const InteractorModule::FloorPainter::CallbackData* pFloorData =
        (const InteractorModule::FloorPainter::CallbackData*)pData;

    retInfo.toolActive = pFloorData->m_IsArmed;

    if (pFloorData->m_IsRemoveMode && pFloorData->m_pInvStockList && !pFloorData->m_pInvStockList->empty())
    {
        int result = 0;
        const FloorSet& floorset = _globals.GetFloorSet();
        int floorsetsize = floorset.size();

        for (const InteractorModule::InvStock* it = pFloorData->m_pInvStockList->begin();
             it != pFloorData->m_pInvStockList->end(); ++it)
        {
            if (it->guid >= floorsetsize)
            {
                continue;
            }

            const FloorTile* pFloorTile = floorset[it->guid];
            if (pFloorTile && pFloorTile->shaderID != m_GrassShaderID)
            {
                result += pFloorTile->cost * it->count;
                retInfo.count += it->count;
            }
        }

        retInfo.value = (float)result;
    }
    else
    {
        retInfo.value = pFloorData->m_TileCount * m_BuildItemPrice;
        retInfo.count = pFloorData->m_TileCount;
        retInfo.unitValue = m_BuildItemPrice;
    }

    return retInfo;
}

void PCTTarget::ZeroInputCallback() { m_bUIDialogExecuting = false; }

void PCTTarget::DialogClosedCallback() { m_bUIDialogExecuting = false; }

ePCTInteractorState PCTTarget::get_interactor_state() const
{
    ePCTInteractorState result = kPCTIS_Other;
    InteractorModule::InteractorManager* pIM = InteractorModule::InteractorManager::GetSingleton();
    InteractorModule::InteractorType t = pIM->GetPlayerInteractorType(0);

    switch (t)
    {
        case InteractorModule::WALL_MANIPULATOR:
        {
            InteractorModule::WallManipulator* pWallManipulator =
                (InteractorModule::WallManipulator*)pIM->GetPlayerInteractor(0, InteractorModule::INVALID_TYPE);
            if (!pWallManipulator)
            {
                return kPCTIS_Other;
            }

            result = kPCTIS_WallIdle;
            if (pWallManipulator->IsAnchored() || pWallManipulator->IsRoomPreview())
            {
                result = kPCTIS_WallAnchored;
            }
            break;
        }

        case InteractorModule::WALL_PAINTER:
        {
            InteractorModule::WallPainter* pWallPainter =
                (InteractorModule::WallPainter*)pIM->GetPlayerInteractor(0, InteractorModule::INVALID_TYPE);
            if (!pWallPainter)
            {
                return kPCTIS_Other;
            }

            result = kPCTIS_PaperIdle;
            if (pWallPainter->IsAnchored() || pWallPainter->IsRoomPreview())
            {
                result = kPCTIS_PaperAnchored;
            }
            break;
        }

        case InteractorModule::FLOOR_PAINTER:
        {
            InteractorModule::FloorPainter* pFloorPainter =
                (InteractorModule::FloorPainter*)pIM->GetPlayerInteractor(0, InteractorModule::INVALID_TYPE);
            if (!pFloorPainter)
            {
                return kPCTIS_Other;
            }

            result = kPCTIS_FloorIdle;
            if (pFloorPainter->IsInAnchorState() || pFloorPainter->IsInFillState())
            {
                result = kPCTIS_FloorAnchored;
            }
            break;
        }

        case InteractorModule::GRAB_MANIPULATOR:
        case InteractorModule::PLACE_MANIPULATOR:
        {
            InteractorModule::ObjectManipulator* pObjectManipulator =
                (InteractorModule::ObjectManipulator*)pIM->GetPlayerInteractor(0, InteractorModule::INVALID_TYPE);
            if (!pObjectManipulator)
            {
                return kPCTIS_Other;
            }

            result = kPCTIS_ObjectIdle;
            if (pObjectManipulator->GetPlacementObject().GetObjectInHand())
            {
                result = kPCTIS_ObjectInHand;
            }
            break;
        }

        case InteractorModule::INVALID_TYPE:
        case InteractorModule::SOCIALMODE_INTERACTOR:
        default:
            break;
    }

    return result;
}

bool PCTTarget::onToolMenuItemSelected(int buttonID)
{
    bool result = false;
    m_pTabInfo = NULL;
    m_TabCount = 0;
    m_SavedToolIndex = m_BBSSelectionIndex;

    switch (buttonID)
    {
        case kBBTButton_ObjectCatalog:
            m_BBSSelectionIndex = m_SavedObjectTabIndex;
            m_TabCount = EAArrayCount(BB5TabInfoForObjects);
            m_pTabInfo = BB5TabInfoForObjects;
            result = launch_bbs();
            break;

        case kBBTButton_ObjectGrab:
            m_TabCount = EAArrayCount(BB5TabInfoForObjects);
            m_pTabInfo = BB5TabInfoForObjects;
            result = enter_tool_mode(kPCTType_Object, false);
            break;

        case kBBTButton_Huts:
            m_BBSSelectionIndex = 0;
            m_TabCount = EAArrayCount(BB5TabInfoForHutObjects);
            m_pTabInfo = BB5TabInfoForHutObjects;
            m_CurrentTabIndex = 0;
            on_tab_changed();
            UISimulatorSupport::set_interactor_to_null();
            set_dialog_visible(true, m_ResetCatalog, true);
            result = true;
            break;

        case kBBTButton_AddWall:
            m_BBSSelectionIndex = 0;
            m_TabCount = EAArrayCount(BB5TabInfoForWalls);
            m_pTabInfo = BB5TabInfoForWalls;
            m_CurrentTabIndex = 0;
            on_tab_changed();
            UISimulatorSupport::set_interactor_to_null();
            set_dialog_visible(true, m_ResetCatalog, true);
            result = true;
            break;

        case kBBTButton_DeleteWall:
            result = enter_tool_mode(kPCTType_Wall, false);
            break;

        case kBBTButton_AddWallpaper:
            m_BBSSelectionIndex = m_SavedPaperTabIndex;
            m_TabCount = EAArrayCount(BB5TabInfoForWallpaper);
            m_pTabInfo = BB5TabInfoForWallpaper;
            result = launch_bbs();
            break;

        case kBBTButton_DeleteWallpaper:
            result = enter_tool_mode(kPCTType_Wallpaper, false);
            break;

        case kBBTButton_AddFloor:
            m_BBSSelectionIndex = m_SavedFloorTabIndex;
            m_TabCount = EAArrayCount(BB5TabInfoForFloors);
            m_pTabInfo = BB5TabInfoForFloors;
            result = launch_bbs();
            break;

        case kBBTButton_DeleteFloor:
            result = enter_tool_mode(kPCTType_Floor, false);
            break;

        default:
            break;
    }

    if (!result)
    {
        UISimulatorSupport::play_sound(kSample_ui_error);
    }

    return result;
}

bool PCTTarget::exit_build_buy()
{
    UISimulatorSupport::ClearActionMenu();
    m_IsCancelled = true;
    UISimulatorSupport::set_interactor_to_null();
    m_pBBHTarget->HideBuildBuyHUD();

    if (m_IsVisible)
    {
        set_dialog_visible(false, false, false);
    }
    else
    {
        StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU);
    }

    return true;
}

bool PCTTarget::on_undo()
{
    m_FireMarshall.UpdateFireCode();

    if (GetHouse())
    {
        GetHouse()->ComputeAndStoreLotData();
    }
    if (m_pBBHTarget)
    {
        m_pBBHTarget->UpdateBuildBuyHUD();
    }

    return true;
}

bool PCTTarget::launch_bbs()
{
    UISimulatorSupport::ClearActionMenu();
    m_pBBHTarget->HideBuildBuyHUD();
    CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "BBS");
    m_BBSControllerFilterID = UIObjectBase::pushAptButtonFilterALL("BBS");
    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_BuildBuySections);
    return true;
}

static const PCTTarget::PCTTabInfo* find_tab_info(int type, const PCTTarget::PCTTabInfo* pInfo, size_t count)
{
    for (size_t index = 0; index < count; index++, pInfo++)
    {
        if (pInfo && pInfo->mBuildModeType == type)
        {
            return pInfo;
        }
    }

    return NULL;
}

static unsigned int get_title_icon(int type)
{
    unsigned int titleiconid = kShader_main_buildbuy_hi;
    switch (type)
    {
        case kBBTButton_ObjectCatalog:
        case kBBTButton_AddWallpaper:
        case kBBTButton_AddFloor:
        case kBBTButton_Huts:
        {
            const PCTTarget::PCTTabInfo* pTempInfo =
                find_tab_info(type, BB5TabInfoForTools, EAArrayCount(BB5TabInfoForTools));
            if (pTempInfo)
            {
                titleiconid = pTempInfo->mIconID;
            }
            break;
        }
    }

    return titleiconid;
}

bool PCTTarget::install_bbs_icons(const PCTTarget::PCTTabInfo* pTabInfo, int count)
{
    if (!pTabInfo || count <= 0)
    {
        return false;
    }

    unsigned int titleiconid = get_title_icon(m_BBTButtonID);
    Install2DObject("BBS_titleIcn", titleiconid, 0);

    for (int index = 0; index < count; index++)
    {
        const PCTTabInfo* pInfo = &pTabInfo[index];
        if (pInfo && pInfo->mShaderName)
        {
            Install2DObject(pInfo->mShaderName, pInfo->mIconID, 0);
        }
    }

    return true;
}

const PCTTarget::PCTTabInfo* PCTTarget::get_tab_info(unsigned int index) const
{
    if (m_pTabInfo && index < m_TabCount)
    {
        return &m_pTabInfo[index];
    }

    return NULL;
}

const PCTTarget::PCTTabInfo* PCTTarget::get_current_tab_info() const
{
    if (m_pTabInfo && m_CurrentTabIndex < m_TabCount)
    {
        return &m_pTabInfo[m_CurrentTabIndex];
    }

    return NULL;
}

bool PCTTarget::FlashScreenReady()
{
    UIScreenManager* pUISM = _globals.m_pUIScreenManager;
    if (pUISM->IsScreenManaged(UIScreenID_InventoryScreen))
    {
        return false;
    }
    if (pUISM->IsScreenManaged(UIScreenID_BuildBuyHUD))
    {
        return false;
    }
    return true;
}

#ifndef TARGET_GAME_SIMULATOR_QDATA_OBJDEFINITION_ENUMS_H
#define TARGET_GAME_SIMULATOR_QDATA_OBJDEFINITION_ENUMS_H

enum EObjeLightOnOff
{
    OFF = 0,
    ON = 1
};

enum ObjectType
{
    kObjTypeUnknown = 0,
    kObjTypeFood = 1,
    kObjTypePerson = 2,
    kObjTypeContainer = 3,
    kObjTypeFurniture = 4,
    kObjTypeStructure = 5,
    kObjTypeAnimal = 6,
    kObjTypeSimType = 7,
    kObjTypePortal = 8,
    kObjTypeMouseType = 9,
    kObjTypeUserAvatar = 10,
    kObjTypeInternal = 11,
    kObjTypeVehicle = 12,
    kObjTypeGnome = 13,
    kObjTypeRoofs = 14,
    kObjTypeTransition = 15,
    kObjTypePlacement = 16,
    kObjTypeHutObject = 17,
    kObjTypeUnused34 = 34
};

enum ObjectGroup
{
    kObjGroupFoodProcessor = 1,
    kObjGroupBlender = 2,
    kObjGroupDishwasher = 3,
    kObjGroupFridge = 4,
    kObjGroupStove = 5,
    kObjGroupFood = 6,
    kObjGroupIngredientSource = 7,
    kObjGroupFoodEffect = 8,
    kObjGroupPainting = 9,
    kObjGroupSingleBed = 10,
    kObjGroupDoubleBed = 11,
    kObjGroupBookshelf = 12,
    kObjGroupAlarmClock = 13,
    kObjGroupFireAlarm = 14,
    kObjGroupBurglarAlarm = 15,
    kObjGroupComputer = 16,
    kObjGroupChessSet = 17,
    kObjGroupGenieLamp = 18,
    kObjGroupToilet = 19,
    kObjGroupBathtub = 20,
    kObjGroupFountain = 21,
    kObjGroupHotTub = 22,
    kObjGroupSink = 23,
    kObjGroupChair = 24,
    kObjGroupSofa = 25,
    kObjGroupArcadeGame = 26,
    kObjGroupTrash = 27,
    kObjGroupRug = 28,
    kObjGroupCar = 29,
    kObjGroupWindow = 30,
    kObjGroupDoor = 31,
    kObjGroupTrampoline = 32,
    kObjGroupMassageTable = 33,
    kObjGroupBubbleBlower = 34,
    kObjGroupFireExtinguisher = 35,
    kObjGroupMetalDetector = 36,
    kObjGroupVacuumCleaner = 37,
    kObjGroupCounter = 38,
    kObjGroupTable = 39,
    kObjGroupBoombox = 40,
    kObjGroupStereo = 41,
    kObjGroupDJBooth = 42,
    kObjGroupFire = 43,
    kObjGroupPerson = 44,
    kObjGroupTelevision = 45,
    kObjGroupSculpture = 46,
    kObjGroupPunchingBag = 47,
    kObjGroupSkillObject = 48,
    kObjGroupEspressoMachine = 49,
    kObjGroupFruitPunchBarrel = 50,
    kObjGroupBar = 51,
    kObjGroupVendingMachine = 52,
    kObjGroupDresser = 53,
    kObjGroupUnknown54 = 54,
    kObjGroupShower = 55,
    kObjGroupPhone = 56,
    kObjGroupDecorativePlant = 57,
    kObjGroupLighting = 58,
    kObjGroupMailbox = 59,
    kObjGroupTrashcan = 60,
    kObjGroupFireplace = 61,
    kObjGroupSniffGame = 62,
    kObjGroupPetFoodDish = 63,
    kObjGroupPetBed = 64
};

enum BuildModeType
{
    kBuildModeTypeNone = 0,
    kBuildModeTypeDoor = 1,
    kBuildModeTypeWindow = 2,
    kBuildModeTypeUnknown4 = 4,
    kBuildModeTypeFireplace = 5,
    kBuildModeTypePlazaShop = 8,
    kBuildModeTypeDecor = 9,
    kBuildModeTypeHut = 10,
    kBuildModeTypeHutPart = 11
};

enum ObjFunctionFlag
{
    kObjFunctionFlagSeating = 1 << 0,
    kObjFunctionFlagSurfaces = 1 << 1,
    kObjFunctionFlagAppliances = 1 << 2,
    kObjFunctionFlagElectronics = 1 << 3,
    kObjFunctionFlagPlumbing = 1 << 4,
    kObjFunctionFlagMisc = 1 << 6,
    kObjFunctionFlagBeds = 1 << 7,
    kObjFunctionFlagSkill = 1 << 8,
    kObjFunctionFlagPetSupplies = 1 << 9
};

enum DecorFunctionFlag
{
    kDecorFunctionFlagLighting = 1 << 0,
    kDecorFunctionFlagLightingOutdoor = 1 << 1,
    kDecorFunctionFlagPlants = 1 << 2,
    kDecorFunctionFlagLandscaping = 1 << 3,
    kDecorFunctionFlagDecorative = 1 << 4,
    kDecorFunctionFlagDecorativeOutdoor = 1 << 5
};

enum PlazaShopFunctionFlag
{
    kPlazaShopFunctionFlagBakery = 1 << 0,
    kPlazaShopFunctionFlagToystore = 1 << 1,
    kPlazaShopFunctionFlagEmporium = 1 << 2,
    kPlazaShopFunctionFlagSmoothie = 1 << 3,
    kPlazaShopFunctionFlagIceCream = 1 << 4,
    kPlazaShopFunctionFlagCoffee = 1 << 5
};

static const int kPlazaShopFunctionMask = kPlazaShopFunctionFlagBakery | kPlazaShopFunctionFlagToystore |
                                          kPlazaShopFunctionFlagEmporium | kPlazaShopFunctionFlagSmoothie |
                                          kPlazaShopFunctionFlagIceCream | kPlazaShopFunctionFlagCoffee;

enum ObjGUID
{
    kGUID_animal_flies_controller = 0x50907E06,
    kGUID_art_archaeo_king = 0x4CCD5EF0,
    kGUID_art_archaeo_prince = 0xE1BE7D8B,
    kGUID_art_archaeo_princess = 0x9515ADA2,
    kGUID_art_archaeo_queen = 0x2507094B,
    kGUID_controller_job = 0x95AA89BA,
    kGUID_controller_party = 0x1CD89442,
    kGUID_cursor_tile = 0x00000437,
    kGUID_cursor_wall = 0x00000439,
    kGUID_destination_gohereandshow = 0x000007C4,
    kGUID_efx_fire = 0x24C95F99,
    kGUID_event_messenger = 0x3FD182D0,
    kGUID_game_event_handler = 0xBF1C5EFC,
    kGUID_generator_scenario_sp = 0x6660026F,
    kGUID_generator_visit = 0xE25246D2,
    kGUID_hut_placement_01 = 0x82C66B05,
    kGUID_hut_placement_02 = 0x40BF09D2,
    kGUID_hut_placement_03 = 0x6CFC9438,
    kGUID_hut_placement_04 = 0xB19F39AE,
    kGUID_hut_placement_05 = 0x995A253F,
    kGUID_hut_placement_06 = 0x1724AC2F,
    kGUID_hut_placement_07 = 0x87CD7BAE,
    kGUID_hut_placement_08 = 0xB6CF33C2,
    kGUID_hut_placement_09 = 0x320FF04B,
    kGUID_hut_placement_10 = 0x29D0EE61,
    kGUID_hut_placement_11 = 0x0B377427,
    kGUID_hut_placement_12 = 0x49130959,
    kGUID_hut_placement_13 = 0xCB47BBDD,
    kGUID_hut_placement_14 = 0x4F01B7AA,
    kGUID_hut_placement_15 = 0x425179D0,
    kGUID_hut_placement_16 = 0xFA0ABFE9,
    kGUID_hut_placement_17 = 0x787D1006,
    kGUID_hut_placement_18 = 0x03910C0B,
    kGUID_hut_placement_19 = 0x3E0B455E,
    kGUID_hut_placement_20 = 0x5DCFF04B,
    kGUID_hut_placement_21 = 0x810BF4B8,
    kGUID_hut_placement_22 = 0x364A4713,
    kGUID_hut_placement_23 = 0xEE1FA095,
    kGUID_hut_placement_24 = 0xD475C34A,
    kGUID_mailbox = 0xCED26913,
    kGUID_newspaper = 0x40E65EA3,
    kGUID_npc_controller = 0x70F69082,
    kGUID_object_instance_manager = 0x6ACAF6AD,
    kGUID_placeholder = 0xB54AF253,
    kGUID_portal_basic = 0x0000F85F,
    kGUID_portal_green_arrow = 0x50323DB5,
    kGUID_portal_hitchingpost_canoe_aged = 0x1FFD5E86,
    kGUID_portal_hitchingpost_catamaran = 0x3C387FB2,
    kGUID_portal_hitchingpost_raft = 0x328C1154,
    kGUID_portal_pedestrian = 0x81E6BEF9,
    kGUID_portal_ropebridge = 0xECF8703A,
    kGUID_puppy_kitten_basket = 0x152C7A14,
    kGUID_roadblock = 0xBF6CB56A,
    kGUID_scenery_outerlot_01 = 0x0BC25FAF,
    kGUID_scenery_outerlot_02 = 0x711CB03C,
    kGUID_scenery_outerlot_03 = 0x6E3EC49D,
    kGUID_scenery_outerlot_04 = 0x63E93FBA,
    kGUID_scenery_outerlot_05 = 0xD688B524,
    kGUID_scenery_outerlot_06 = 0x82EA227B,
    kGUID_scenery_outerlot_07 = 0x38D059BF,
    kGUID_scenery_outerlot_08 = 0xEDA366C9,
    kGUID_scenery_outerlot_09 = 0xB906B10C,
    kGUID_scenery_outerlot_10 = 0xAAB6C6A0,
    kGUID_scenery_outerlot_11 = 0x37EDD197,
    kGUID_scenery_outerlot_12 = 0x6CB11C3C,
    kGUID_scenery_outerlot_13 = 0x4DE114EE,
    kGUID_scenery_outerlot_14 = 0x98301C41,
    kGUID_scenery_outerlot_15 = 0xC4BE2870,
    kGUID_scenery_outerlot_16 = 0x3A6A0428,
    kGUID_sniff_game_seeder_original = 0x3DBF6753,
    kGUID_stereo_speakers_music_controller = 0x4A0C562F,
    kGUID_template_person = 0x7FD96B54,
    kGUID_transition_triggerplate = 0xA09E02A9,
    kGUID_trashcan_outdoor_bottomless = 0x13470F00,
    kGUID_wall_placement_01 = 0xC1994D6D,
    kGUID_wall_placement_02 = 0x9D57F81A,
    kGUID_wall_placement_03 = 0xE751B5DC,
    kGUID_wall_placement_04 = 0x09D519C1,
    kGUID_wall_placement_05 = 0x47036736,
    kGUID_wall_placement_06 = 0x6C0345B1,
    kGUID_wall_placement_07 = 0x43C9BC27,
    kGUID_wall_placement_08 = 0x1B455C89,
    kGUID_wall_placement_09 = 0x3EFD0D62,
    kGUID_wall_placement_10 = 0x51CB048E,
    kGUID_wall_placement_11 = 0x0D5124DC,
    kGUID_wall_placement_12 = 0x7CA0AE71,
    kGUID_wall_placement_13 = 0xB1EC38C3,
    kGUID_wall_placement_14 = 0xDFA4C3F1,
    kGUID_wall_placement_15 = 0xC9A3D668,
    kGUID_wants_check_trees = 0x9E12BF3C,
    kGUID_Unknown0D4BA4C8 = 0x0D4BA4C8,
    kGUID_zz_move_a__tron = 0x61B89983
};

enum ObjDefMiscFlag
{
    kObjDefMiscFlagZeroExtentOverride1 = 1 << 1,
    kObjDefMiscFlagZeroExtentOverride2 = 1 << 2,
    kObjDefMiscFlagSkipInObjectCount = 1 << 4
};

static const int kObjDefMiscFlagZeroExtentOverrideMask =
    kObjDefMiscFlagZeroExtentOverride1 | kObjDefMiscFlagZeroExtentOverride2;

#endif

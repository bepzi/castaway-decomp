#ifndef TARGET_GAME_SIMULATOR_OBJECTDATA_RESOURCEIDS_H
#define TARGET_GAME_SIMULATOR_OBJECTDATA_RESOURCEIDS_H

enum TreeIDRange
{
    kPrimitiveBaseID = 0,
    kGlobalBaseID = 0x100,
    kGlobalMaxID = 0xFFF,
    kPrivateBaseID = 0x1000,
    kPrivateMaxID = 0x1FFF,
    kSemiGlobalBaseID = 0x2000,
    kSemiGlobalMaxID = 0x2328
};

enum ResourceID
{
    kMotiveConstantsID = 1,
    kAutonomyConstantsID = 2,
    kRoomScoreConstantsID = 3,
    kNeighborhoodConstantsID = 4,

    kLegacyGlobalAnimTableID = 128,
    kAnimTableBaseID = 129,
    kLegacyPersonAnimTableID = 130,
    kStdBaselineAnimTableID = 150,
    kStdMaleAnimTableID = 152,
    kStdFemaleAnimTableID = 153,
    kMiscAnimTableBaseID = 156,
    kStdChimpAnimTableID = 164,
    kStdBoarAnimTableID = 165,

    kSemiAttributeLabelsID = 256,

    kDialogStringsID = 301,
    kSuitNamesID = 304,
    kMessageStringsID = 305,
    kSocialsRelationshipThresholdsID = 306,
    kGoalTuningValuesID = 316,

    kCameraDummyNamesID = 401,
    kCameraAnimTableID = 402,

    kAdultAdWeightCurvesID = 501,
    kAdultMoodWeightCurvesID = 502,
    kCatAdWeightCurvesID = 503,
    kCatMoodWeightCurvesID = 504,
    kDogAdWeightCurvesID = 505,
    kDogMoodWeightCurvesID = 506,
    kChimpAdWeightCurvesID = 507,
    kChimpMoodWeightCurvesID = 508,

    kTransitionSourceLotID = kSemiGlobalBaseID,
    kTransitionDestinationLotID,
    kTransitionTimeCostID,
    kTransitionHygieneCostID,
    kTransitionEnergyCostID,
    kTransitionBodySkillGainID,
    kTransitionEnergyRequirementID,
    kTransitionBodySkillRequirementID,
    kTransitionMinBodyForDiscountID,
    kTransitionEnergyCostDiscountID,
    kTransitionEnergyRequirementDiscountID,
    kTransitionDefaultLockedStateID
};

enum TreeClass
{
    kTreeClassPrimitive = 0,
    kTreeClassGlobal = 1,
    kTreeClassPrivate = 2,
    kTreeClassSemiGlobal = 3
};

#endif

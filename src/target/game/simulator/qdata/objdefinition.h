#ifndef TARGET_GAME_SIMULATOR_QDATA_OBJDEFINITION_H
#define TARGET_GAME_SIMULATOR_QDATA_OBJDEFINITION_H

#include "target/game/simulator/qdata/objdefinition_enums.h"

struct ResData;

struct ObjAnimDef
{
    unsigned int GetModelID() const { return modelID; }
    void SetModelID(unsigned int id) { modelID = id; }
    unsigned int GetEffectAttachmentId() const { return effectAttachmentId; }
    unsigned int GetAnimationID() const { return animationID; }
    void SetAnimationID(unsigned int id) { animationID = id; }
    unsigned int GetSearchShaderID() const { return searchShdID; }
    void SetSearchShaderID(unsigned int id) { searchShdID = id; }
    unsigned int GetShaderID() const { return shaderID; }
    void SetShaderID(unsigned int id) { shaderID = id; }
    EObjeLightOnOff GetLight() const { return light; }
    void SetLight(EObjeLightOnOff l) { light = l; }
    int GetGraphic() const { return graphic; }

    unsigned int modelID;
    unsigned int effectAttachmentId;
    unsigned int animationID;
    unsigned int searchShdID;
    unsigned int shaderID;
    EObjeLightOnOff light;
    int graphic;
    int pAnimRef_unused;
};

struct ObjDefinition
{
    bool IsSingleTile() const { return masterID == 0; }
    bool IsMasterObject() const
    {
        bool result = false;
        if (!IsSingleTile() && subIndex == -1)
        {
            result = true;
        }
        return result;
    }
    void GetMultiTileOffsets(int* x, int* y) const;
    static signed short GetSubIndex(int x, int y);

    int version;
    signed short initialStackSize;
    signed short baseGraphic;
    signed short numGraphics;
    signed short objectGroup;
    signed short aspirationThreshhold;
    signed short treeTableID;
    signed short interactionGroup;
    signed short type;
    signed short masterID;
    signed short subIndex;
    signed short isCarryable;
    signed short animTableID;
    int guid;
    signed short disabled;
    signed short portalTreeID_unused;
    signed short price;
    signed short bodyStringsID;
    signed short slotsID;
    signed short objectStyle;
    signed short usesFnTable;
    signed short unused;
    signed short prepTreeID_unused;
    signed short armorIndex;
    signed short surfaceTreeID_unused;
    signed short disposeTreeID_unused;
    signed short objectHeight;
    signed short multiTileLeadObject;
    signed short washDishTreeID_unused;
    signed short petOrientation;
    signed short scratchMotive;
    signed short chewMotive;
    signed short salePrice;
    signed short initialDepreciation;
    signed short dailyDepreciation;
    signed short selfDepreciating;
    signed short depreciationLimit;
    signed short roomFlags;
    signed short functionFlags;
    signed short catalogID;
    signed short globalSimulationObject;
    signed short initTreeID_unused;
    signed short placementTreeID_unused;
    signed short userPickupTreeID_unused;
    signed short wallStyle;
    signed short loadTreeID_unused;
    signed short userPlacementTreeID_unused;
    signed short objectVersion;
    signed short roomChangedTreeID_unused;
    signed short motiveEffectsID;
    signed short cleanupTreeID_unused;
    signed short levelInfoRequestTreeID_unused;
    signed short catalogPopupID;
    signed short servingSurfaceTreeID_unused;
    signed short levelOffset;
    signed short shadow;
    signed short numAttributes;
    signed short numStaticAttributes;
    signed short queueSkippedTreeID_unused;
    signed short frontFaceDirection;
    signed short wallAdjacencyChangedTreeID_unused;
    signed short leadObject;
    signed short dynSpriteBaseID;
    signed short numDynSprites;
    signed short chairEntryFlags;
    signed short tileWidth;
    signed short isOwnable;
    signed short buildModeType;
    int originalGUID;
    int originalSuitGUID;
    signed short pickupTreeID_unused;
    signed short thumbnailGraphicIndex;
    signed short shadowFlags;
    signed short footprintInsetMask;
    signed short hasAmbientSound;
    signed short shadowBrightness;
    signed short shouldNotUseBoneOrientation;
    signed short customWallStyleID;
    signed short ratingHunger;
    signed short ratingComfort;
    signed short ratingHygiene;
    signed short ratingBladder;
    signed short ratingEnergy;
    signed short ratingFun;
    signed short ratingRoom;
    signed short ratingSkillFlags;
    signed short numTypeAttributes;
    signed short miscFlags;
    int typeAttrGUID;
    signed short resID;
    ResData* pResData;
};

#endif

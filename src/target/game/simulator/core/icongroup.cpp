#include "target/game/simulator/core/icongroup.h"
#include "target/game/simulator/core/iconidmap.h"

#include "common/base/core/iconsoleunknown.h"
#include "target/game/simulator/utility/strset.h"

static const int kNumOldStyleSprites = 19;

static const short sOldStyleSpriteIDs[kNumOldStyleSprites] = { 200, 201, 202, 203, 204, 205, 206, 207, 208, 209,
                                                               210, 211, 212, 213, 400, 401, 402, 403, 404 };
static IconIDMap sIDMaps[IconGroup::kGroupCount] = {
    { IconGroup::kGroupOldStyle, -1, 161 },
    { IconGroup::kGroupBalloons, 100, 505 },
    { IconGroup::kGroupConversation, 400, 501 },
    { IconGroup::kGroupMotives, 200, 502 },
    { IconGroup::kGroupRelationship, 300, 503 },
    { IconGroup::kGroupHeadline, 500, 504 },
    { IconGroup::kGroupRelationshipChange, 600, 506 },
    { IconGroup::kGroupObject, -1, 507 },
    { IconGroup::kGroupRouteError, 700, 508 },
    { IconGroup::kGroupProgress, 800, 509 },
    { IconGroup::kGroupAttention, 900, 512 },
    { IconGroup::kGroupSkillLevel, 1000, -1 },
    { IconGroup::kGroupPets, 1100, 517 },
    { IconGroup::kGroupResourceGain, 1200, 518 },
};

IconGroup::IconGroup(int group) : fStrings(NULL)
{
    if (group >= 0 && group < kGroupCount && sIDMaps[group].fGroup == group)
    {
        fGroup = group;
        fMap = &sIDMaps[group];
    }
    else
    {
        fGroup = kGroupOldStyle;
        fMap = NULL;
    }
}

IconGroup::~IconGroup()
{
    fGroup = 0;
    fMap = NULL;
    fStrings = NULL;
}

signed short IconGroup::GetSpriteID(int index)
{
    if (fMap)
    {
        signed short base = fMap->fSpriteBaseID;
        if (base != -1)
        {
            return base + (signed short)index;
        }
    }

    if (fGroup == kGroupOldStyle && index >= 0 && index < kNumOldStyleSprites)
    {
        return sOldStyleSpriteIDs[index];
    }
    return 0;
}

signed short IconGroup::GetBalloonSpriteID(IconGroup::BalloonType type)
{
    IconGroup balloonIcons(kGroupBalloons);
    signed short balloonSpriteID = 0;
    switch (type)
    {
        case kBalloonThought:
            balloonSpriteID = balloonIcons.GetSpriteID(kBalloonThought);
            break;
        case kBalloonSpeak:
            balloonSpriteID = balloonIcons.GetSpriteID(kBalloonSpeak);
            break;
        case kBalloonScream:
            balloonSpriteID = balloonIcons.GetSpriteID(kBalloonScream);
            break;
    }

    return balloonSpriteID;
}

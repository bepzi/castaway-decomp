#ifndef TARGET_GAME_SIMULATOR_CORE_ICONGROUP_H
#define TARGET_GAME_SIMULATOR_CORE_ICONGROUP_H

#include "target/game/simulator/core/iconidmap.h"
#include "common/base/core/iconsoleunknown.h"
#include "target/game/simulator/utility/strset.h"

struct IconIDMap;
class StringSet;

class IconGroup
{
public:
    enum BalloonType
    {
        kBalloonThought = 0,
        kBalloonScream = 1,
        kBalloonSpeak = 2,
        kBalloonNone = 3
    };
    enum Group
    {
        kGroupOldStyle = 0,
        kGroupBalloons = 1,
        kGroupConversation = 2,
        kGroupMotives = 3,
        kGroupRelationship = 4,
        kGroupHeadline = 5,
        kGroupRelationshipChange = 6,
        kGroupObject = 7,
        kGroupRouteError = 8,
        kGroupProgress = 9,
        kGroupAttention = 10,
        kGroupSkillLevel = 11,
        kGroupPets = 12,
        kGroupResourceGain = 13,

        kGroupCount
    };
    enum RelationshipChangeIcon
    {
        kRelationshipChangeTwoPositives = 15,
        kRelationshipChangeOnePositive = 16,
        kRelationshipChangeOneNegative = 17,
        kRelationshipChangeTwoNegatives = 18
    };
    enum ConversationIcon
    {
        kConversationMoneyGain = 70,
        kConversationMoneyLost = 71
    };

    static const int kBalloonIconNotSign = 3;

    // The progress icons are the skill meter's steps followed by the repair meter's.
    static const int kNumProgressBarSteps = 10;
    static const int kNumProgressBarIcons = 2 * kNumProgressBarSteps;

public:
    IconGroup(int group);
    ~IconGroup();
    signed short GetSpriteID(int index);
    static signed short GetBalloonSpriteID(IconGroup::BalloonType type);

private:
    int fGroup;
    ConsoleAutoRefCount<StringSet> fStrings;
    IconIDMap* fMap;
};

#endif

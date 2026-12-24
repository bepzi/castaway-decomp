#include "target/game/simulator/core/simulator.h"
#include "common/base/core/e_debug.h"
#include "target/game/simulator/core/person.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/buckets.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/treesim.h"

#include "target/game/simulator/core/caudioworldcoord.h"
#include "rooms.h"
#include "objectmodule.h"
#include "globs.h"
#include "common/engine/core/e_app.h"

class cAudioInfo
{
public:
    enum DataIdx
    {
        kAI_Gender = 0,
        kAI_Age = 1,
        kAI_CookingSkill = 2,
        kAI_CleaningSkill = 3,
        kAI_Hour = 4,
        kAI_CreativitySkill = 5,
        kAI_SocialSkill = 6,
        kAI_RepairSkill = 7,
        kAI_GardeningSkill = 8,
        kAI_MusicSkill = 9,
        kAI_LiteracySkill = 10,
        kAI_PhysicalSkill = 11,
        kAI_LogicSkill = 12,
        kAI_RoomSize = 13,
        kAI_Mood = 14,
        kAI_Nice = 15,
        kAI_Active = 16,
        kAI_Generous = 17,
        kAI_Playful = 18,
        kAI_Outgoing = 19,
        kAI_Neat = 20,

        kAI_DataCount
    };

    enum Gender
    {
        kGenderMale = 0,
        kGenderFemale = 1,
        kGenderChild = 2
    };

public:
    static int CurrentSimSpeed();
    static bool GetObjectPosition(int lInstId, cAudioWorldCoord& outCoord);
    static int GetObjectData(int lInstId, cAudioInfo::DataIdx idx);
};

int cAudioInfo::CurrentSimSpeed() { return GetSimulator()->GetSpeed(); }

bool cAudioInfo::GetObjectPosition(int lInstId, cAudioWorldCoord& outCoord)
{
    cXObject* obj = GetObjectModule()->GetObjectFromID(lInstId);
    if (obj)
    {
        FTilePt loc;
        loc = obj->GetLocation();
        outCoord.mX = (1.0f / kFracsPerTile) * loc.y.whole;
        outCoord.mY = (1.0f / kFracsPerTile) * loc.x.whole;
        outCoord.mZ = (1.0f / kFracsPerTile) * obj->GetElevation();
        outCoord.mLevel = 1;
        return true;
    }

    return false;
}

int cAudioInfo::GetObjectData(int lInstId, cAudioInfo::DataIdx idx)
{
    ObjectModule* om = GetObjectModule();
    cXObject* obj = om->GetObjectFromID(lInstId);
    if (obj == NULL)
    {
        return 0;
    }

    cXPerson* person = obj->GetPerson();
    if (person == NULL)
    {
        return 0;
    }

    Neighbor* n = person->GetNeighbor();
    switch (idx)
    {
        case kAI_Gender:
            if (person)
            {
                if (person->IsChild())
                {
                    return kGenderChild;
                }

                return person->IsFemale();
            }

            return 0;

        case kAI_Age:
            if (person)
            {
                return person->IsAdult();
            }

            return 0;
        case kAI_CookingSkill:
            if (person)
            {
                return n->GetNeighborPersonData(Neighbor::kNeighborDataCookingSkill) / 10;
            }

            return 0;
        case kAI_CleaningSkill:
            if (person)
            {
                return n->GetNeighborPersonData(Neighbor::kNeighborDataCleaningSkill) / 10;
            }

            return 0;
        case kAI_CreativitySkill:
            if (person)
            {
                return n->GetNeighborPersonData(Neighbor::kNeighborDataCreativitySkill) / 10;
            }

            return 0;
        case kAI_SocialSkill:
            if (person)
            {
                return n->GetNeighborPersonData(Neighbor::kNeighborDataSocialSkill) / 10;
            }

            return 0;
        case kAI_RepairSkill:
            if (person)
            {
                return n->GetNeighborPersonData(Neighbor::kNeighborDataRepairSkill) / 10;
            }

            return 0;
        case kAI_GardeningSkill:
            if (person)
            {
                return n->GetNeighborPersonData(Neighbor::kNeighborDataGardeningSkill) / 10;
            }

            return 0;
        case kAI_MusicSkill:
            if (person)
            {
                return n->GetNeighborPersonData(Neighbor::kNeighborDataMusicSkill) / 10;
            }

            return 0;
        case kAI_LiteracySkill:
            if (person)
            {
                return n->GetNeighborPersonData(Neighbor::kNeighborDataLiteracySkill) / 10;
            }

            return 0;
        case kAI_PhysicalSkill:
            if (person)
            {
                return n->GetNeighborPersonData(Neighbor::kNeighborDataPhysicalSkill) / 10;
            }

            return 0;
        case kAI_LogicSkill:
            if (person)
            {
                return n->GetNeighborPersonData(Neighbor::kNeighborDataLogicSkill) / 10;
            }

            return 0;
        case kAI_Hour:
            E_ASSERT(GetSimulator());
            return GetSimulator()->GetGlobal(cSimulator::kSimGlobalHour);

        case kAI_RoomSize:
            if (obj)
            {
                Room* r = GetRoomManager()->GetRoom(obj->GetRoom());
                if (r)
                {
                    return r->GetArea();
                }
            }

            return 100;

        case kAI_Mood:
            if (person)
            {
                return person->GetMotive(kMotiveMood) / 10.0f;
            }

            return 0;
        case kAI_Nice:
            if (person)
            {
                return n->GetNeighborPersonData(Neighbor::kNeighborDataNice) / 10;
            }

            return 0;
        case kAI_Active:
            if (person)
            {
                return n->GetNeighborPersonData(Neighbor::kNeighborDataActive) / 10;
            }

            return 0;
        case kAI_Generous:
            if (person)
            {
                return n->GetNeighborPersonData(Neighbor::kNeighborDataGenerous) / 10;
            }

            return 0;
        case kAI_Playful:
            if (person)
            {
                return n->GetNeighborPersonData(Neighbor::kNeighborDataPlayful) / 10;
            }

            return 0;
        case kAI_Outgoing:
            if (person)
            {
                return n->GetNeighborPersonData(Neighbor::kNeighborDataOutgoing) / 10;
            }

            return 0;
        case kAI_Neat:
            if (person)
            {
                return n->GetNeighborPersonData(Neighbor::kNeighborDataNeat) / 10;
            }

            return 0;
        default:
            return 0;
    }
}

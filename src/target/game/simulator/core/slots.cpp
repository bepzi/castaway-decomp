#include "target/game/simulator/core/slots.h"
#include "common/base/core/e_debug.h"
#include "target/game/simulator/core/iconsoleunknown.h"
#include "common/base/core/e_math.h"
#include "target/game/global.h"
#include "target/game/simulator/core/tfindres.h"
#include "common/engine/resource/resfile.h"
#include "target/game/simulator/core/resfile.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/objectdata/ismartdatafactory.h"
#include "target/game/simulator/objectdata/objectdataid.h"

#include <math.h>
#include "reconvector.h"
#include "target/game/simulator/objectdata/smartdatafactory.h"

const float RoutingSlot::kStraightOffset[PersistentData::kNumSimTypes] = { 0.0f, 0.0f, 2.944f, 6.08f, 2.944f };
static const float kHalf = 0.5f;
static const float kLowTableAltOffset = 1.0206207f;
static const float kTableAltOffset = 1.6329931f;
static const float kDefaultGradient = 0.1875f;
static const int kDefaultMaximumSize = 50;
float RoutingSlot::kCornerOffset[PersistentData::kNumSimTypes] = {
    0.0f,
    0.0f,
    fastsqrtf(powf(kStraightOffset[PersistentData::kCat], 2.0f) / 2.0f),
    fastsqrtf(powf(kStraightOffset[PersistentData::kLargeDog], 2.0f) / 2.0f),
    fastsqrtf(powf(kStraightOffset[PersistentData::kSmallDog], 2.0f) / 2.0f),
};

Slot::Slot() {}

Slot::Slot(const SlotDescriptor*) {}

void Slot::WriteSlot(SlotDescriptor*) {}

RoutingSlot::RoutingSlot()
{
    xoffset = 0.0f;
    yoffset = 0.0f;
    altOffset = 0.0f;
    rsFlags = 0;
    multipliers[0] = 0;
    multipliers[1] = 0;
    multipliers[2] = 0;
    snapTargetSlot = -1;
    minProximity = kFracsPerTile;
    maxProximity = kFracsPerTile;
    optimalProximity = kFracsPerTile;
    gradient = kDefaultGradient;
    facing = kFacingTowardsObject;
    resolution = kFracsPerTile;
}

RoutingSlot::RoutingSlot(const SlotDescriptor* sd) : Slot(sd)
{
    xoffset = sd->xoffset;
    yoffset = sd->yoffset;
    altOffset = sd->altOffset;
    rsFlags = sd->rsFlags;
    multipliers[0] = sd->multipliers[0];
    multipliers[1] = sd->multipliers[1];
    multipliers[2] = sd->multipliers[2];
    snapTargetSlot = sd->snapTargetSlot;
    minProximity = sd->minProximity;
    maxProximity = sd->maxProximity;
    optimalProximity = sd->optimalProximity;
    gradient = sd->gradient;
    facing = sd->facing;
    resolution = sd->resolution;
}

void RoutingSlot::WriteSlot(SlotDescriptor* sd)
{
    sd->type = kSlotTypeRouting;
    sd->rsFlags = rsFlags;
    sd->multipliers[0] = multipliers[0];
    sd->multipliers[1] = multipliers[1];
    sd->multipliers[2] = multipliers[2];
    sd->snapTargetSlot = snapTargetSlot;
    sd->minProximity = minProximity;
    sd->maxProximity = maxProximity;
    sd->optimalProximity = optimalProximity;
    sd->gradient = gradient;
    sd->facing = facing;
    sd->resolution = resolution;
    sd->xoffset = xoffset;
    sd->yoffset = yoffset;
    sd->altOffset = altOffset;
}

void RoutingSlot::AllowDirection(int dir)
{
    if (dir >= 0 && dir < kTileDirectionCount)
    {
        rsFlags |= 1 << dir;
    }
}

void RoutingSlot::SetFacingDirection(int dir)
{
    if (dir >= 0 && dir < kTileDirectionCount)
    {
        facing = dir;
    }
}

void RoutingSlot::SetDistances(int minDist, int maxDist, int optimalDist)
{
    minProximity = minDist;
    maxProximity = maxDist;
    optimalProximity = optimalDist;
}

void RoutingSlot::SetTileDistances(float minDist, float maxDist, float optimalDist)
{
    minProximity = (float)kFracsPerTile * minDist;
    maxProximity = (float)kFracsPerTile * maxDist;
    optimalProximity = (float)kFracsPerTile * optimalDist;
}

float RoutingSlot::GetXOffset(int index) const
{
    float offset;
    if (facing < 0 || facing == kTileDirectionNorth || facing == kTileDirectionSouth)
    {
        return xoffset;
    }

    if (facing % 2 == 0)
    {
        if (facing == kTileDirectionEast)
        {
            offset = -kStraightOffset[index];
        }
        else
        {
            offset = kStraightOffset[index];
        }
    }
    else if (facing == kTileDirectionNorthEast || facing == kTileDirectionSouthEast)
    {
        offset = -kCornerOffset[index];
    }
    else
    {
        offset = kCornerOffset[index];
    }

    return xoffset + offset;
}

float RoutingSlot::GetYOffset(int index) const
{
    float offset;
    if (facing < 0 || facing == kTileDirectionEast || facing == kTileDirectionWest)
    {
        return yoffset;
    }

    if (facing % 2 == 0)
    {
        if (facing == kTileDirectionSouth)
        {
            offset = -kStraightOffset[index];
        }
        else
        {
            offset = kStraightOffset[index];
        }
    }
    else if (facing == kTileDirectionSouthEast || facing == kTileDirectionSouthWest)
    {
        offset = -kCornerOffset[index];
    }
    else
    {
        offset = kCornerOffset[index];
    }

    return yoffset + offset;
}

ObjectSlot::ObjectSlot()
{
    xoffset = 0.0f;
    yoffset = 0.0f;
    altOffset = 0.0f;
    objectID = 0;
    maximumSize = kDefaultMaximumSize;
    flags = 0;
    facing = kTileDirectionNorth;
    height = kHeightUndefined;
}

ObjectSlot::ObjectSlot(const SlotDescriptor* sd) : Slot(sd)
{
    xoffset = sd->xoffset;
    yoffset = sd->yoffset;
    altOffset = sd->altOffset;
    objectID = 0;
    facing = sd->facing;
    maximumSize = sd->maximumSize;
    flags = sd->flags;
    SetHeight((StdHeight)(int)sd->height);
}

void ObjectSlot::WriteSlot(SlotDescriptor* sd)
{
    sd->type = kSlotTypeObject;
    sd->maximumSize = maximumSize;
    sd->flags = flags;
    sd->height = height;
    sd->facing = facing;
    sd->xoffset = xoffset;
    sd->yoffset = yoffset;
    sd->altOffset = altOffset;
}

void ObjectSlot::SetHeight(StdHeight inHeight)
{
    height = inHeight;
    switch (inHeight)
    {
        case kHeightUndefined:
            if (altOffset == 0.0f)
            {
                height = kHeightGround;
            }
            else
            {
                height = kHeightNonStandard;
            }
            break;
        case kHeightGround:
            altOffset = 0.0f;
            break;
        case kHeightLowTable:
            altOffset = kLowTableAltOffset;
            break;
        case kHeightTable:
        case kHeightEndTable:
            altOffset = kTableAltOffset;
            break;
        case kHeightCounter:
            altOffset = kTableAltOffset;
            break;
        case kHeightNonStandard:
        case kHeightHand:
        case kHeightSitting:
            break;
    }
}

static const int kDefaultBlinkPeriod = 400;

SpriteSlot::SpriteSlot(cXObject* pOb)
{
    m_pObj = pOb;
    xoffset = 0.0f;
    yoffset = 0.0f;
    altOffset = 0.0f;
    GetEORGlobals()->AllocSpriteRenderer(pOb);

    m_id = 0;
    m_idAlt = 0;
    m_blinkPeriod = kDefaultBlinkPeriod;
    m_blinkMillisecondsElapsed = 0;
    renderer = 0;
    m_frame = 0;
    m_ticksLeft = 0;
    m_priority = kSpritePriorityLowest;
    m_showWhenInactive = false;
    m_balloonSpriteID = -1;
    m_notSignSpriteID = -1;
    m_altOffsetDefault = 0.0f;
    Reset();
}

SpriteSlot::SpriteSlot(SlotDescriptor* sd, cXObject* pOb) : Slot(sd)
{
    xoffset = sd->xoffset;
    yoffset = sd->yoffset;
    altOffset = sd->altOffset;
    m_pObj = pOb;
    GetEORGlobals()->AllocSpriteRenderer(pOb);

    m_id = 0;
    m_idAlt = 0;
    m_blinkPeriod = kDefaultBlinkPeriod;
    m_blinkMillisecondsElapsed = 0;
    renderer = 0;
    m_frame = 0;
    m_ticksLeft = 0;
    m_priority = kSpritePriorityLowest;
    m_showWhenInactive = false;
    m_balloonSpriteID = -1;
    m_notSignSpriteID = -1;
    m_altOffsetDefault = sd->altOffset;
    Reset();
}

void SpriteSlot::WriteSlot(SlotDescriptor* sd)
{
    sd->altOffset = m_altOffsetDefault;
    sd->type = kSlotTypeSprite;
    sd->xoffset = xoffset;
    sd->yoffset = yoffset;
    sd->altOffset = altOffset;
}

SpriteSlot::~SpriteSlot() {}

void SpriteSlot::SetSprite(int id, int numFrames, bool reverse)
{
    m_id = id;
    m_numFrames = numFrames;
    if (reverse)
    {
        m_frame = numFrames - 1;
        m_frameDelta = -1;
    }
    else
    {
        m_frame = 0;
        m_frameDelta = 1;
    }

    GetEORGlobals()->UpdateSpriteRenderer(this);
    m_balloonSpriteID = -1;
    m_notSignSpriteID = -1;
}

void SpriteSlot::SetSprite(ObjSelector* sel)
{
    m_id = -1;
    selector = sel;
    m_numFrames = 1;
    m_frame = 0;
    m_frameDelta = 1;
    GetEORGlobals()->UpdateSpriteRenderer(this);
    m_balloonSpriteID = -1;
    m_notSignSpriteID = -1;
}

void SpriteSlot::ChangeToSprite(int id)
{
    m_id = id;
    GetEORGlobals()->UpdateSpriteRenderer(this);
}

void SpriteSlot::AlternateWithSprite(int idAlt, int blinkPeriod)
{
    m_idAlt = idAlt;
    m_blinkPeriod = blinkPeriod;
    SetOptions(GetOptions() | kSpriteOptionBlink);
}

static const float kAltOffsetPerTick = 0.01f;
static const float kPopGrowTicks = 7.0f;
static const float kPopTicks = 10.0f;
static const float kFadeStartTicks = 20.0f;
static const float kFadeEndTicks = 70.0f;

bool SpriteSlot::Tick()
{
    float ticksElapsed;
    if (m_ticksLeft > 0)
    {
        m_ticksLeft--;
    }
    if (m_ticksLeft == 0)
    {
        Reset();
        return false;
    }

    if (m_ticksLeft == kTicksForever)
    {
        ticksElapsed = m_ticksDuration;
        m_ticksDuration++;
    }
    else
    {
        ticksElapsed = m_ticksDuration - m_ticksLeft;
    }

    if (m_options & kSpriteOptionBlink)
    {
        m_blinkMillisecondsElapsed += (int)(1000.0f * _dt);
        if (m_blinkMillisecondsElapsed >= m_blinkPeriod)
        {
            int swapTemp = m_id;
            m_id = m_idAlt;
            m_idAlt = swapTemp;
            ChangeToSprite(m_id);
            m_blinkMillisecondsElapsed = 0;
        }
    }

    if (!(m_options & kSpriteOptionPop) || ticksElapsed > kPopTicks)
    {
        if (m_options & kSpriteOptionRise)
        {
            altOffset += kAltOffsetPerTick;
        }
        else if (m_options & kSpriteOptionSink)
        {
            altOffset -= kAltOffsetPerTick;
        }
    }

    if (m_options & kSpriteOptionPop)
    {
        if (ticksElapsed <= kPopGrowTicks)
        {
            m_sizeMultiplier[0] = m_sizeMultiplier[1] = m_maxPopSize * ticksElapsed / kPopGrowTicks;
        }
        else if (ticksElapsed < kPopTicks)
        {
            m_sizeMultiplier[0] = m_sizeMultiplier[1] =
                m_maxPopSize - (m_maxPopSize - 1.0f) * (ticksElapsed - kPopGrowTicks) / (kPopTicks - kPopGrowTicks);
        }
        else
        {
            m_sizeMultiplier[0] = m_sizeMultiplier[1] = 1.0f;
        }
    }

    if ((m_options & kSpriteOptionFadeOut) && ticksElapsed > kFadeStartTicks)
    {
        if (ticksElapsed < kFadeEndTicks)
        {
            m_Alpha = (kFadeEndTicks - ticksElapsed) / kFadeEndTicks;
        }
        else
        {
            m_priority = kSpritePriorityLowest;
            m_Alpha = 0.0f;
            if (m_options & kSpriteOptionDeactivateWhenFaded)
            {
                m_ticksLeft = 0;
                Reset();
                return false;
            }
        }
    }

    m_frameTicks++;
    if (m_frameTicks == GetTicksPerFrame())
    {
        m_frame += m_frameDelta;
        while (m_frame < 0)
        {
            m_frame += m_numFrames;
        }
        m_frame = m_frame % m_numFrames;
        m_frameTicks = 0;
        return true;
    }

    return false;
}

void SpriteSlot::ActivateForTicks(int tickDuration)
{
    if (m_ticksLeft != 0 && !IsSkillMeter() && m_id == 0 && m_idAlt == 0 && m_pObj)
    {
        E_ASSERT(m_pObj->GetSelector()->GetName());
    }

    m_frameTicks = 0;
    m_ticksLeft = tickDuration;
    if (tickDuration == kTicksForever)
    {
        m_ticksDuration = 0;
    }
    else
    {
        m_ticksDuration = tickDuration;
    }
}

void SpriteSlot::ActivateForLoops(int loopDuration)
{
    int ticks = m_numFrames * GetTicksPerFrame() * loopDuration;
    ActivateForTicks(ticks);
}

void SpriteSlot::Reset()
{
    m_id = 0;
    m_idAlt = 0;
    m_options = 0;
    m_sizeMultiplier[0] = 1.0f;
    m_sizeMultiplier[1] = 1.0f;
    m_Alpha = 1.0f;
    m_maxPopSize = 1.0f;
    altOffset = m_altOffsetDefault;
    m_ticksLeft = 0;
}

SlotDescriptor::SlotDescriptor()
{
    type = -1;
    xoffset = 0.0f;
    yoffset = 0.0f;
    altOffset = 0.0f;

    RoutingSlot temp;
    multipliers[0] = temp.multipliers[0];
    multipliers[1] = temp.multipliers[1];
    multipliers[2] = temp.multipliers[2];
    rsFlags = temp.rsFlags;
    snapTargetSlot = temp.snapTargetSlot;
    minProximity = temp.minProximity;
    maxProximity = temp.maxProximity;
    optimalProximity = temp.optimalProximity;
    gradient = temp.gradient;
    facing = temp.facing;
    resolution = temp.resolution;

    maximumSize = 0;
    flags = 0;
    height = kHeightUndefined;
}

void SlotDescriptor::DoStream(ReconBuffer* r, int version)
{
    if (version <= 2)
    {
        r->ReconFloat(&xoffset, 1);
        r->ReconFloat(&yoffset, 1);
        if (version >= 1)
        {
            r->ReconFloat(&altOffset, 1);
        }
        else
        {
            signed short temp = altOffset;
            r->Recon16(&temp, 1);
            altOffset = temp;
        }

        r->Recon16(&type, 1);
        if (version >= 2)
        {
            signed short dummyID = 0;
            r->Recon16(&dummyID, 1);
        }

        if (r->IsReading())
        {
            multipliers[0] = 0;
            multipliers[1] = 0;
            multipliers[2] = 0;
            rsFlags = 0;
        }
    }
    else
    {
        r->Recon16(&type, 1);
        r->ReconFloat(&xoffset, 1);
        r->ReconFloat(&yoffset, 1);
        r->ReconFloat(&altOffset, 1);
        r->Recon32(multipliers, kMaxSlotMultipliers);
        r->Recon32(&rsFlags, 1);

        if (version >= 4)
        {
            r->Recon32(&snapTargetSlot, 1);
        }
        if (version >= 5)
        {
            r->Recon32(&minProximity, 1);
            r->Recon32(&maxProximity, 1);
            r->Recon32(&optimalProximity, 1);
            r->Recon32(&maximumSize, 1);
            r->Recon32(&flags, 1);
        }

        if (version >= 7)
        {
            r->ReconFloat(&gradient, 1);
        }
    }

    if (version >= 8)
    {
        r->Recon32(&height, 1);
    }
    if (version >= 9)
    {
        r->Recon32(&facing, 1);
    }
    else if (rsFlags & RoutingSlot::kRSFlagOldAnyFacing)
    {
        facing = RoutingSlot::kFacingAny;
        rsFlags &= ~RoutingSlot::kRSFlagOldAnyFacing;
    }
    else if (rsFlags & RoutingSlot::kRSFlagOldFacingAway)
    {
        facing = RoutingSlot::kFacingAwayFromObject;
        rsFlags &= ~RoutingSlot::kRSFlagOldFacingAway;
    }

    if (version >= 10)
    {
        r->Recon32(&resolution, 1);
    }
    else
    {
        maxProximity *= kFracsPerTile;
        minProximity *= kFracsPerTile;
        optimalProximity *= kFracsPerTile;
        gradient *= 1.0f / kFracsPerTile;
    }
}

SlotLoader::SlotLoader(unsigned int fileID)
{
    mFileID = fileID;
    fStringsID = 0;
}

bool SlotLoader::Load(short id,
                      eastl::vector<ObjectSlot, eastl::allocator>* objectSlots,
                      eastl::vector<RoutingSlot, eastl::allocator>* routingSlots,
                      eastl::vector<SpriteSlot, eastl::allocator>* spriteSlots,
                      cXObject* pObj)
{
    ConsoleAutoRefCount<ObjectDataSlotDescList> slotDescList(NULL);
    if (!GetSmartDataFactory().CreateObject(kIID_ObjectDataSlotDescList, mFileID, slotDescList.AsPPVoidParam()))
    {
        return false;
    }

    if (!slotDescList->LoadFromDataID(ObjectDataID(mFileID, id)))
    {
        return false;
    }

    if (fStringsID == 0)
    {
        fStringsID = slotDescList->GetStringSetID();
    }

    for (int count = 0; count < slotDescList->GetNumSlots(); count++)
    {
        SlotDescriptor* sd = slotDescList->GetSlot(count);
        if (sd->type == kSlotTypeObject)
        {
            if (objectSlots)
            {
                ObjectSlot newSlot(sd);
                objectSlots->push_back(newSlot);
            }
        }
        else if (sd->type == kSlotTypeSprite)
        {
            if (spriteSlots && pObj)
            {
                SpriteSlot newSlot(sd, pObj);
                spriteSlots->push_back(newSlot);
            }
        }
        else if (sd->type == kSlotTypeRouting)
        {
            if (routingSlots)
            {
                RoutingSlot newSlot(sd);
                routingSlots->push_back(newSlot);
            }
        }
    }

    return true;
}

SlotLoader::~SlotLoader() {}

ObjectDataSlotDescList::ObjectDataSlotDescList() : m_objDataID(0, 0), mResourceName("") {}

ObjectDataSlotDescList::~ObjectDataSlotDescList() {}

bool ObjectDataSlotDescList::GetResourceName(StringBuffer& name) const
{
    if (mResourceName.length() == 0)
    {
        return false;
    }
    name.copy(mResourceName);
    return true;
}

bool ObjectDataSlotDescList::SetResourceName(const StringBuffer& name)
{
    mResourceName = name;
    return true;
}

bool QuickDataSlotDescList::LoadFromDataID(const ObjectDataID& id)
{
    m_objDataID = id;
    iResFile* pFile = GetObjectFolder()->GetFileByID(id.GetNamespaceID());
    const ResFile* pResFile = pFile->GetResFileData();
    const SlotDescList* sdl = FindRes(pResFile->SLOT.begin(), pResFile->SLOT.end(), id.GetResourceID());
    if (sdl)
    {
        m_list = *sdl;
        return true;
    }

    return false;
}

bool QuickDataSlotDescList::LoadFromIndex(unsigned int id, int index)
{
    iResFile* pFile = GetObjectFolder()->GetFileByID(id);
    const ResFile* pResFile = pFile->GetResFileData();
    if (index < 1 || index > pResFile->SLOT.size())
    {
        return false;
    }

    index--;
    m_objDataID.SetNamespaceID(id);
    m_objDataID.SetResourceID(pResFile->SLOT[index].resID);
    m_list = pResFile->SLOT[index];
    return true;
}

IMPLEMENT_CONSOLE_UNKNOWN(QuickDataSlotDescList, kIID_ObjectDataSlotDescList)

bool IFFSlotDescList::AddSlot(SlotDescriptor& slot)
{
    m_list.push_back(slot);
    return true;
}

bool IFFSlotDescList::RemoveSlot(int index)
{
    if (index < 0 || index >= GetNumSlots())
    {
        return false;
    }
    m_list.erase(m_list.begin() + index);
    return true;
}

bool IFFSlotDescList::LoadFromDataID(const ObjectDataID& id)
{
    m_objDataID = id;
    iResFile* file = GetObjectFolder()->GetFileByID(id.GetNamespaceID());
    Memory::HandleNode* handle = file->GetByID('SLOT', id.GetResourceID(), NULL);
    if (!handle)
    {
        return false;
    }

    file->GetName(handle, mResourceName);
    Memory::HUnlock(handle);
    int err = ReconLoadVector<SlotDescriptor>(m_list, file, 'SLOT', id.GetResourceID(), NULL);
    return err == 0;
}

bool IFFSlotDescList::LoadFromIndex(unsigned int id, int index)
{
    iResFile* file = GetObjectFolder()->GetFileByID(id);
    Memory::HandleNode* handle = file->GetByIndex('SLOT', index, NULL);
    if (!handle)
    {
        return false;
    }

    file->GetName(handle, mResourceName);
    signed short resourceID;
    file->GetID(handle, &resourceID);
    m_objDataID.SetNamespaceID(id);
    m_objDataID.SetResourceID(resourceID);
    Memory::HUnlock(handle);

    int err = ReconLoadVector<SlotDescriptor>(m_list, file, 'SLOT', resourceID, NULL);
    return err == 0;
}

bool IFFSlotDescList::LoadOnlyNameAndIDFromIndex(unsigned int id, int index) { return LoadFromIndex(id, index); }

bool IFFSlotDescList::SaveDataByID(const ObjectDataID& id)
{
    iResFile* file = GetObjectFolder()->GetFileByID(id.GetNamespaceID());
    int err = ReconSaveVector<SlotDescriptor>(m_list, file, 'SLOT', id.GetResourceID(), 0);
    return err == 0;
}

IMPLEMENT_CONSOLE_UNKNOWN(IFFSlotDescList, kIID_ObjectDataSlotDescList)

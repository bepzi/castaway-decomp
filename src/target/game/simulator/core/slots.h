#ifndef TARGET_GAME_SIMULATOR_CORE_SLOTS_H
#define TARGET_GAME_SIMULATOR_CORE_SLOTS_H

#include "target/game/simulator/utility/stringbuffer.h"
#include "target/game/simulator/objectdata/iobjectdataresource.h"
#include "target/game/simulator/objectdata/objectdataid.h"
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/simulator/objectdata/behaviortree_enums.h"
#include "target/game/simulator/core/objselector_enums.h"
#include "common/base/core/e_vector.h"
#include "target/game/simulator/core/tiles_enums.h"

class ESpriteRender;
class ObjSelector;
class ObjectDataID;
class ObjectSlot;
class ReconBuffer;
class RoutingSlot;
class SlotDescriptor;
class SpriteSlot;
class StringBuffer;
class cXObject;

enum StdHeight
{
    kHeightUndefined = 0,
    kHeightGround = 1,
    kHeightLowTable = 2,
    kHeightTable = 3,
    kHeightCounter = 4,
    kHeightNonStandard = 5,
    kHeightHand = 6,
    kHeightSitting = 7,
    kHeightEndTable = 8
};

static const unsigned int kIID_ObjectDataSlotDescList = 0x2C030753;

class ObjectDataSlotDescList : public IObjectDataResource
{
public:
    virtual ObjectDataID GetDataID() const { return m_objDataID; }
    virtual bool GetResourceName(StringBuffer& name) const;
    virtual bool SetResourceName(const StringBuffer& name);
    virtual ~ObjectDataSlotDescList();
    virtual bool AddSlot(SlotDescriptor&) = 0;
    virtual bool RemoveSlot(int) = 0;
    virtual int GetNumSlots() = 0;
    virtual SlotDescriptor* GetSlot(int) = 0;
    virtual int GetStringSetID() const = 0;
    virtual void SetStringSetID(int) = 0;
    ObjectDataSlotDescList();

protected:
    StackString<64> mResourceName;
    ObjectDataID m_objDataID;
};

enum SlotType
{
    kSlotTypeObject = 0,
    kSlotTypeSprite = 1,
    kSlotTypeRouting = 3
};

static const int kMaxSlotMultipliers = 3;

class SlotDescriptor
{
public:
    SlotDescriptor();
    void DoStream(ReconBuffer* r, int version);

    signed short type;
    float xoffset;
    float yoffset;
    float altOffset;
    int maximumSize;
    int flags;
    int height;
    int multipliers[kMaxSlotMultipliers];
    int rsFlags;
    int snapTargetSlot;
    int minProximity;
    int maxProximity;
    int optimalProximity;
    float gradient;
    int facing;
    int resolution;
};

struct SlotDescriptorList : public eastl::vector<SlotDescriptor, eastl::allocator>
{
};

struct SlotDescList : public VECTOR<SlotDescriptor>
{ int resID; };

class QuickDataSlotDescList : public ObjectDataSlotDescList
{
public:
    QuickDataSlotDescList() { mRefCount = 0; }
    virtual ~QuickDataSlotDescList() {}

    virtual bool AddSlot(SlotDescriptor&) { return false; }
    virtual bool RemoveSlot(int) { return false; }
    virtual int GetNumSlots() { return m_list.size(); }
    virtual SlotDescriptor* GetSlot(int i) { return &m_list[i]; }
    virtual int GetStringSetID() const { return 0; }
    virtual void SetStringSetID(int) {}
    virtual bool QueryInterface(unsigned int iid, void** ppvObject);
    virtual unsigned int AddRef();
    virtual unsigned int Release();
    virtual bool LoadFromDataID(const ObjectDataID& id);
    virtual bool LoadFromIndex(unsigned int id, int index);
    virtual bool SaveDataByID(const ObjectDataID&) { return false; }
    virtual tObjectDataType GetDataSourceType() const { return kObjectDataTypeQuickData; }
    virtual bool LoadOnlyNameAndIDFromIndex(unsigned int, int) { return false; }

private:
    SlotDescList m_list;
    unsigned int mRefCount;
};

class IFFSlotDescList : public ObjectDataSlotDescList
{
public:
    IFFSlotDescList() { mRefCount = 0; }
    virtual ~IFFSlotDescList() {}

    virtual bool AddSlot(SlotDescriptor& slot);
    virtual bool RemoveSlot(int index);
    virtual int GetNumSlots() { return m_list.size(); }
    virtual SlotDescriptor* GetSlot(int i) { return &m_list[i]; }
    virtual int GetStringSetID() const { return 0; }
    virtual void SetStringSetID(int) {}
    virtual bool QueryInterface(unsigned int iid, void** ppvObject);
    virtual unsigned int AddRef();
    virtual unsigned int Release();
    virtual bool LoadFromDataID(const ObjectDataID& id);
    virtual bool LoadFromIndex(unsigned int id, int index);
    virtual bool SaveDataByID(const ObjectDataID& id);
    virtual tObjectDataType GetDataSourceType() const { return kObjectDataTypeIFF; }
    virtual bool LoadOnlyNameAndIDFromIndex(unsigned int id, int index);

private:
    SlotDescriptorList m_list;
    unsigned int mRefCount;
};

class Slot
{
public:
    virtual ~Slot() {}
    virtual void WriteSlot(SlotDescriptor*);
    Slot();
    Slot(const SlotDescriptor*);
};

class ObjectSlot : public Slot
{
public:
    enum Flag
    {
        kFlagFreePos = 1 << 1,
        kFlagTS2ObjectSlot = 1 << 17
    };

    virtual ~ObjectSlot() {}
    virtual void WriteSlot(SlotDescriptor* sd);
    StdHeight GetHeight() { return height; }
    ObjectSlot();
    ObjectSlot(const SlotDescriptor* sd);
    void SetHeight(StdHeight inHeight);
    float GetXOffset() const { return xoffset; }
    float GetYOffset() const { return yoffset; }
    void SetXOffset(float x) { xoffset = x; }
    float GetAltOffset() const { return altOffset; }
    int GetFacingDirection() const { return facing; }
    signed short GetObjectID() const { return objectID; }
    void SetObjectID(short id) { objectID = id; }
    bool IsFreePos() { return (flags & kFlagFreePos) != 0; }

    static int GetHeightMask(StdHeight h) { return 1 << (h - 1); }
    bool IsHeightAllowed(int allowedHeightFlags) const { return (allowedHeightFlags & (1 << (height - 1))) != 0; }

    bool IsTS2ObjectSlot() const { return (flags & kFlagTS2ObjectSlot) != 0; }

private:
    signed short objectID;
    StdHeight height;
    int maximumSize;
    int flags;
    int facing;
    float xoffset;
    float yoffset;
    float altOffset;
};

class SlotLoader
{
public:
    SlotLoader(unsigned int fileID);
    bool Load(short id,
              eastl::vector<ObjectSlot, eastl::allocator>* objectSlots,
              eastl::vector<RoutingSlot, eastl::allocator>* routingSlots,
              eastl::vector<SpriteSlot, eastl::allocator>* spriteSlots,
              cXObject* pObj);
    ~SlotLoader();

private:
    unsigned int mFileID;
    signed short fStringsID;
};

enum SpriteOption
{
    kSpriteOptionRise = 1 << 0,
    kSpriteOptionSink = 1 << 1,
    kSpriteOptionPop = 1 << 2,
    kSpriteOptionFadeOut = 1 << 3,
    kSpriteOptionSkillMeter = 1 << 4,
    kSpriteOptionDeactivateWhenFaded = 1 << 5,
    kSpriteOptionBlink = 1 << 6,
    kSpriteOptionWantIcon = 1 << 7
};

enum SpritePriority
{
    kSpritePriorityLowest = 0,
    kSpritePriorityNormal = 1,
    kSpritePriorityRelationship = 2,
    kSpritePriorityProgress = 3
};

class SpriteSlot : public Slot
{
public:
    static const int kTicksForever = -1;

    virtual ~SpriteSlot();
    virtual void WriteSlot(SlotDescriptor* sd);
    static int GetTicksPerFrame() { return 12; }
    void ActivateForever() { ActivateForTicks(kTicksForever); }
    void Deactivate() { ActivateForTicks(0); }
    bool IsActive() const { return m_ticksLeft != 0; }
    void UseBalloonSprite(int id) { m_balloonSpriteID = id; }
    void UseOverlaySprite(int id) { m_notSignSpriteID = id; }
    void SetOptions(int options) { m_options = options; }
    void SetPopSize(float size) { m_maxPopSize = size; }
    ObjSelector* GetSelector() const
    {
        if (m_id == -1)
        {
            return selector;
        }
        return NULL;
    }
    int GetSpriteID() const { return m_id; }
    int GetBalloonSpriteID() const { return m_balloonSpriteID; }
    int GetOverlaySpriteID() const { return m_notSignSpriteID; }
    cXObject* GetPPerson() { return m_pObj; }
    void SetPriority(int priority) { m_priority = priority; }
    int GetPriority() const { return m_priority; }
    int GetOptions() const { return m_options; }
    bool IsSkillMeter() const { return (m_options & kSpriteOptionSkillMeter) != 0; }
    bool IsWantIcon() const { return (m_options & kSpriteOptionWantIcon) != 0; }
    void SetShowOverInactivePeople(bool show) { m_showWhenInactive = show; }
    SpriteSlot(cXObject* pOb);
    SpriteSlot(SlotDescriptor* sd, cXObject* pOb);
    void SetSprite(int id, int numFrames, bool reverse);
    void SetSprite(ObjSelector* sel);
    void ChangeToSprite(int id);
    void AlternateWithSprite(int idAlt, int blinkPeriod);
    bool Tick();
    void ActivateForTicks(int tickDuration);
    void ActivateForLoops(int loopDuration);
    void Reset();
    float GetAltOffset() const { return altOffset; }
    void SetAltOffset(float offset) { altOffset = offset; }
    float GetSizeMultiplierX() const { return m_sizeMultiplier[0]; }
    float GetSizeMultiplierY() const { return m_sizeMultiplier[1]; }
    float GetAlpha() const { return m_Alpha; }

private:
    float xoffset;
    float yoffset;
    float altOffset;
    int m_ticksLeft;
    int m_ticksDuration;
    int m_id;
    int m_idAlt;
    int m_blinkPeriod;
    int m_blinkMillisecondsElapsed;

    union
    {
        ObjSelector* selector;
        unsigned int renderer;
    };

    int m_numFrames;
    int m_frame;
    int m_frameDelta;
    int m_frameTicks;
    int m_balloonSpriteID;
    int m_notSignSpriteID;
    int m_priority;
    int m_options;
    float m_altOffsetDefault;
    float m_sizeMultiplier[2];
    float m_Alpha;
    float m_maxPopSize;
    bool m_showWhenInactive;
    cXObject* m_pObj;
    ESpriteRender* m_pSpriteRender;
};

class RoutingSlot : public Slot
{
public:
    enum RoutingSlotFlag
    {
        kRSFlagNorth = 1 << kTileDirectionNorth,
        kRSFlagNorthEast = 1 << kTileDirectionNorthEast,
        kRSFlagEast = 1 << kTileDirectionEast,
        kRSFlagSouthEast = 1 << kTileDirectionSouthEast,
        kRSFlagSouth = 1 << kTileDirectionSouth,
        kRSFlagSouthWest = 1 << kTileDirectionSouthWest,
        kRSFlagWest = 1 << kTileDirectionWest,
        kRSFlagNorthWest = 1 << kTileDirectionNorthWest,
        kRSFlagAnyRotation = 1 << 8,
        kRSFlagAbsolute = 1 << 9,
        kRSFlagOldAnyFacing = 1 << 9,
        kRSFlagOldFacingAway = 1 << 10,
        kRSFlagIgnoreRooms = 1 << 11,
        kRSFlagSnapsToDirection = 1 << 12,
        kRSFlagRandomScoring = 1 << 13,
        kRSFlagAllowFailureTrees = 1 << 14,
        kRSFlagAllowDifferentAlts = 1 << 15,
        kRSFlagUseAverageObjectLocation = 1 << 16,
        kRSFlagTS2RoutingSlot = 1 << 17,
    };

    static const int kRSFlagDirectionMask = kRSFlagNorth | kRSFlagNorthEast | kRSFlagEast | kRSFlagSouthEast |
                                            kRSFlagSouth | kRSFlagSouthWest | kRSFlagWest | kRSFlagNorthWest;

    enum VerticalPosition
    {
        kVerticalPositionStanding = 0,
        kVerticalPositionSitting = 1,
        kVerticalPositionUnknown2 = 2
    };

    enum Facing
    {
        kFacingAny = -3,
        kFacingTowardsObject = -2,
        kFacingAwayFromObject = -1
    };

    static const float kStraightOffset[PersistentData::kNumSimTypes];

public:
    friend class SlotDescriptor;

    virtual ~RoutingSlot() {}
    virtual void WriteSlot(SlotDescriptor* sd);
    bool IsOnTopOfObject() const { return (rsFlags & kRSFlagDirectionMask) == 0; }
    void SetIsOnTopOfObject() { rsFlags &= ~kRSFlagDirectionMask; }
    void AllowAnyRotation() { rsFlags |= kRSFlagAnyRotation; }
    bool IsAnyFacingAllowed() const { return facing == kFacingAny; }
    void AllowAnyFacing() { facing = kFacingAny; }
    bool IsFacingTowardsObject() const { return facing == kFacingTowardsObject; }
    void FaceTowardsObject() { facing = kFacingTowardsObject; }
    bool IsFacingAwayFromObject() const { return facing == kFacingAwayFromObject; }
    void FaceAwayFromObject() { facing = kFacingAwayFromObject; }
    int GetFacingDirection() const { return facing; }
    bool HasRandomScoring() const { return (rsFlags & kRSFlagRandomScoring) != 0; }
    bool GetAllowFailureTrees() const { return (rsFlags & kRSFlagAllowFailureTrees) != 0; }
    bool GetUseAverageObjectLocation() const { return (rsFlags & kRSFlagUseAverageObjectLocation) != 0; }
    int GetMinDist() const { return minProximity; }
    int GetMaxDist() const { return maxProximity; }
    int GetOptimalDist() const { return optimalProximity; }
    int GetResolution() const { return resolution; }
    float GetGradient() const { return gradient; }
    void SetResolution(int res) { resolution = res; }
    int GetMultiplier(RoutingSlot::VerticalPosition pos) const { return multipliers[pos]; }
    void SetMultiplier(RoutingSlot::VerticalPosition pos, int value) { multipliers[pos] = value; }
    RoutingSlot();
    RoutingSlot(const SlotDescriptor* sd);
    void AllowDirection(int dir);
    void SetFacingDirection(int dir);
    void SetDistances(int minDist, int maxDist, int optimalDist);
    void SetTileDistances(float minDist, float maxDist, float optimalDist);
    float GetXOffset(int index) const;
    float GetYOffset(int index) const;
    int GetSnapTargetSlot() const { return snapTargetSlot; }
    bool Absolute() const { return (rsFlags & kRSFlagAbsolute) != 0; }
    bool IsTS2RoutingSlot() const { return (rsFlags & kRSFlagTS2RoutingSlot) != 0; }
    bool IsDirectionAllowed(int dir) const
    {
        if (rsFlags & (1 << dir))
        {
            return true;
        }
        return false;
    }

    bool IsAnyRotationAllowed() const
    {
        if (rsFlags & kRSFlagAnyRotation)
        {
            return true;
        }
        return false;
    }

    bool GetIgnoreRooms() const
    {
        if (rsFlags & kRSFlagIgnoreRooms)
        {
            return true;
        }
        return false;
    }

    void SetIgnoreRooms(bool b)
    {
        rsFlags &= ~kRSFlagIgnoreRooms;
        if (b)
        {
            rsFlags |= kRSFlagIgnoreRooms;
        }
    }

    bool SnapsToDirection() const
    {
        if (rsFlags & kRSFlagSnapsToDirection)
        {
            return true;
        }
        return false;
    }

    int GetSnapDirection() const
    {
        // RETAIL BUG: stops before kTileDirectionNorthWest, so a slot that snaps to the northwest snaps north
        for (int i = 0; i < kTileDirectionNorthWest; i++)
        {
            if (rsFlags & (1 << i))
            {
                return i;
            }
        }
        return kTileDirectionNorth;
    }

    void SetHasRandomScoring(bool b)
    {
        rsFlags &= ~kRSFlagRandomScoring;
        if (b)
        {
            rsFlags |= kRSFlagRandomScoring;
        }
    }

    void SetAllowFailureTrees(bool b)
    {
        rsFlags &= ~kRSFlagAllowFailureTrees;
        if (b)
        {
            rsFlags |= kRSFlagAllowFailureTrees;
        }
    }

    void SetAllowDifferentAlts(bool b)
    {
        rsFlags &= ~kRSFlagAllowDifferentAlts;
        if (b)
        {
            rsFlags |= kRSFlagAllowDifferentAlts;
        }
    }

    void SetUseAverageObjectLocation(bool b)
    {
        rsFlags &= ~kRSFlagUseAverageObjectLocation;
        if (b)
        {
            rsFlags |= kRSFlagUseAverageObjectLocation;
        }
    }

    static float kCornerOffset[PersistentData::kNumSimTypes];

private:
    float xoffset;
    float yoffset;
    float altOffset;
    int multipliers[kMaxSlotMultipliers];
    int rsFlags;
    int snapTargetSlot;
    int minProximity;
    int maxProximity;
    int optimalProximity;
    float gradient;
    int facing;
    int resolution;
};

#endif

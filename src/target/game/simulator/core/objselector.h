#ifndef TARGET_GAME_SIMULATOR_CORE_OBJSELECTOR_H
#define TARGET_GAME_SIMULATOR_CORE_OBJSELECTOR_H

#include "target/game/simulator/objectdata/iobjectdataresource.h"
#include "common/base/core/iconsoleunknown.h"
#include "target/game/simulator/core/objselector_enums.h"
#include "common/base/core/e_locstring.h"
#include "target/game/simulator/objectdata/objectdataobjdefinition.h"

class AnimTable;
class BString2;
class Behavior;
class CasSimDescription;
class CatalogResource;
class ERShader;
class EString;
class ETexture;
class ITreeTable;
class ITreeTableEntry;
class Language;
struct ObjDefinition;
class ObjFnTable;
class ObjSelector;
class ObjectFolder;
class QuickResFile;
class ReconBuffer;
struct ResFile;
namespace Sim
{
    struct NPC;
}
class StringBuffer;
struct TTAB_Tuning_VALUES;
class cXPerson;
class iResFile;

enum PreloadState
{
    kNotLoaded = 0,
    kDataLoaded = 1
};

enum tNewAnimTableIndex
{
    kAdultAnimTableID = 0,
    kChimpAnimTableID = 1,
    kCatAnimTableID = 2,
    kLargeDogAnimTableID = 3,
    kSmallDogAnimTableID = 4,
    kSocialAnimTableID = 5,
    kObjectAnimTableID = 6,
    kBoarAnimTableID = 7,

    kNumAnimationTables
};

static const unsigned int kIID_ITreeTable = 0x6BF32230;

class ITreeTable : public IObjectDataResource
{
public:
    virtual signed short GetID() const = 0;
    virtual int CountMotiveAds() const = 0;
    virtual int CountEntries() const = 0;
    virtual ITreeTableEntry* GetNthEntry(int num) const = 0;
    virtual ITreeTableEntry* GetNthEntry(int) = 0;
    virtual ITreeTableEntry* GetEntryByIndex(int resID) const = 0;
    virtual ITreeTableEntry* GetEntryByIndex(int) = 0;
    virtual ITreeTableEntry* GetEntryByTreeID(short checkTreeID, short actionTreeID) const = 0;
    virtual ITreeTableEntry* GetNthOrderedEntry(int num) const = 0;
    virtual ITreeTableEntry* GetNthOrderedEntry(int) = 0;
    virtual bool AddEntry(short, short) = 0;
    virtual bool RemoveEntry(const ITreeTableEntry*) = 0;
    virtual signed short GetPrefixCheckTreeID() const = 0;
    virtual void SetPrefixCheckTreeID(short) = 0;
    virtual void SwapEntries(int, int) = 0;
    virtual bool AreOrderIndicesValid() const = 0;
    virtual void SetName(const StringBuffer&) = 0;
    virtual int Save(unsigned int, short) = 0;
    virtual int Save() = 0;
    virtual bool GetIsTuned() const = 0;
    virtual void SetIsTuned(bool) = 0;
};

struct TTAB_Tuning
{
    TTAB_Tuning()
    {
        numValues = 0;
        values = NULL;
    }

    ~TTAB_Tuning() { delete[] (char*)values; }

    int numValues;
    TTAB_Tuning_VALUES* values;
};

class ObjSelector
{
public:
    enum SelectorFlag
    {
        kSelectorFlagNeedsReset = 1 << 1,
    };

    enum SelectorLocation
    {
        kSelectorLocationObjectData = 0,
        kSelectorLocationUserDefined = 1,
    };

    static const int kSelectorLocationShift = 2;
    static const int kSelectorLocationMask = 3 << kSelectorLocationShift;
    static const int kSelectorDefIDShift = 16;
    static const int kSelectorFlagBitsMask = 0xFFFF;

public:
    ObjSelector();
    ~ObjSelector();
    bool IsPreloaded() const;
    bool ForceDataPreload(bool bWait);
    iResFile* loadFile();
    signed short GetEffectiveTreeTableID();
    bool TestFromSameFile(const ObjSelector* other) const;
    ObjSelector* GetMasterSelector();
    ObjSelector* GetNthSubSelector(int n);
    int GetGUID() const;
    ELocString GetSelectorCatalogName();
    ELocString GetSelectorCatalogDescription();
    ELocString GetSelectorCatalogShortName();
    const BString2& GetUserName() const;
    void SetUserName(const BString2& newName);
    const BString2& GetUserLastName() const;
    void SetUserLastName(const BString2& newLastName);
    void GetUserFullName(BString2& outString);
    int GetNpcShaderId(int guid, CasSimDescription* pDesc, bool preferLarge);
    bool GetLargeThumbnail(ERShader** ppShader);
    bool GetThumbnail(ERShader** ppShader);
    void SetThumbnail(ETexture* pTexture);
    void SetThumbnail(ERShader* pShader);
    void DestroyThumbnail();
    int GetThumbnailGraphicIndex();
    void UpdateThumbnail();
    bool IsThumbnailLoaded();
    bool HasThumbnail();
    bool GetIsMultiTileSubObject();
    bool GetIsPerson();
    int GetShadowBrightness();
    int GetInitTreeVersion();
    int GetMainTreeVersion();
    int GetCatalogRating(int which);
    ObjFnTable* GetFnTable();
    CatalogResource* GetSelectorCatalogResource();
    void GetShortFilename(StringBuffer* outName);
    int CountTypeAttributes();
    signed short* GetTypeAttributes();
    ITreeTable* GetTreeTable();
    void SetSimDescription(CasSimDescription* pSimDescription);
    CasSimDescription* GetNonCostumedSimDescription() const;
    void GetSkinName(EString& strFullName, bool bNpc) const;
    void ResetAnimTables();
    AnimTable* GetAnimTable(tNewAnimTableIndex index);
    AnimTable* GetSemiAnimTable(tNewAnimTableIndex index);
    tNewAnimTableIndex GetNewAnimTableIndex(PersistentData::tSimType simType);
    AnimTable* GetAnimTableForSimType(PersistentData::tSimType simType);
    AnimTable* GetSemiAnimTableForSimType(PersistentData::tSimType simType);
    iResFile* getFile() { return fFile ? fFile : loadFile(); }
    void SetNeedsReset(bool bReset)
    {
        fFlags &= ~kSelectorFlagNeedsReset;
        if (bReset)
        {
            fFlags |= kSelectorFlagNeedsReset;
        }
    }
    void SetLocation(int location)
    { fFlags = (fFlags & ~kSelectorLocationMask) | ((location << kSelectorLocationShift) & kSelectorLocationMask); }
    void SetDefID(short id) { fFlags = (id << kSelectorDefIDShift) | (fFlags & kSelectorFlagBitsMask); }
    Behavior* GetBehavior() const { return fBehavior; }
    iResFile* GetFile() { return getFile(); }
    unsigned int GetNamespaceID() const { return fNamespaceID; }
    unsigned int GetSemiNamespaceID() const { return fSemiNamespaceID; }
    const char* GetName() const { return fObjName; }
    ObjDefinition* GetDefinition() { return mObjectDefinition.GetData(); }
    ObjDefinition* GetDefinition() const { return mObjectDefinition.GetData(); }
    ObjectFolder* GetFolder() { return fFolder; }
    bool GetNeedsReset() { return (fFlags & kSelectorFlagNeedsReset) != 0; }
    signed short GetDefID() const { return (unsigned int)fFlags >> kSelectorDefIDShift; }
    bool FromUserObject() { return GetSimDescription() != NULL; }
    CatalogResource* GetCachedSelectorCatalogResource() { return fCatalogResource; }
    void ClearCachedSelectorCatalogResource() { fCatalogResource = NULL; }
    CasSimDescription* const GetSimDescription() const { return fCharacterDescription; }
    Sim::NPC* GetServiceNPC() const { return (Sim::NPC*)fNPCharacter; }
    void SetSimulatorPerson(cXPerson* pPerson) { fSimulatorPerson = pPerson; }
    cXPerson* GetSimulatorPerson() const { return fSimulatorPerson; }
    ResFile* GetResFileData() const { return (ResFile*)mpResFileData; }
    static unsigned int hash(int h) { return h; }
    unsigned int hash() { return GetGUID(); }
    bool compare(int guid) { return guid == GetGUID(); }
    void destroy() {}

private:
    union
    {
        iResFile* fFile;
        QuickResFile* fObjFile;
    };

    unsigned int fNamespaceID;
    unsigned int fSemiNamespaceID;
    Behavior* fBehavior;
    Language* fLang;
    const char* fObjName;
    const char* fModuleName;
    ObjectDataObjDefinition mObjectDefinition;
    ConsoleAutoRefCount<ITreeTable> fTreeTable;
    AnimTable* fAnimTables[kNumAnimationTables];
    AnimTable* fSemiAnimTables[kNumAnimationTables];
    ObjectFolder* fFolder;
    const ResFile* mpResFileData;
    TTAB_Tuning fTreeTuning;
    ObjSelector* fMaster;
    ConsoleAutoRefCount<ObjFnTable> mpFnTable;
    int fInstanceCount;
    signed short f_SaveType;
    int fIndex;
    int fInitTreeVersion;
    int fMainTreeVersion;
    int fFlags;
    CatalogResource* fCatalogResource;
    BString2* fUserName;
    BString2* fUserLastName;
    CasSimDescription* fCharacterDescription;
    const Sim::NPC* fNPCharacter;
    ERShader* fThumbnailShader;
    cXPerson* fSimulatorPerson;

    friend class ESimsDataManager;
    friend class ObjectFolder;
    friend class ObjectSaveTypeTable;

    PreloadState fDesiredPreloadState;
    PreloadState fActualPreloadState;

public:
    ObjSelector* pNextHash;
};

class ThumbnailLoader
{
public:
    void DoStream(ReconBuffer* r, int);
    static ETexture* CreateEmptyThumbnail();
    static ETexture* CreateScaledThumbnail(ETexture* pSource, int xsize, int ysize);
    ThumbnailLoader(ObjSelector* pSelector) : m_pSelector(pSelector) {}

private:
    ObjSelector* const m_pSelector;
};

#endif

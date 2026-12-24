#ifndef TARGET_GAME_SIMULATOR_CORE_OBJECTFOLDER_H
#define TARGET_GAME_SIMULATOR_CORE_OBJECTFOLDER_H

#include <EASTL/allocator.h>
#include <EASTL/functional.h>
#include <EASTL/map.h>
#include <EASTL/hash_map.h>
#include <EASTL/vector.h>
#include "target/game/simulator/utility/stringbuffer.h"
#include "target/game/simulator/utility/thashlist.h"
#include "target/game/simulator/utility/bstring.h"
#include "target/game/simulator/core/behaviorfinder.h"
#include "target/game/simulator/core/commander.h"
#include "common/engine/resource/e_redithtreeset.h"
#include "target/game/simulator/core/namespaceselector.h"
#include "target/game/simulator/objectdata/objectdataobjdefinition.h"
#include "target/game/cas/cassimdescription.h"
#include "target/game/simulator/utility/filelist.h"
#include "common/base/e_standard_macros.h"

class Behavior;
class BehaviorFinder;
class CasSimDescription;
class ERQuickdata;
class NamespaceSelector;
struct ObjDefinition;
class ObjSelector;
class ObjectFolder;
class ObjectTypeAttrBlock;
class QuickResFile;
class ReconBuffer;
struct ResFile;
namespace Sim
{
    struct NPC;
}
class StringBuffer;
class iResFile;
struct RumbleDataElement;

static const unsigned int kInvalidNamespaceID = 0xFFFFFFFF;

class ObjectFolder : public BehaviorFinder, public Commander
{
public:
    virtual ~ObjectFolder();
    virtual bool DoCommand(short command, int info);
    virtual void ReconBehavior(Behavior** behavior, ReconBuffer* r, int version);
    static unsigned int GetGlobNamespaceID() { return fGlobalFileID; }
    void FlushNamespaceCaches() { m_namespaceSels.clear(); }
    BehaviorFinder* GetBehaviorFinder() { return this; }
    ERQuickdata* GetObjectsDatabase() { return m_pObjectData; }
    ObjectFolder();
    int CountSelectors();
    ObjSelector* GetSelectorByGUID(int guid);
    ObjSelector* GetNextSelector(ObjSelector* pSel);
    ObjSelector* GetSubTileSelector(ObjSelector* original, int x, int y, int levelOff);
    ObjSelector* GetLeadSelector(ObjSelector* original);
    ObjSelector* GetNthSubSelector(ObjSelector* original, int n);
    int GetSubSelectorGUIDs(ObjSelector* original, eastl::vector<int, eastl::allocator>& guids);
    ObjSelector* GetMasterSelector(ObjSelector* original);
    void Init(const char* scenPath, bool skipDisabled);
    void Destroy();
    void DestroySelector(ObjSelector* sel);
    ObjSelector* AddUserSelector(int guid, short resID, bool bIsPet);
    unsigned int GetSemiGlobalID(unsigned int fileID);
    bool AddSelector(const ObjDefinition* pObjDefinition,
                     const char* pObjName,
                     const char* pModuleName,
                     const ResFile* pResFileData,
                     short defID,
                     const Sim::NPC* pNPCBody);
    void OpenResFile(ObjSelector* sel);
    void LoadDatabase();
    const RumbleDataElement* GetRumbleData(const char* name);
    void ReconSelector(ObjSelector** selector, ReconBuffer* r, bool bUseSaveTypes, int version);
    signed short GetGuid16FromGuid(int guid);
    int GetGuidFromGuid16(short guid16);
    bool GuidAlreadyExists(int guid);
    void AddNewGuid(int guid);
    iResFile* GetFileByName(const char* name);
    iResFile* GetFileByID(unsigned int fileID);
    void LoadUserData(iResFile* file);
    void SaveUserData(iResFile* file);
    ObjSelector* CreateNewUserSelector(bool bIsPet);
    bool RemoveSelector(ObjSelector* sel);
    bool ForceDataPreload(ObjSelector* objSel, bool bWait);
    void forceDataPreload(ObjSelector* sel, bool bWait);
    void CreatingInstance(ObjSelector* sel);
    void DeletingInstance(ObjSelector* sel);
    void CreatingResFile(iResFile*);
    void DeletingResFile(iResFile*);
    void PrepareForModuleLoad(iResFile* file);
    void PrepareForModuleSave(iResFile* file);
    ObjSelector* GetPlaceholder();
    void FreeUnusedData();
    void DeleteUserSelectors();
    void DeleteSelectorAnimLists();
    void UnloadData(ObjSelector* sel);
    ObjectTypeAttrBlock* GetTypeAttrBlock(int guid);
    int Save(iResFile* file);
    int Load(iResFile* file);
    void DoStream(ReconBuffer* rb, int version);
    void ClearTypeAttributes();
    void GetTreeTable(ObjSelector* sel);
    bool HasTreeTable(int guid);
    void ClearAllCaches();
    void ClearCache(ObjSelector* pSelector);
    bool IsNamespaceCached(unsigned int id);
    NamespaceSelector* GetNamespaceSelector(unsigned int id);

    static unsigned int fGlobalFileID;

private:
    friend class ObjectSaveTypeTable;

    eastl::map<BString, unsigned int, eastl::less<BString>, eastl::allocator> m_modulesToNamespaces;
    eastl::map<unsigned int, iResFile*, eastl::less<unsigned int>, eastl::allocator> m_namespacesToResFiles;
    bool fInitialized;
    QuickFileAllocator* fQuickFileList;
    HashList<ObjSelector, int, 256> fSelectors;
    QuickResFile* fGlobalFile;
    StackString<kMaxPathLength> fObjPath;
    StackString<kMaxPathLength> fPath;
    bool fSkipDisabled;
    eastl::vector<ObjectTypeAttrBlock*, eastl::allocator> fTypeAttrBlocks;
    eastl::vector<int, eastl::allocator> fSaveTypes;
    eastl::vector<int, eastl::allocator> fDeadPeopleGuids;
    eastl::hash_map<short, int, eastl::hash<short>, eastl::equal_to<short>, eastl::allocator, false> m_guid16Map;
    ERQuickdata* m_pObjectData;
    ERQuickdata* m_pCreateSimData;
    unsigned int mGlobalUserResFileID;
    unsigned int mGlobalPetResFileID;
    ObjectDataObjDefinition m_TemplateUserDef;
    ObjectDataObjDefinition m_TemplatePetDef;
    signed short m_fLastResID;
    eastl::map<unsigned int, NamespaceSelector, eastl::less<unsigned int>, eastl::allocator> m_namespaceSels;
    const StringBuffer* const* mpFileList;
};

class ObjectSaveTypeTable
{
public:
    void DoStream(ReconBuffer* r, int version);
    ObjectSaveTypeTable(ObjectFolder* folder);

private:
    ObjectFolder* fFolder;
};

class UserDataSaveLoad
{
public:
    virtual ~UserDataSaveLoad() { SAFE_DELETE(m_pSimDesc); }
    UserDataSaveLoad()
    {
        m_guid = 0;
        m_pSimDesc = new CasSimDescription(false);
    }
    int GetGUID() const { return m_guid; }
    void SetGUID(int guid) { m_guid = guid; }
    CasSimDescription& GetSimDescription() const { return *m_pSimDesc; }
    void SetSimDescription(CasSimDescription* pCharDesc)
    {
        if (m_pSimDesc)
        {
            SAFE_DELETE(m_pSimDesc);
        }
        m_pSimDesc = pCharDesc;
    }
    void DoStream(ReconBuffer* r, int version);

private:
    int m_guid;
    CasSimDescription* m_pSimDesc;
};

bool ObjSelResIDLessThan(ObjSelector* a, ObjSelector* b);
extern const char* gTemplatePersonName;
extern const char* gTemplatePetName;

#endif

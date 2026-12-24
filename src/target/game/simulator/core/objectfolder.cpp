#include "target/game/simulator/core/objectfolder.h"
#include "common/base/core/e_debug.h"
#include "target/game/simulator/utility/thashlist.h"
#include <EASTL/internal/hashtable.h>
#include <EASTL/hash_map.h>
#include "target/game/simulator/utility/filelist.h"
#include "target/game/simulator/core/xlingo.h"
#include "target/game/simulator/core/behavior.h"
#include "target/game/simulator/utility/ctgmicrotimer.h"
#include "target/game/simulator/core/objecttypeattributes.h"
#include "target/game/simulator/core/namespaceselector.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/core/objfntable.h"
#include "target/game/simulator/core/quickresfile.h"
#include "target/game/simulator/core/stubobject.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/animtable.h"
#include "target/game/simulator/core/catalogresource.h"
#include "target/game/simulator/core/commander.h"
#include "target/game/simulator/core/recon.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "target/game/simulator/objectdata/objectdataid.h"
#include "target/game/simulator/objectdata/ismartdatafactory.h"
#include "target/game/simulator/utility/bstring2.h"
#include "target/game/cas/cassimdescription.h"
#include "target/game/global.h"
#include "target/game/esim.h"
#include "target/game/relationshiptable.h"
#include "target/game/simulator/core/nghresfile.h"
#include "target/game/simulator/core/itreetableentry.h"
#include "common/engine/core/e_app.h"
#include <EASTL/sort.h>
#include <EASTL/algorithm.h>
#include "common/engine/resource/resfile.h"
#include "common/engine/resource/globalresfile.h"
#include "common/engine/resource/e_rquickdata.h"
#include "common/engine/resource/rumbledataelement.h"
#include "common/engine/manager/e_quickdataman.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/base/core/wcharutil.h"
#include "target/game/simulator/core/globalconstantsclient.h"
#include "target/game/assets/quickdatas.h"
#include "common/base/e_standard_macros.h"
#include "target/game/simulator/core/skilllookup.h"

const char* gTemplatePersonName = "templateperson";
const char* gTemplatePetName = "templatepet";
unsigned int ObjectFolder::fGlobalFileID = 0xFFFFFFFF;
bool gTraceDataLoading = false;

static void ConvertToBackslash(StringBuffer& str)
{
    int len = str.length();
    for (int i = 0; i < len; i++)
    {
        if (str.buffer()[i] == '/')
        {
            str.buffer()[i] = '\\';
        }
    }
}

GlobalConstantsClient::GlobalConstantsClient(short id) : fID(id) {}

unsigned int GlobalConstantsClient::GetFileID() { return ObjectFolder::GetGlobNamespaceID(); }

signed short GlobalConstantsClient::GetID() { return fID; }

void ObjectSaveTypeTable::DoStream(ReconBuffer* r, int version)
{
    short type;
    short objectType;
    int guid;
    int initTreeVersion = 0;
    int mainTreeVersion = 0;

    if (!r->IsReading())
    {
        HashList<ObjSelector, int, 256>& selectors = fFolder->fSelectors;
        HashIterator<ObjSelector, int, 256> it;
        HashIterator<ObjSelector, int, 256> end = selectors.end();
        it = selectors.begin();
        for (; it != end; ++it)
        {
            ObjSelector* i = *it;
            if (i->f_SaveType == 0)
            {
                continue;
            }

            type = i->f_SaveType;
            guid = i->GetGUID();
            initTreeVersion = i->GetInitTreeVersion();
            mainTreeVersion = i->GetMainTreeVersion();
            objectType = i->GetDefinition()->type;

            BString tempStr;
            const ObjDefinition* def = i->GetDefinition();
            if (def->IsSingleTile() || def->IsMasterObject())
            {
                tempStr.assignDebug(i->GetSelectorCatalogResource()->GetName());
            }

            r->Recon32(&guid, 1);
            r->Recon32(&initTreeVersion, 1);
            r->Recon32(&mainTreeVersion, 1);
            r->Recon16(&type, 1);
            r->Recon16(&objectType, 1);
            r->ReconString(tempStr);
        }

        guid = 0;
        r->Recon32(&guid, 1);
    }
    else
    {
        r->Recon32(&guid, 1);
        while (guid != 0)
        {
            if (version > 0)
            {
                r->Recon32(&initTreeVersion, 1);
                r->Recon32(&mainTreeVersion, 1);
            }

            r->Recon16(&type, 1);
            if (version > 1)
            {
                r->Recon16(&objectType, 1);
            }
            else
            {
                objectType = -1;
            }

            BString tempStr;
            r->ReconString(tempStr);

            ObjSelector* sel = fFolder->GetSelectorByGUID(guid);
            if (sel == NULL)
            {
                if (objectType == kObjTypePerson)
                {
                    fFolder->fDeadPeopleGuids.push_back(type);
                }
            }
            else
            {
                sel->f_SaveType = type;
                if (version > 0)
                {
                    sel->SetNeedsReset(sel->GetInitTreeVersion() != initTreeVersion ||
                                       sel->GetMainTreeVersion() != mainTreeVersion);
                }
                else
                {
                    sel->SetNeedsReset(sel->GetIsPerson());
                }

                fFolder->forceDataPreload(sel, true);
            }

            r->Recon32(&guid, 1);
        }
    }
}

ObjectFolder::ObjectFolder()
    : fInitialized(false)
    , fQuickFileList(NULL)
    , fGlobalFile(NULL)
    , fSkipDisabled(true)
    , m_pObjectData(NULL)
    , m_pCreateSimData(NULL)
    , mGlobalUserResFileID(0xFFFFFFFF)
    , mGlobalPetResFileID(0xFFFFFFFF)
    , m_fLastResID(0)
    , mpFileList(NULL)
{
}

ObjectFolder::~ObjectFolder() { Destroy(); }

int ObjectFolder::CountSelectors() { return fSelectors.size(); }

ObjSelector* ObjectFolder::GetSelectorByGUID(int guid) { return fSelectors.findItem(guid); }

ObjSelector* ObjectFolder::GetNextSelector(ObjSelector* pSel)
{
    if (pSel)
    {
        HashIterator<ObjSelector, int, 256> it = fSelectors.find(pSel->GetGUID());
        ++it;
        pSel = *it;
    }
    else
    {
        HashIterator<ObjSelector, int, 256> it = fSelectors.begin();
        pSel = *it;
    }

    return pSel;
}

ObjSelector* ObjectFolder::GetSubTileSelector(ObjSelector* original, int x, int y, int levelOff)
{
    ObjSelector* subsel = NULL;
    if (x < 0 || y < 0)
    {
        return NULL;
    }

    signed short xycoord = ObjDefinition::GetSubIndex(x, y);
    const ObjDefinition* header = original->GetDefinition();
    signed short masterID = header->masterID;
    if (header->IsSingleTile())
    {
        return NULL;
    }

    while ((subsel = GetNextSelector(subsel)) != NULL)
    {
        if (!subsel->TestFromSameFile(original))
        {
            continue;
        }

        header = subsel->GetDefinition();
        if (header->masterID == masterID && header->subIndex == xycoord && header->levelOffset == levelOff)
        {
            return subsel;
        }
    }

    return NULL;
}

ObjSelector* ObjectFolder::GetLeadSelector(ObjSelector* original)
{
    const ObjDefinition* header = original->GetDefinition();
    if (header->IsSingleTile())
    {
        return NULL;
    }

    signed short masterID = header->masterID;
    ObjSelector* subsel = NULL;
    while ((subsel = GetNextSelector(subsel)) != NULL)
    {
        if (!subsel->TestFromSameFile(original))
        {
            continue;
        }

        header = subsel->GetDefinition();
        if (header->masterID == masterID && header->leadObject != 0)
        {
            return subsel;
        }
    }

    return GetSubTileSelector(original, 0, 0, 0);
}

ObjSelector* ObjectFolder::GetNthSubSelector(ObjSelector* original, int n)
{
    ObjSelector* subsel = NULL;
    const ObjDefinition* header = original->GetDefinition();
    signed short masterID = header->masterID;
    if (header->IsSingleTile())
    {
        return NULL;
    }

    while ((subsel = GetNextSelector(subsel)) != NULL)
    {
        if (!subsel->TestFromSameFile(original))
        {
            continue;
        }

        header = subsel->GetDefinition();
        if (header->masterID != masterID || header->IsMasterObject())
        {
            continue;
        }

        if (n == 0)
        {
            return subsel;
        }

        n--;
    }

    return NULL;
}

int ObjectFolder::GetSubSelectorGUIDs(ObjSelector* original, eastl::vector<int, eastl::allocator>& guids)
{
    ObjSelector* subsel = NULL;
    const ObjDefinition* header = original->GetDefinition();
    signed short masterID = header->masterID;
    if (header->IsSingleTile())
    {
        return 0;
    }

    while ((subsel = GetNextSelector(subsel)) != NULL)
    {
        if (!subsel->TestFromSameFile(original))
        {
            continue;
        }

        header = subsel->GetDefinition();
        if (header->masterID == masterID && !header->IsMasterObject())
        {
            guids.push_back(header->guid);
        }
    }

    return guids.size();
}

ObjSelector* ObjectFolder::GetMasterSelector(ObjSelector* original)
{
    ObjSelector* masterSel = NULL;
    const ObjDefinition* header = original->GetDefinition();
    signed short masterID = header->masterID;
    if (header->IsSingleTile())
    {
        return original;
    }

    while ((masterSel = GetNextSelector(masterSel)) != NULL)
    {
        if (!masterSel->TestFromSameFile(original))
        {
            continue;
        }

        header = masterSel->GetDefinition();
        if (header->masterID == masterID && header->IsMasterObject())
        {
            return masterSel;
        }
    }

    return original;
}

void ObjectFolder::Init(const char* scenPath, bool skipDisabled)
{
    fQuickFileList = new QuickFileAllocator;
    fSkipDisabled = skipDisabled;

    fPath.copy(scenPath);
    fObjPath.copy(fPath);
    fObjPath.append("gamedata/objects/", -1);
    ConvertToBackslash(fPath);
    ConvertToBackslash(fObjPath);

    LoadDatabase();
    InitSkillLookup();
    for (HashIterator<ObjSelector, int, 256> i = fSelectors.begin(); i != fSelectors.end(); ++i)
    {
        ObjSelector* cur = *i;
        int guid = cur->GetGUID();
        AddNewGuid(guid);
    }

    fInitialized = true;
    GlobalDispatch(kCommandObjectFolderChanged, 0);
}

void ObjectFolder::Destroy()
{
    DestroySkillLookup();

    {
        HashIterator<ObjSelector, int, 256> it;
        HashIterator<ObjSelector, int, 256> end = fSelectors.end();
        for (it = fSelectors.begin(); it != end;)
        {
            ObjSelector* sel = *it;
            ++it;
            fSelectors.removeNode(sel);
            DestroySelector(sel);
        }
    }

    if (fGlobalFile)
    {
        if (fQuickFileList)
        {
            fQuickFileList->Release(fGlobalFile);
        }
        fGlobalFile = NULL;
    }

    fObjPath.erase();
    fPath.erase();
    fSelectors.clear();
    if (m_pObjectData)
    {
        m_pObjectData->DelRef();
        m_pObjectData = NULL;
    }
    if (m_pCreateSimData)
    {
        m_pCreateSimData->DelRef();
        m_pCreateSimData = NULL;
    }

    if (fQuickFileList)
    {
        if (fQuickFileList->size())
        {
            FileAllocator<QuickResFile>::const_iterator i;
            for (i = fQuickFileList->begin(); i != fQuickFileList->end(); ++i)
            {
                iResFile* file = (*i).second.file;
                StackString<kMaxPathLength> name;
                file->GetFileName(name);
            }
        }
        SAFE_DELETE(fQuickFileList);
    }

    for (ObjectTypeAttrBlock** i = fTypeAttrBlocks.begin(); i != fTypeAttrBlocks.end(); i++)
    {
        delete *i;
    }
    fTypeAttrBlocks.clear();

    fInitialized = false;
    GlobalDispatch(kCommandObjectFolderChanged, 0);
}

void ObjectFolder::DestroySelector(ObjSelector* sel)
{
    if (sel->fDesiredPreloadState == kDataLoaded)
    {
        GetEORGlobals()->UnloadSelectorData(sel);
    }
    if (sel->fTreeTable)
    {
        sel->fTreeTable = (ITreeTable*)NULL;
    }
    for (int i = 0; i < kNumAnimationTables; i++)
    {
        if (sel->fAnimTables[i])
        {
            AnimTable::DestroyInstance(sel->fAnimTables[i]);
            sel->fAnimTables[i] = NULL;
        }
    }

    if (sel->fObjFile)
    {
        if (fQuickFileList)
        {
            fQuickFileList->Release(sel->fObjFile);
        }
        sel->fObjFile = NULL;
    }
    if (sel->fBehavior)
    {
        SAFE_DELETE(sel->fBehavior);
    }
    if (sel->fLang)
    {
        SAFE_DELETE(sel->fLang);
    }
    if (sel->fCharacterDescription)
    {
        SAFE_DELETE(sel->fCharacterDescription);
    }
    if (sel->fNPCharacter)
    {
        sel->fNPCharacter = NULL;
    }
    if (sel->GetDefinition())
    {
        sel->mObjectDefinition.Reset();
    }
    if (sel->fObjName)
    {
        sel->fObjName = NULL;
    }
    if (sel->fModuleName)
    {
        sel->fModuleName = NULL;
    }
    if (sel->fCatalogResource)
    {
        CatalogResource::DestroyInstance(sel->fCatalogResource);
        sel->fCatalogResource = NULL;
    }
    sel->mpFnTable = (ObjFnTable*)NULL;
    if (sel->fUserName)
    {
        SAFE_DELETE(sel->fUserName);
    }
    if (sel->fUserLastName)
    {
        SAFE_DELETE(sel->fUserLastName);
    }

    sel->DestroyThumbnail();
    delete sel;
}

static const short kUserSelectorDefID = 128;

ObjSelector* ObjectFolder::AddUserSelector(int guid, short resID, bool bIsPet)
{
    if (guid == 0 || GetSelectorByGUID(guid))
    {
        return NULL;
    }

    ObjDefinition* def = new ObjDefinition;
    if (bIsPet)
    {
        *def = *m_TemplatePetDef.GetData();
    }
    else
    {
        *def = *m_TemplateUserDef.GetData();
    }
    def->guid = guid;
    def->resID = resID;

    ObjSelector* sel = new ObjSelector;
    sel->mObjectDefinition.SetOwnDefinition(def);
    sel->fIndex = fSelectors.size();
    sel->fFolder = this;

    iResFile* pResFile;
    if (bIsPet)
    {
        pResFile = GetFileByID(mGlobalPetResFileID);
    }
    else
    {
        pResFile = GetFileByID(mGlobalUserResFileID);
    }
    sel->mpResFileData = pResFile ? pResFile->GetResFileData() : NULL;

    if (bIsPet)
    {
        sel->fNamespaceID = mGlobalPetResFileID;
        sel->fSemiNamespaceID = GetSemiGlobalID(mGlobalPetResFileID);
    }
    else
    {
        sel->fNamespaceID = mGlobalUserResFileID;
        sel->fSemiNamespaceID = GetSemiGlobalID(mGlobalUserResFileID);
    }

    sel->fObjName = "UserDefined";
    if (bIsPet)
    {
        sel->fModuleName = "template_pet";
    }
    else
    {
        sel->fModuleName = "template_person";
    }

    sel->SetDefID(kUserSelectorDefID);
    sel->SetLocation(ObjSelector::kSelectorLocationUserDefined);

    sel->fLang = new XObjLang(sel);
    if (GetSmartDataFactory().CreateObject(kIID_Behavior, ObjectDataID(sel->fNamespaceID, 0), (void**)&sel->fBehavior))
    {
        sel->fBehavior->Init(sel->fLang, sel);
    }

    if (def->numTypeAttributes)
    {
        ObjectTypeAttrBlock* block = new ObjectTypeAttrBlock(def->guid, def->numTypeAttributes);
        fTypeAttrBlocks.push_back(block);
    }

    fSelectors.addNode(sel);
    return sel;
}

unsigned int ObjectFolder::GetSemiGlobalID(unsigned int fileID)
{
    iResFile* pResFile = GetFileByID(fileID);
    if (!pResFile || !pResFile->GetResFileData() || !pResFile->GetResFileData()->semiGlobFile)
    {
        return 0xFFFFFFFF;
    }

    unsigned int semiFileID = 0;
    m_pObjectData->FindRow<ResFile>(pResFile->GetResFileData()->semiGlobFile, NULL, &semiFileID);
    return semiFileID ? semiFileID : 0xFFFFFFFF;
}

bool ObjectFolder::AddSelector(const ObjDefinition* pObjDefinition,
                               const char* pObjName,
                               const char* pModuleName,
                               const ResFile* pResFileData,
                               short defID,
                               const Sim::NPC* pNPCBody)
{
    bool bSkip = pObjDefinition->disabled && fSkipDisabled;
    if (bSkip)
    {
        return false;
    }

    ObjDefinition* def = (ObjDefinition*)pObjDefinition;
    ObjSelector* sel = new ObjSelector;
    sel->mObjectDefinition.SetOwnDefinition(def);
    sel->fIndex = fSelectors.size();
    sel->fFolder = this;
    sel->mpResFileData = pResFileData;
    sel->fNPCharacter = pNPCBody;
    if (pNPCBody)
    {
        sel->SetUserName(BString2(pNPCBody->name));
    }

    unsigned int fileID = 0;
    if (m_pObjectData->FindRow<ResFile>(pResFileData, NULL, &fileID))
    {
        sel->fNamespaceID = fileID;
    }
    else
    {
        sel->fNamespaceID = 0xFFFFFFFF;
    }

    if (pResFileData->semiGlobFile)
    {
        if (m_pObjectData->FindRow<ResFile>(pResFileData->semiGlobFile, NULL, &fileID))
        {
            sel->fSemiNamespaceID = fileID;
        }
        else
        {
            sel->fSemiNamespaceID = 0xFFFFFFFF;
        }
    }

    sel->fObjName = pObjName;
    sel->fModuleName = pModuleName;
    sel->SetDefID(defID);
    sel->SetLocation(ObjSelector::kSelectorLocationObjectData);

    sel->fLang = new XObjLang(sel);
    if (GetSmartDataFactory().CreateObject(kIID_Behavior, ObjectDataID(sel->fNamespaceID, 0), (void**)&sel->fBehavior))
    {
        sel->fBehavior->Init(sel->fLang, sel);
    }

    int numAttr = pObjDefinition->numTypeAttributes;
    if (numAttr)
    {
        ObjectTypeAttrBlock* block = new ObjectTypeAttrBlock(pObjDefinition->guid, numAttr);
        fTypeAttrBlocks.push_back(block);
    }

    if (!sel->fCharacterDescription)
    {
        sel->mObjectDefinition.Detach();
    }

    fSelectors.addNode(sel);
    return true;
}

void ObjectFolder::OpenResFile(ObjSelector* sel) { sel->fObjFile = fQuickFileList->Get(sel->mpResFileData); }

void ObjectFolder::LoadDatabase()
{
    const ERQTable<ResFile>* pTable;
    const ERQTable<GlobalResFile>* pGlobTable;
    const ERQTable<Sim::NPC>* pNPCTable;
    const GlobalResFile* pGlobResFile;
    const GlobalResFile* pGlobUserResFile;
    const GlobalResFile* pGlobPetResFile;

    _edithtreesetman.AddRefAll();
    m_pObjectData = _quickdataman.AddRef(kQuickData_simsobjects, NULL, 0);
    m_pCreateSimData = _quickdataman.AddRef(kQuickData_createasim, NULL, 0);

    m_pObjectData->GetTable<ResFile>("ResFile", &pTable);
    m_pObjectData->GetTable<GlobalResFile>("GlobalResFile", &pGlobTable);
    m_pCreateSimData->GetTable<Sim::NPC>("Sim::NPC", &pNPCTable);

    const char* pGlobModuleName = "global";
    m_pObjectData->GetRow<GlobalResFile>(pGlobTable, pGlobModuleName, &pGlobResFile);
    pGlobModuleName = gTemplatePersonName;
    m_pObjectData->GetRow<GlobalResFile>(pGlobTable, pGlobModuleName, &pGlobUserResFile);
    ResFile* pGlobalUserResFile = pGlobUserResFile->file;
    pGlobModuleName = gTemplatePetName;
    m_pObjectData->GetRow<GlobalResFile>(pGlobTable, pGlobModuleName, &pGlobPetResFile);
    ResFile* pGlobalPetResFile = pGlobPetResFile->file;

    unsigned int numFiles = pTable->uNumRows;
    fGlobalFile = fQuickFileList->Get(pGlobResFile->file);

    unsigned int fileID = 0;
    m_pObjectData->FindRow<ResFile>(pGlobResFile->file, NULL, &fileID);
    fGlobalFileID = fileID ? fileID : 0xFFFFFFFF;

    fileID = 0;
    m_pObjectData->FindRow<ResFile>(pGlobalUserResFile, NULL, &fileID);
    mGlobalUserResFileID = fileID ? fileID : 0xFFFFFFFF;
    m_pObjectData->FindRow<ResFile>(pGlobalPetResFile, NULL, &fileID);
    mGlobalPetResFileID = fileID ? fileID : 0xFFFFFFFF;

    for (unsigned int i = 0; i < numFiles; i++)
    {
        const ResFile& row = pTable->pData[i];
        int numDefs = row.objDefinition.size();
        const char* pModuleName = pTable->ppRowNames ? (const char*)pTable->ppRowNames[i] : "?";
        const Sim::NPC* pNPCBody = NULL;
        fQuickFileList->Get(&row);
        if (row.pNPCBodyType)
        {
            m_pCreateSimData->GetRow<Sim::NPC>(pNPCTable, row.pNPCBodyType, &pNPCBody);
        }

        for (int j = 0; j < numDefs; j++)
        {
            const ObjDefinition* pDef = row.objDefinition[j];
            const char* pObjectName = NULL;
            m_pObjectData->FindRow<ObjDefinition>(pDef, &pObjectName, NULL);
            if (!pObjectName)
            {
                pObjectName = pModuleName;
            }
            AddSelector(pDef, pObjectName, pModuleName, &row, pDef->resID, pNPCBody);
        }

        if (pGlobalUserResFile == &row)
        {
            E_ASSERT(row.objDefinition.size() > 0);
            m_TemplateUserDef = *row.objDefinition[0];
        }
        else if (pGlobalPetResFile == &row)
        {
            E_ASSERT(row.objDefinition.size() > 0);
            m_TemplatePetDef = *row.objDefinition[0];
        }
    }

    _edithtreesetman.DelRefAll();
}

const RumbleDataElement* ObjectFolder::GetRumbleData(const char* name)
{
    const ERQTable<RumbleDataElement>* pTable;
    const RumbleDataElement* pRumble;
    m_pObjectData->GetTable<RumbleDataElement>("RumbleDataElement", &pTable);
    m_pObjectData->GetRow<RumbleDataElement>(pTable, name, &pRumble);
    return pRumble;
}

void ObjectFolder::ReconSelector(ObjSelector** selector, ReconBuffer* r, bool bUseSaveTypes, int version)
{
    int guid;
    signed short type;

    if (version >= 47 && bUseSaveTypes)
    {
        if (!r->IsReading())
        {
            type = (*selector)->f_SaveType;
            r->Recon16(&type, 1);
            return;
        }

        r->Recon16(&type, 1);
        *selector = NULL;
        if (type >= 0 && type < fSaveTypes.size())
        {
            guid = fSaveTypes[type];
            ObjSelector* mapEntry = fSelectors.findItem(fSaveTypes[type]);
            if (mapEntry)
            {
                *selector = mapEntry;
            }
        }

        if (!*selector)
        {
            int* it = eastl::find(fDeadPeopleGuids.begin(), fDeadPeopleGuids.end(), type);
            if (it != fDeadPeopleGuids.end())
            {
                *selector = GetPlaceholder();
            }
            else
            {
                *selector = GetSelectorByGUID(kGUID_placeholder);
            }
        }

        return;
    }

    if (r->IsWriting() || r->IsCounting())
    {
        guid = (*selector)->GetGUID();
    }
    r->Recon32(&guid, 1);
    if (r->IsReading())
    {
        *selector = GetSelectorByGUID(guid);
    }
}

static const int kGuid16Modulus = 61578;

signed short ObjectFolder::GetGuid16FromGuid(int guid) { return guid % kGuid16Modulus; }

int ObjectFolder::GetGuidFromGuid16(short guid16)
{
    E_ASSERT(m_guid16Map.find(guid16) != m_guid16Map.end());
    return m_guid16Map[guid16];
}

bool ObjectFolder::GuidAlreadyExists(int guid)
{
    signed short guid16 = GetGuid16FromGuid(guid);
    return m_guid16Map.find(guid16) != m_guid16Map.end();
}

void ObjectFolder::AddNewGuid(int guid)
{
    signed short guid16 = GetGuid16FromGuid(guid);
    E_ASSERT(m_guid16Map.find(guid16) == m_guid16Map.end());
    m_guid16Map[guid16] = guid;
}

void ObjectFolder::ReconBehavior(Behavior** behavior, ReconBuffer* r, int version)
{
    signed short type;

    if (version >= 47)
    {
        if (!r->IsReading())
        {
            ObjSelector* sel = NULL;
            XObjLang* language = (XObjLang*)(*behavior)->GetLanguage();
            if (language)
            {
                sel = language->GetSelector();
            }

            type = sel->f_SaveType;
            r->Recon16(&type, 1);
            return;
        }

        r->Recon16(&type, 1);
        *behavior = NULL;
        if (type >= 0 && (unsigned short)type < fSaveTypes.size())
        {
            ObjSelector* mapEntry = fSelectors.findItem(fSaveTypes[type]);
            if (mapEntry)
            {
                *behavior = mapEntry->GetBehavior();
            }
        }

        return;
    }

    E_ASSERT(r->IsReading());
    int guid;
    r->Recon32(&guid, 1);

    ObjSelector* selector = GetSelectorByGUID(guid);
    if (selector)
    {
        *behavior = selector->fBehavior;
    }
    else
    {
        *behavior = NULL;
    }
}

iResFile* ObjectFolder::GetFileByName(const char* name)
{
    const ERQTable<ResFile>* pTable;
    const ResFile* pResFileData;
    m_pObjectData->GetTable<ResFile>("ResFile", &pTable);
    m_pObjectData->GetRow<ResFile>(pTable, name, &pResFileData);
    if (!pResFileData)
    {
        return NULL;
    }

    return fQuickFileList->Get(pResFileData);
}

iResFile* ObjectFolder::GetFileByID(unsigned int fileID)
{
    if (fileID == 0xFFFFFFFF)
    {
        return NULL;
    }
    if (fileID == fGlobalFileID)
    {
        return fGlobalFile;
    }

    const ERQTable<ResFile>* pTable;
    m_pObjectData->GetTable<ResFile>("ResFile", &pTable);
    const ResFile* pResFileData = &pTable->pData[fileID];
    QuickResFile* pQuickResFile = fQuickFileList->Get(pResFileData);
    return pQuickResFile;
}

void ObjectFolder::LoadUserData(iResFile* file)
{
    int iCount = file->Count('User');
    m_fLastResID = 0;

    for (int i = 0; i < iCount; i++)
    {
        Memory::HandleNode* handle = file->GetByIndex('User', i + 1, NULL);
        if (!handle)
        {
            continue;
        }

        signed short resID;
        file->GetID(handle, &resID);
        m_fLastResID = resID > m_fLastResID ? resID : m_fLastResID;

        UserDataSaveLoad userData;
        ReconLoadObject(&userData, handle, 'User', NULL);

        ObjSelector* sel = AddUserSelector(userData.GetGUID(), resID, false);
        if (sel)
        {
            const RelationshipTable* pRelTab = _globals.GetRelationshipTableRow(userData.GetGUID());
            if (pRelTab)
            {
                sel->SetUserName(BString2(pRelTab->firstName));
                sel->SetUserLastName(BString2(pRelTab->lastName));
            }
            else
            {
                sel->SetUserName(BString2(userData.GetSimDescription().m_firstName));
                sel->SetUserLastName(BString2(userData.GetSimDescription().m_lastName));
            }

            sel->fCharacterDescription = new CasSimDescription(userData.GetSimDescription());
            if (_pApp->GetGameState() == GAME_STATE_CLIENT)
            {
                continue;
            }
        }
    }
}

void ObjectFolder::SaveUserData(iResFile* file)
{
    HashIterator<ObjSelector, int, 256> iter;
    eastl::vector<ObjSelector*> userList;

    for (iter = fSelectors.begin(); iter != fSelectors.end(); ++iter)
    {
        ObjSelector* sel = *iter;
        if (sel->FromUserObject())
        {
            userList.push_back(sel);
        }
    }

    eastl::sort(userList.begin(), userList.end(), ObjSelResIDLessThan);
    int iSize = userList.size();
    int resID = 1;
    for (int i = 0; i < iSize; i++)
    {
        ObjSelector* sel = userList[i];
        UserDataSaveLoad userData;
        ThumbnailLoader thumb(sel);

        userData.SetGUID(sel->GetGUID());
        CasSimDescription* pNonCostumedCharDesc = sel->GetNonCostumedSimDescription();
        if (pNonCostumedCharDesc)
        {
            userData.GetSimDescription().CopyFrom(*pNonCostumedCharDesc);
        }
        ReconSaveObject(&userData, file, 'User', resID, Globs::iSaveFileVersion);

        unsigned int guid = sel->GetGUID();
        if (userData.GetSimDescription().m_nThumbnailIndex != CasSimDescription::kINVALID_THUMBNAIL_INDEX)
        {
            int err =
                ReconSaveObject(&thumb, file, 'thmb',
                                GetNghResFile()->GetResIDFromThumbID(userData.GetSimDescription().m_nThumbnailIndex),
                                Globs::iSaveFileVersion);
            if (err == 0)
            {
                GetNghResFile()->StoreThumbGUID(userData.GetSimDescription().m_nThumbnailIndex, guid);
            }
        }
        resID++;
    }
}

bool ObjSelResIDLessThan(ObjSelector* a, ObjSelector* b)
{ return a->GetDefinition()->resID < b->GetDefinition()->resID; }

ObjSelector* ObjectFolder::CreateNewUserSelector(bool bIsPet)
{
    int guid = StubObject::MakeNewGUID();
    signed short resID = ++m_fLastResID;
    ObjSelector* result = AddUserSelector(guid, resID, bIsPet);
    result->fCharacterDescription = new CasSimDescription(false);
    return result;
}

bool ObjectFolder::RemoveSelector(ObjSelector* sel)
{
    int guid = sel->GetGUID();
    ObjSelector* guidEntry = fSelectors.findItem(guid);
    if (guidEntry)
    {
        GlobalDispatch(kCommandSelectorRemoved, guid);
        GlobalDispatch(kCommandObjectFolderChanged, 0);
        fSelectors.removeNode(sel);
        DestroySelector(sel);
    }

    return false;
}

bool ObjectFolder::ForceDataPreload(ObjSelector* objSel, bool bWait)
{
    bool result = true;
    if (objSel)
    {
        if (!objSel->GetDefinition()->pResData)
        {
            signed short masterID = objSel->GetDefinition()->masterID;
            for (ObjSelector* pSel = GetNextSelector(NULL); pSel; pSel = GetNextSelector(pSel))
            {
                if (pSel->GetDefinition()->masterID == masterID && pSel->GetDefinition()->pResData &&
                    pSel->TestFromSameFile(objSel))
                {
                    forceDataPreload(pSel, bWait);
                    if (pSel->fActualPreloadState != kDataLoaded)
                    {
                        result = false;
                    }
                }
            }
        }
        else
        {
            forceDataPreload(objSel, bWait);
            if (objSel->fActualPreloadState != kDataLoaded)
            {
                result = false;
            }
        }
    }

    return result;
}

void ObjectFolder::forceDataPreload(ObjSelector* sel, bool bWait)
{
    if (sel->fDesiredPreloadState == kNotLoaded)
    {
        GetEORGlobals()->LoadSelectorData(sel, bWait);
        if (!sel->fFile)
        {
            OpenResFile(sel);
        }
    }
}

void ObjectFolder::CreatingInstance(ObjSelector* sel)
{
    if (sel->fActualPreloadState != kDataLoaded && sel->GetDefinition()->pResData)
    {
        forceDataPreload(sel, true);
    }
    sel->fInstanceCount++;
}

void ObjectFolder::DeletingInstance(ObjSelector* sel)
{
    if (--sel->fInstanceCount == 0)
    {
        UnloadData(sel);
    }
}

void ObjectFolder::CreatingResFile(iResFile*) {}

void ObjectFolder::DeletingResFile(iResFile*) {}

inline ObjectSaveTypeTable::ObjectSaveTypeTable(ObjectFolder* folder) : fFolder(folder) {}

void ObjectFolder::PrepareForModuleLoad(iResFile* file)
{
    signed short type = 0;
    HashIterator<ObjSelector, int, 256> i;
    for (i = fSelectors.begin(); i != fSelectors.end(); ++i)
    {
        (*i)->f_SaveType = type;
    }

    fDeadPeopleGuids.clear();
    ObjectSaveTypeTable ott(this);
    ReconLoadObject(&ott, file, 'objt', 0, NULL);

    fSaveTypes.clear();
    fSaveTypes.push_back(0);
    for (i = fSelectors.begin(); i != fSelectors.end(); ++i)
    {
        while ((unsigned short)(*i)->f_SaveType >= fSaveTypes.size())
        {
            fSaveTypes.push_back(0);
        }
        fSaveTypes[(*i)->f_SaveType] = (*i)->GetGUID();
    }
}

void ObjectFolder::PrepareForModuleSave(iResFile* file)
{
    signed short type = 1;
    fSaveTypes.clear();
    fSaveTypes.push_back(0);

    HashIterator<ObjSelector, int, 256> i;
    for (i = fSelectors.begin(); i != fSelectors.end(); ++i)
    {
        if ((*i)->fInstanceCount > 0)
        {
            (*i)->f_SaveType = type++;
            fSaveTypes.push_back((*i)->GetGUID());
        }
        else
        {
            (*i)->f_SaveType = 0;
        }
    }

    ObjectSaveTypeTable ott(this);
    ReconSaveObject(&ott, file, 'objt', 0, 2);
}

ObjSelector* ObjectFolder::GetPlaceholder() { return GetSelectorByGUID(kGUID_template_person); }

void ObjectFolder::FreeUnusedData()
{
    CTGMicroTimer timer;
    timer.Start();

    HashIterator<ObjSelector, int, 256> i;
    for (i = fSelectors.begin(); i != fSelectors.end(); ++i)
    {
        ObjSelector* sel = *i;
        if (sel->fInstanceCount == 0 && !sel->FromUserObject())
        {
            UnloadData(sel);
        }
    }

    timer.Stop();
}

void ObjectFolder::DeleteUserSelectors()
{
    HashIterator<ObjSelector, int, 256> i;
    eastl::vector<ObjSelector*> killList;
    for (i = fSelectors.begin(); i != fSelectors.end(); ++i)
    {
        ObjSelector* sel = *i;
        if (sel->FromUserObject())
        {
            killList.push_back(sel);
        }
    }

    int iSize = killList.size();
    for (int i = 0; i < iSize; i++)
    {
        fSelectors.removeNode(killList[i]);
        DestroySelector(killList[i]);
    }
}

void ObjectFolder::DeleteSelectorAnimLists()
{
    HashIterator<ObjSelector, int, 256> i;
    for (i = fSelectors.begin(); i != fSelectors.end(); ++i)
    {
        ObjSelector* sel = *i;
        for (int i = 0; i < kNumAnimationTables; i++)
        {
            if (sel->fAnimTables[i])
            {
                AnimTable::DestroyInstance(sel->fAnimTables[i]);
                sel->fAnimTables[i] = NULL;
            }
        }
    }
}

void ObjectFolder::UnloadData(ObjSelector* sel)
{
    if (sel->fTreeTable)
    {
        sel->fTreeTable = (ITreeTable*)NULL;
    }
    if (sel->fCatalogResource)
    {
        CatalogResource::DestroyInstance(sel->fCatalogResource);
        sel->fCatalogResource = NULL;
    }
    sel->mpFnTable = (ObjFnTable*)NULL;

    if (sel->fObjFile && fQuickFileList)
    {
        fQuickFileList->Release(sel->fObjFile);
    }
    sel->fObjFile = NULL;

    if (sel->fDesiredPreloadState == kDataLoaded)
    {
        GetEORGlobals()->UnloadSelectorData(sel);
    }
}

ObjectTypeAttrBlock* ObjectFolder::GetTypeAttrBlock(int guid)
{
    for (ObjectTypeAttrBlock** i = fTypeAttrBlocks.begin(); i != fTypeAttrBlocks.end(); i++)
    {
        if ((*i)->GetGUID() == guid)
        {
            return *i;
        }
    }
    return NULL;
}

int ObjectFolder::Save(iResFile* file) { return ReconSaveObject(this, file, 'TATT', 1, 0); }

int ObjectFolder::Load(iResFile* file) { return ReconLoadObject(this, file, 'TATT', 1, NULL); }

void ObjectFolder::DoStream(ReconBuffer* rb, int version)
{
    bool compress = true;
    rb->ReconBool(&compress);
    if (compress)
    {
        rb->EnableCompression();
    }

    int count = fTypeAttrBlocks.size();
    int newCount = count;
    rb->ReconInt(&newCount, 1);
    unsigned short actualAttributes = 0;

    for (int i = 0; i < newCount; i++)
    {
        int guid = 0;
        if (!rb->IsReading())
        {
            guid = fTypeAttrBlocks[actualAttributes]->GetGUID();
        }
        rb->Recon32(&guid, 1);

        if (rb->IsReading() && !GetTypeAttrBlock(guid))
        {
            int oldTypeAttributeCount = 0;
            rb->ReconInt(&oldTypeAttributeCount, 1);
            if (oldTypeAttributeCount)
            {
                signed short* pTempBuffer = new signed short[oldTypeAttributeCount];
                rb->Recon16(pTempBuffer, oldTypeAttributeCount);
                delete[] pTempBuffer;
            }
            continue;
        }

        actualAttributes++;
        ObjectTypeAttrBlock* block = GetTypeAttrBlock(guid);
        if (!block)
        {
            continue;
        }

        int currentAttrCount = block->GetNumAttr();
        signed short* attrs = block->GetAttr();
        int attrCount = currentAttrCount;
        rb->ReconInt(&attrCount, 1);
        if (attrCount > currentAttrCount)
        {
            delete[] attrs;
            block->SetNumAttr(attrCount);
            attrs = new signed short[attrCount];
            block->SetAttributeBuffer(attrs);
        }

        rb->Recon16(attrs, attrCount);
        for (int j = attrCount; j < currentAttrCount; j++)
        {
            attrs[j] = 0;
        }
    }
}

void ObjectFolder::ClearTypeAttributes()
{
    for (ObjectTypeAttrBlock** i = fTypeAttrBlocks.begin(); i != fTypeAttrBlocks.end(); i++)
    {
        (*i)->Clear();
    }
}

bool ObjectFolder::DoCommand(short command, int info) { return true; }

void ObjectFolder::GetTreeTable(ObjSelector* sel)
{
    signed short treeTableID = sel->GetEffectiveTreeTableID();
    if (!treeTableID)
    {
        return;
    }

    ObjectDataID dataID(sel->GetNamespaceID(), treeTableID);
    ConsoleAutoRefCount<ITreeTable> pTreeTable;
    GetSmartDataFactory().CreateObject(kIID_ITreeTable, sel->GetNamespaceID(), pTreeTable.AsPPVoidParam());
    if (!pTreeTable)
    {
        return;
    }

    if (pTreeTable->LoadFromDataID(dataID))
    {
        if (sel->fTreeTable)
        {
            return;
        }

        sel->fTreeTable = pTreeTable;
        return;
    }

    dataID.SetNamespaceID(sel->GetSemiNamespaceID());
    if (pTreeTable->LoadFromDataID(dataID))
    {
        if (sel->fTreeTable)
        {
            return;
        }

        sel->fTreeTable = pTreeTable;
        int entryCount = pTreeTable->CountEntries();
        const ITreeTable* pConstTreeTable = pTreeTable;
        for (int i = 0; i < entryCount; i++)
        {
            const ITreeTableEntry* pEntry = pConstTreeTable->GetNthEntry(i);
            if (!pEntry)
            {
                continue;
            }

            int adCount = pEntry->CountAds();
            for (int j = 0; j < adCount; j++)
            {
                E_ASSERT(pEntry->GetAd(j));
            }
        }

        return;
    }
}

bool ObjectFolder::HasTreeTable(int guid)
{
    ObjSelector* sel = GetSelectorByGUID(guid);
    return sel && sel->fTreeTable;
}

void ObjectFolder::ClearAllCaches()
{
    FlushNamespaceCaches();
    HashIterator<ObjSelector, int, 256> it;
    for (it = fSelectors.begin(); it != fSelectors.end(); ++it)
    {
        ObjSelector* pSelector = *it;
        pSelector->ResetAnimTables();
        pSelector->fTreeTable = (ITreeTable*)NULL;
        pSelector->mpFnTable = (ObjFnTable*)NULL;
    }
}

void UserDataSaveLoad::DoStream(ReconBuffer* r, int version)
{
    r->Recon32(&m_guid, 1);
    if (r->IsReading())
    {
        short tempDescId = CasSimDescription::StreamReadUniqueIdentifier(r, version);
        if (tempDescId == CasSimDescription::sCharDescDefaultUniqueIdentifier)
        {
            GetSimDescription().DoStream(r, version, false);
        }
    }
    else if (r->IsWriting() || r->IsCounting())
    {
        GetSimDescription().DoStream(r, version, true);
    }
    else
    {
        return;
    }

    if (!r->IsReading())
    {
        return;
    }

    const RelationshipTable* pRelTab = _globals.GetRelationshipTableRow(m_guid);
    if (pRelTab)
    {
        ewcsncpy(m_pSimDesc->m_firstName, pRelTab->firstName, CasSimDescription::kMaxNameLength);
        ewcsncpy(m_pSimDesc->m_lastName, pRelTab->lastName, CasSimDescription::kMaxNameLength);
    }
}

void ObjectFolder::ClearCache(ObjSelector* pSelector)
{
    if (pSelector)
    {
        pSelector->ResetAnimTables();
        pSelector->fTreeTable = (ITreeTable*)NULL;
        pSelector->mpFnTable = (ObjFnTable*)NULL;
    }
}

NamespaceSelector* ObjectFolder::GetNamespaceSelector(unsigned int id)
{
    if (id == -1)
    {
        return NULL;
    }

    eastl::map<unsigned int, NamespaceSelector, eastl::less<unsigned int>, eastl::allocator>::iterator it;
    it = m_namespaceSels.find(id);
    if (it != m_namespaceSels.end())
    {
        return &(*it).second;
    }

    m_namespaceSels[id] = NamespaceSelector(id);
    return &m_namespaceSels[id];
}

bool ObjectFolder::IsNamespaceCached(unsigned int id)
{
    if (id == -1)
    {
        return false;
    }
    return m_namespaceSels.find(id) != m_namespaceSels.end();
}

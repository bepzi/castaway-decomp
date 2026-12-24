#include "common/engine/resource/e_rshader.h"
#include "common/engine/resource/e_rtexture.h"
#include "target/game/simulator/core/objselector.h"
#include "common/base/core/e_debug.h"
#include "common/base/core/e_string.h"
#include "common/base/core/wcharutil.h"
#include "common/base/core/iconsoleunknown.h"
#include "target/game/simulator/objectdata/objectdataobjdefinition.h"
#include "target/game/simulator/utility/bstring2.h"
#include "common/engine/graphics/e_texture.h"
#include "common/base/core/e_array.h"
#include "common/engine/graphics/e_shader.h"
#include "target/game/simulator/core/treetab.h"
#include "target/game/simulator/core/recon.h"
#include "common/engine/resource/e_resource.h"
#include "target/game/simulator/core/treesim.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "target/game/simulator/utility/stringbuffer.h"
#include "target/game/simulator/core/objecttypeattributes.h"
#include "common/base/core/bitflags.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/behavior.h"
#include "target/game/simulator/core/catalogresource.h"
#include "target/game/simulator/core/objfntable.h"
#include "target/game/simulator/core/animtable.h"
#include "target/game/simulator/core/nghresfile.h"
#include "target/game/simulator/core/person.h"
#include "target/game/simulator/core/quickresfile.h"
#include "target/game/level/e_bitarray2d.h"
#include "target/game/global.h"
#include "target/game/esim.h"
#include "target/game/relationshiptable.h"
#include "target/game/cas/cassimdescription.h"
#include "common/engine/graphics/e_texturedef.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/utility/textureutils.h"
#include <string.h>
#include "target/game/simulator/core/sndevthitpatch.h"
#include "target/game/simulator/objectdata/resourceids.h"
#include "common/base/e_standard_macros.h"
#include "target/game/simulator/utility/fileutils.h"

class TArrayERSoundEventAllocator;

enum RatingSkillFlag
{
    kRatingSkillFlagCooking = 1 << 0,
    kRatingSkillFlagMechanical = 1 << 1,
    kRatingSkillFlagLogic = 1 << 2,
    kRatingSkillFlagBody = 1 << 3,
    kRatingSkillFlagCreativity = 1 << 4,
    kRatingSkillFlagCharisma = 1 << 5,
    kRatingSkillFlagCleaning = 1 << 6
};

static const int kBytesPerPaletteEntry = 4;
static const int kPs2OpaqueAlpha = 0x80;
static const int kWordsPerRow = ThumbNailImageFormat::kImageSize / sizeof(unsigned int);

ObjSelector::ObjSelector()
    : fFile(NULL)
    , fNamespaceID(-1)
    , fSemiNamespaceID(-1)
    , fBehavior(NULL)
    , fLang(NULL)
    , fTreeTable(NULL)
    , fFolder(NULL)
    , mpResFileData(NULL)
    , fMaster(NULL)
    , mpFnTable(NULL)
    , fInstanceCount(0)
    , f_SaveType(0)
    , fIndex(-1)
    , fInitTreeVersion(-1)
    , fMainTreeVersion(-1)
    , fFlags(0)
    , fCatalogResource(NULL)
    , fUserName(NULL)
    , fUserLastName(NULL)
    , fCharacterDescription(NULL)
    , fNPCharacter(NULL)
    , fThumbnailShader(NULL)
    , fSimulatorPerson(NULL)
    , fDesiredPreloadState(kNotLoaded)
    , fActualPreloadState(kNotLoaded)
    , pNextHash(NULL)
{
    SetDefID(-1);
    for (int i = 0; i < kNumAnimationTables; i++)
    {
        fAnimTables[i] = NULL;
        fSemiAnimTables[i] = NULL;
    }
}

ObjSelector::~ObjSelector() { mpFnTable = NULL; }

bool ObjSelector::IsPreloaded() const
{
    bool result = false;
    if (fActualPreloadState == kDataLoaded || GetDefinition()->pResData == NULL)
    {
        result = true;
    }

    if (GetDefinition()->pResData == NULL)
    {
        ObjectFolder* const pFolder = GetObjectFolder();
        signed short masterID = GetDefinition()->masterID;

        for (ObjSelector* pSel = pFolder->GetNextSelector(NULL); pSel && result; pSel = pFolder->GetNextSelector(pSel))
        {
            if (pSel->GetDefinition()->masterID == masterID && pSel->GetDefinition()->pResData != NULL &&
                pSel->TestFromSameFile(this) && pSel->fActualPreloadState != kDataLoaded)
            {
                result = false;
            }
        }
    }

    return result;
}

bool ObjSelector::ForceDataPreload(bool bWait) { return GetObjectFolder()->ForceDataPreload(this, bWait); }

iResFile* ObjSelector::loadFile()
{
    fFolder->OpenResFile(this);
    return fFile;
}

signed short ObjSelector::GetEffectiveTreeTableID()
{
    const ObjDefinition* def = GetDefinition();
    if (def->treeTableID >= 0)
    {
        return def->treeTableID;
    }
    if (def->treeTableID == -1)
    {
        ObjSelector* master = GetMasterSelector();
        return master->GetDefinition()->treeTableID;
    }

    return 0;
}

bool ObjSelector::TestFromSameFile(const ObjSelector* other) const
{ return GetNamespaceID() == other->GetNamespaceID(); }

ObjSelector* ObjSelector::GetMasterSelector()
{
    if (!fMaster)
    {
        fMaster = fFolder->GetMasterSelector(this);
    }
    return fMaster;
}

ObjSelector* ObjSelector::GetNthSubSelector(int n) { return GetObjectFolder()->GetNthSubSelector(this, n); }

int ObjSelector::GetGUID() const
{
    int guid = GetDefinition()->guid;
    return guid;
}

ELocString ObjSelector::GetSelectorCatalogName()
{
    ObjSelector* master = GetMasterSelector();
    CatalogResource* cr = master->GetSelectorCatalogResource();
    return cr->GetName();
}

ELocString ObjSelector::GetSelectorCatalogDescription()
{
    ObjSelector* master = GetMasterSelector();
    CatalogResource* cr = master->GetSelectorCatalogResource();
    return cr->GetDescription();
}

ELocString ObjSelector::GetSelectorCatalogShortName()
{
    ObjSelector* master = GetMasterSelector();
    CatalogResource* cr = master->GetSelectorCatalogResource();
    return cr->GetShortName();
}

const BString2& ObjSelector::GetUserName() const
{
    if (fUserName)
    {
        return *fUserName;
    }
    static BString2 empty;
    return empty;
}

void ObjSelector::SetUserName(const BString2& newName)
{
    if (!fUserName)
    {
        fUserName = new BString2;
    }
    *fUserName = newName;
}

const BString2& ObjSelector::GetUserLastName() const
{
    if (fUserLastName)
    {
        return *fUserLastName;
    }
    static BString2 empty;
    return empty;
}

void ObjSelector::SetUserLastName(const BString2& newLastName)
{
    if (!fUserLastName)
    {
        fUserLastName = new BString2;
    }
    *fUserLastName = newLastName;
}

void ObjSelector::GetUserFullName(BString2& outString)
{
    outString = GetUserName();
    if (fUserLastName)
    {
        outString.append((const unsigned short*)L" ");
        outString.append(fUserLastName->c_str());
    }
}

int ObjSelector::GetNpcShaderId(int guid, CasSimDescription* pDesc, bool preferLarge)
{
    if (!preferLarge && pDesc && pDesc->m_nThumbnailIndex != CasSimDescription::kINVALID_THUMBNAIL_INDEX)
    {
        return 0;
    }

    const RelationshipTable* relTableRow = _globals.GetRelationshipTableRow(guid);
    if (!relTableRow)
    {
        return 0;
    }

    if (preferLarge && relTableRow->largeHead)
    {
        return relTableRow->largeHead;
    }

    return relTableRow->smallHead;
}

void ResetResources(EShader* pShader,
                    TArray<TArray<SndEvtHitPatch, TArrayERSoundEventAllocator>, TArrayERSoundEventAllocator>& hitlists,
                    ETexture* pTexture)
{
    E_ASSERT(pShader->GetName());
    int numLists = hitlists.GetSize();
    for (int i = 0; i < numLists; i++)
    {
        TArray<SndEvtHitPatch, TArrayERSoundEventAllocator>& list = hitlists[i];
        int numPatches = list.GetSize();
        for (int j = 0; j < numPatches; j++)
        {
            list[j].m_musicID = 0;
        }
    }

    if (pTexture->GetPaletteSize())
    {
        pTexture->ClearTileFlags();
    }
}

bool ObjSelector::GetLargeThumbnail(ERShader** ppShader)
{
    int npcShaderId = GetNpcShaderId(GetGUID(), fCharacterDescription, true);
    if (npcShaderId)
    {
        ERShader* pShader = _shaderman.AddRef(npcShaderId, NULL, 0);
        if (pShader)
        {
            if (pShader->GetShader() && pShader->GetShader()->GetTexture(0))
            {
                *ppShader = pShader;
                return true;
            }
            pShader->DelRef();
        }
    }

    return GetThumbnail(ppShader);
}

bool ObjSelector::GetThumbnail(ERShader** ppShader)
{
    int npcShaderId;
    if (!fThumbnailShader && fNPCharacter)
    {
        npcShaderId = fNPCharacter->thumbnail;
        if (npcShaderId)
        {
            fThumbnailShader = _shaderman.AddRef(npcShaderId, NULL, 0);
        }
    }
    else if (!fThumbnailShader && fCharacterDescription)
    {
        npcShaderId = GetNpcShaderId(GetGUID(), fCharacterDescription, false);
        if (npcShaderId)
        {
            fThumbnailShader = _shaderman.AddRef(npcShaderId, NULL, 0);
            if (!fThumbnailShader || !fThumbnailShader->GetShader() || !fThumbnailShader->GetShader()->GetTexture(0))
            {
                GetName();
            }
            else
            {
                ETexture* texture = fThumbnailShader->GetShader()->GetTexture(0);
                E_ASSERT(fThumbnailShader->GetShader()->GetName());
                if (texture->GetPaletteSize() == ThumbNailImageFormat::kNumPaletteEntries &&
                    texture->GetXSize() == ThumbNailImageFormat::kImageSize)
                {
                    E_ASSERT(texture->GetYSize());
                }
            }
        }
        else
        {
            unsigned short resID = GetNghResFile()->GetResIDFromThumbGUID(GetGUID());
            Memory::HandleNode* handle = NULL;
            if (resID)
            {
                handle = GetNghResFile()->GetByID('thmb', resID, NULL);
            }

            if (handle)
            {
                ThumbnailLoader thumb(this);
                ReconLoadObject(&thumb, handle, 'thmb', NULL);
            }
            else
            {
                bool bCreateBlankTexture = true;
                cXPerson* pPerson = GetSimulatorPerson();
                if (pPerson)
                {
                    ESim* pSim = pPerson->GetESimPerson();
                    if (pSim && pSim->GetIsModelLoaded())
                    {
                        pSim->CreateThumbnail();
                        bCreateBlankTexture = false;
                    }
                }

                if (bCreateBlankTexture)
                {
                    SetThumbnail(ThumbnailLoader::CreateEmptyThumbnail());
                }
                fThumbnailShader->SetResId(GetGUID());
            }
        }
    }

    if ((*ppShader = fThumbnailShader) != NULL)
    {
        fThumbnailShader->AddRef();
        return true;
    }

    return false;
}

void ObjSelector::SetThumbnail(ETexture* pTexture)
{
    if (fThumbnailShader && fThumbnailShader->GetShader() && fThumbnailShader->GetShader()->GetTexture(0) == pTexture)
    {
        return;
    }

    if (!fThumbnailShader)
    {
        fThumbnailShader = new ERShader;
    }

    fThumbnailShader->CreateEShaderForTexture(pTexture);
    fThumbnailShader->SetResSize(sizeof(ERShader));
    fThumbnailShader->SetResId(GetGUID());
    fThumbnailShader->GetRTextureForRenderPass(0)->SetResId(GetGUID());
    // POTENTIAL RETAIL BUG: passes the GUID as the size
    fThumbnailShader->GetRTextureForRenderPass(0)->SetResSize(GetGUID());

    _shaderman.AddResource(fThumbnailShader, GetGUID());
}

void ObjSelector::SetThumbnail(ERShader* pShader)
{
    if (!pShader)
    {
        return;
    }

    ERTexture* pSrc = pShader->GetRTextureForRenderPass(0);
    if (!pSrc || !pSrc->m_pTexture)
    {
        return;
    }

    ETextureDef td;
    memcpy(&td, &pSrc->m_pTexture->m_textureDef, sizeof(td));
    td.name = "CopiedThumbnail";

    if (td.xsize == ThumbNailImageFormat::kImageSize && td.ysize == ThumbNailImageFormat::kImageSize &&
        td.bitsPerImagePixel == 8 && td.bitsPerPaletteEntry == 32)
    {
        ETexture* pDest = _pGfx->CreateTexture(td);
        if (!pDest)
        {
            return;
        }

        if (TextureUtils::CopyTexture8To8(pSrc->m_pTexture, pDest))
        {
            SetThumbnail(pDest);
        }
        else
        {
            _pGfx->Destroy(pDest);
        }
    }
}

void ObjSelector::DestroyThumbnail()
{
    if (fThumbnailShader)
    {
        E_ASSERT(fThumbnailShader->GetNumRefs());
    }
    if (fThumbnailShader && fThumbnailShader->GetNumRefs())
    {
        _shaderman.DelRef(fThumbnailShader, EResourceManager::DISABLE_CACHING);
        fThumbnailShader = NULL;
    }
}

int ObjSelector::GetThumbnailGraphicIndex() { return GetDefinition()->thumbnailGraphicIndex; }

void ObjSelector::UpdateThumbnail()
{
    DestroyThumbnail();

    if (fSimulatorPerson)
    {
        ESim* pSim = fSimulatorPerson->GetESimPerson();
        if (pSim && pSim->GetIsModelLoaded())
        {
            pSim->CreateThumbnail();
        }
    }
}

bool ObjSelector::IsThumbnailLoaded()
{
    if (!fThumbnailShader || !fThumbnailShader->GetShader())
    {
        return false;
    }
    return true;
}

bool ObjSelector::HasThumbnail()
{
    if (fThumbnailShader || (fNPCharacter && fNPCharacter->thumbnail))
    {
        return true;
    }
    if (!fCharacterDescription)
    {
        return false;
    }
    if (GetNpcShaderId(GetGUID(), fCharacterDescription, false))
    {
        return true;
    }
    return GetNghResFile()->GetResIDFromThumbGUID(GetGUID()) != 0;
}

bool ObjSelector::GetIsMultiTileSubObject()
{ return !GetDefinition()->IsSingleTile() && !GetDefinition()->IsMasterObject(); }

bool ObjSelector::GetIsPerson() { return GetDefinition()->type == kObjTypePerson; }

int ObjSelector::GetShadowBrightness() { return GetDefinition()->shadowBrightness; }

int ObjSelector::GetInitTreeVersion()
{
    if (fInitTreeVersion == -1)
    {
        ObjFnTable* fnTab = GetFnTable();
        signed short initTreeID = fnTab->GetTreeID(kOEP_init);
        fInitTreeVersion = GetBehavior()->GetCumulativeTreeVersion(initTreeID);
    }
    return fInitTreeVersion;
}

int ObjSelector::GetMainTreeVersion()
{
    if (fMainTreeVersion == -1)
    {
        ObjFnTable* fnTab = GetFnTable();
        signed short mainTreeID = fnTab->GetTreeID(kOEP_main);
        fMainTreeVersion = GetBehavior()->GetCumulativeTreeVersion(mainTreeID);
    }
    return fMainTreeVersion;
}

int ObjSelector::GetCatalogRating(int which)
{
    switch (which)
    {
        case kCatalogRatingHunger:
            return GetDefinition()->ratingHunger;
        case kCatalogRatingComfort:
            return GetDefinition()->ratingComfort;
        case kCatalogRatingHygiene:
            return GetDefinition()->ratingHygiene;
        case kCatalogRatingBladder:
            return GetDefinition()->ratingBladder;
        case kCatalogRatingEnergy:
            return GetDefinition()->ratingEnergy;
        case kCatalogRatingFun:
            return GetDefinition()->ratingFun;
        case kCatalogRatingRoom:
            return GetDefinition()->ratingRoom;
        case kCatalogRatingEnvironment:
            return GetDefinition()->ratingRoom;
        case kCatalogRatingScratch:
            return GetDefinition()->scratchMotive;
        case kCatalogRatingSocial:
            return GetDefinition()->scratchMotive;
        case kCatalogRatingChew:
            return GetDefinition()->chewMotive;
        case kCatalogRatingSkillCooking:
            return (GetDefinition()->ratingSkillFlags & kRatingSkillFlagCooking) != 0;
        case kCatalogRatingSkillMechanical:
            return (GetDefinition()->ratingSkillFlags & kRatingSkillFlagMechanical) != 0;
        case kCatalogRatingSkillLogic:
            return (GetDefinition()->ratingSkillFlags & kRatingSkillFlagLogic) != 0;
        case kCatalogRatingSkillBody:
            return (GetDefinition()->ratingSkillFlags & kRatingSkillFlagBody) != 0;
        case kCatalogRatingSkillCreativity:
            return (GetDefinition()->ratingSkillFlags & kRatingSkillFlagCreativity) != 0;
        case kCatalogRatingSkillCharisma:
            return (GetDefinition()->ratingSkillFlags & kRatingSkillFlagCharisma) != 0;
        case kCatalogRatingSkillCleaning:
            return (GetDefinition()->ratingSkillFlags & kRatingSkillFlagCleaning) != 0;
    }

    return 0;
}

ObjFnTable* ObjSelector::GetFnTable()
{
    if (!(ObjFnTable*)mpFnTable)
    {
        mpFnTable = ObjFnTable::CreateInstance();
        int err = mpFnTable->Load(GetNamespaceID(), GetDefID());
        if (err == kResErrResourceNotFound)
        {
            mpFnTable->BuildFromOldEntries(GetDefinition());
        }
    }

    return mpFnTable;
}

CatalogResource* ObjSelector::GetSelectorCatalogResource()
{
    if (!fCatalogResource)
    {
        signed short catalogID = 0;
        if (GetDefinition()->type == kObjTypeFood && CountTypeAttributes() &&
            GetTypeAttributes()[0] >= CatalogResource::kFirstObjectCatalogID &&
            GetTypeAttributes()[0] <= CatalogResource::kLastObjectCatalogID)
        {
            catalogID = GetTypeAttributes()[0];
        }

        if (catalogID == 0)
        {
            catalogID = GetDefinition()->catalogID;
        }

        CatalogResource* cr = CatalogResource::CreateInstance();
        cr->Load(this, catalogID, GetIsPerson());
        fCatalogResource = cr;
    }

    return fCatalogResource;
}

void ObjSelector::GetShortFilename(StringBuffer* outName)
{
    StackString<kMaxPathLength> fileName(fModuleName);
    StackString<kMaxPathLength> shortName;
    ExtractFileName(fileName, shortName);
    outName->copy(shortName);
}

int ObjSelector::CountTypeAttributes()
{
    int guid = GetDefinition()->typeAttrGUID;
    if (!guid)
    {
        guid = GetDefinition()->guid;
    }

    ObjectTypeAttrBlock* block = fFolder->GetTypeAttrBlock(guid);
    if (!block)
    {
        return 0;
    }

    return block->GetNumAttr();
}

signed short* ObjSelector::GetTypeAttributes()
{
    int guid = GetDefinition()->typeAttrGUID;
    if (!guid)
    {
        guid = GetDefinition()->guid;
    }

    ObjectTypeAttrBlock* block = fFolder->GetTypeAttrBlock(guid);
    if (!block)
    {
        return NULL;
    }

    return block->GetAttr();
}

ITreeTable* ObjSelector::GetTreeTable()
{
    if (!(ITreeTable*)fTreeTable)
    {
        fFolder->GetTreeTable(this);
    }
    return fTreeTable;
}

void ObjSelector::SetSimDescription(CasSimDescription* pSimDescription)
{
    if (fCharacterDescription)
    {
        SAFE_DELETE(fCharacterDescription);
    }
    fCharacterDescription = pSimDescription;
}

CasSimDescription* ObjSelector::GetNonCostumedSimDescription() const
{
    if (fSimulatorPerson)
    {
        return fSimulatorPerson->GetNonCostumedSimDescription();
    }
    return fCharacterDescription;
}

void ObjSelector::GetSkinName(EString& strFullName, bool bNpc) const
{
    char firstName[CasSimDescription::kMaxNameLength];
    char lastName[CasSimDescription::kMaxNameLength];

    if (bNpc)
    {
        strFullName.Format("%08x_npc", GetGUID());
    }
    else
    {
        CopyWStringToCharStr(GetUserName().c_str(), firstName, CasSimDescription::kMaxNameLength);
        CopyWStringToCharStr(GetUserLastName().c_str(), lastName, CasSimDescription::kMaxNameLength);
        strFullName.Format("%s_%s", firstName, lastName);
    }

    strFullName.MakeLegalSymbolName();
}

void ObjSelector::ResetAnimTables()
{
    for (int i = 0; i < kNumAnimationTables; i++)
    {
        if (fAnimTables[i])
        {
            AnimTable::DestroyInstance(fAnimTables[i]);
            fAnimTables[i] = NULL;
        }
        if (fSemiAnimTables[i])
        {
            AnimTable::DestroyInstance(fSemiAnimTables[i]);
            fSemiAnimTables[i] = NULL;
        }
    }
}

AnimTable* ObjSelector::GetAnimTable(tNewAnimTableIndex index)
{
    if (!fAnimTables[index])
    {
        short resourceID = index + kAnimTableBaseID;
        fAnimTables[index] = AnimTable::CreateInstance();
        if (fAnimTables[index]->Load(GetNamespaceID(), resourceID))
        {
            AnimTable::DestroyInstance(fAnimTables[index]);
            fAnimTables[index] = NULL;
        }
    }

    return fAnimTables[index];
}

AnimTable* ObjSelector::GetSemiAnimTable(tNewAnimTableIndex index)
{
    if (!fSemiAnimTables[index] && GetSemiNamespaceID() != kInvalidNamespaceID)
    {
        short resourceID = index + kAnimTableBaseID;
        fSemiAnimTables[index] = AnimTable::CreateInstance();
        if (fSemiAnimTables[index]->Load(GetSemiNamespaceID(), resourceID))
        {
            AnimTable::DestroyInstance(fSemiAnimTables[index]);
            fSemiAnimTables[index] = NULL;
        }
    }

    return fSemiAnimTables[index];
}

tNewAnimTableIndex ObjSelector::GetNewAnimTableIndex(PersistentData::tSimType simType)
{
    switch (simType)
    {
        case PersistentData::kAdult:
        case PersistentData::kChimp:
        case PersistentData::kCat:
        case PersistentData::kLargeDog:
        case PersistentData::kSmallDog:
            return (tNewAnimTableIndex)simType;
        case PersistentData::kBoar:
            return kBoarAnimTableID;
    }

    return kAdultAnimTableID;
}

AnimTable* ObjSelector::GetAnimTableForSimType(PersistentData::tSimType simType)
{
    tNewAnimTableIndex index = GetNewAnimTableIndex(simType);
    return GetAnimTable(index);
}

AnimTable* ObjSelector::GetSemiAnimTableForSimType(PersistentData::tSimType simType)
{
    tNewAnimTableIndex index = GetNewAnimTableIndex(simType);
    return GetSemiAnimTable(index);
}

void ThumbnailLoader::DoStream(ReconBuffer* r, int)
{
    ETexture* pTexture = NULL;
    if (r->IsReading())
    {
        pTexture = TextureUtils::CreateTexture8("*thumbnail1*", ThumbNailImageFormat::kImageSize,
                                                ThumbNailImageFormat::kImageSize, NULL);
    }
    else
    {
        ERShader* pShader = NULL;
        m_pSelector->GetThumbnail(&pShader);
        if (pShader)
        {
            pTexture = pShader->GetShader()->GetTexture(0);
            pShader->DelRef();
        }
    }

    if (!pTexture)
    {
        return;
    }

    bool bTextureSwizzled = TextureUtils::PrepareTextureForUpdateBegin(pTexture);
    if (r->IsReading())
    {
        pTexture->UpdateBegin(E_TEXUPDATE_DISCARD);
    }
    else
    {
        pTexture->UpdateBegin(E_TEXUPDATE_READONLY);
    }

    int pitchX;
    int pitchY;
    signed char* pData = (signed char*)pTexture->UpdateMipLevel(0, pitchX, pitchY);
    r->Recon8(pData, ThumbNailImageFormat::kImageSize * ThumbNailImageFormat::kImageSize);

#if defined(EA_PLATFORM_REVOLUTION)
    if (pTexture->m_textureDef.imageFormat == E_TEX_NGC_C8_32)
    {
        pData = (signed char*)pTexture->UpdatePaletteDeswizzled();
    }
    else
    {
        pData = (signed char*)pTexture->UpdatePalette();
    }
#else
    pData = (signed char*)pTexture->UpdatePalette();
#endif
    r->Recon8(pData, ThumbNailImageFormat::kNumPaletteEntries * kBytesPerPaletteEntry);

#if defined(EA_PLATFORM_PS2)
    unsigned char* pix = (unsigned char*)pData;
    for (int i = 0; i < ThumbNailImageFormat::kNumPaletteEntries; i++)
    {
        pix[3] = pix[3] < kPs2OpaqueAlpha ? pix[3] : kPs2OpaqueAlpha;
        pix += kBytesPerPaletteEntry;
    }
#else
    if (r->IsReading())
    {
        bool bSourceWasPs2 = true;
        unsigned char* pix = (unsigned char*)pData;
        for (int i = 0; i < ThumbNailImageFormat::kNumPaletteEntries; i++)
        {
            if (pix[3] > kPs2OpaqueAlpha)
            {
                bSourceWasPs2 = false;
                break;
            }

            pix += kBytesPerPaletteEntry;
        }

        if (bSourceWasPs2)
        {
            for (int i = 0; i < ThumbNailImageFormat::kNumPaletteEntries; i++)
            {
                int alpha = ((unsigned char*)pData)[3] * 2 - 1;
                pData[3] = ECLAMP(alpha, 0, 255);
                pData += kBytesPerPaletteEntry;
            }
        }
    }
#endif

    pTexture->UpdateEnd();
    TextureUtils::PostUpdateEnd(pTexture, bTextureSwizzled);

    if (r->IsReading())
    {
        m_pSelector->SetThumbnail(pTexture);
    }
}

ETexture* ThumbnailLoader::CreateEmptyThumbnail()
{
    ETextureDef td;
    td.ysize = ThumbNailImageFormat::kImageSize;
    td.xsize = ThumbNailImageFormat::kImageSize;
    td.bitsPerImagePixel = 8;
    td.bitsPerPaletteEntry = 32;
    td.paletteSize = ThumbNailImageFormat::kNumPaletteEntries;
    td.flags |= E_TEXDEF_KEEP_COPY;
#if defined(EA_PLATFORM_REVOLUTION)
    td.imageFormat = E_TEX_NGC_C8_32;
#else
    td.imageFormat = E_TEX_IMAGE_PAL;
#endif
    td.paletteFormat = E_TEX_PALETTE_RGBA;
    td.name = "*thumbnail2*";

    ETexture* pTexture = _pGfx->CreateTexture(td);
    pTexture->UpdateBegin(E_TEXUPDATE_DISCARD);

    int pitchX;
    int pitchY;
    signed char* pData = (signed char*)pTexture->UpdateMipLevel(0, pitchX, pitchY);

    int i;
    for (i = 0; i < ThumbNailImageFormat::kImageSize / 2; i++)
    {
        unsigned int* pRow = (unsigned int*)pData;
        int j;
        for (j = 0; j < kWordsPerRow / 2; j++)
        {
            pRow[j] = 0;
        }
        for (j = kWordsPerRow / 2; j < kWordsPerRow; j++)
        {
            pRow[j] = 0xFFFFFFFF;
        }
        pData += pitchX;
    }

    for (i = ThumbNailImageFormat::kImageSize / 2; i < ThumbNailImageFormat::kImageSize; i++)
    {
        unsigned int* pRow = (unsigned int*)pData;
        for (int j = 0; j < kWordsPerRow / 2; j++)
        {
            pRow[j] = 0xFFFFFFFF;
        }
        for (int j = kWordsPerRow / 2; j < kWordsPerRow; j++)
        {
            pRow[j] = 0;
        }
        pData += pitchX;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    pData = (signed char*)pTexture->UpdatePaletteDeswizzled();
#else
    pData = (signed char*)pTexture->UpdatePalette();
#endif
    memset(pData, 0x55, ThumbNailImageFormat::kNumPaletteEntries * kBytesPerPaletteEntry);
    ((int*)pData)[0] = 0xFF;
    ((int*)pData)[ThumbNailImageFormat::kNumPaletteEntries - 1] = 0xFF0000;

    pTexture->UpdateEnd();
    return pTexture;
}

ETexture* ThumbnailLoader::CreateScaledThumbnail(ETexture* pSource, int xsize, int ysize)
{
    ETextureDef td;
    memcpy(&td, &pSource->m_textureDef, sizeof(td));
    td.xsize = xsize;
    td.ysize = ysize;
    td.name = "*thumbnail3*";

    ETexture* pTexture = _pGfx->CreateTexture(td);
    if (!pTexture)
    {
        return NULL;
    }

    bool bSourceSwizzled = TextureUtils::PrepareTextureForUpdateBegin(pSource);
    pSource->UpdateBegin(E_TEXUPDATE_READONLY);
    pTexture->UpdateBegin(E_TEXUPDATE_DISCARD);

    int sourcePitchX;
    int sourcePitchY;
    int pitchX;
    int pitchY;
    unsigned char* pSourceData = (unsigned char*)pSource->UpdateMipLevel(0, sourcePitchX, sourcePitchY);
    unsigned char* pData = (unsigned char*)pTexture->UpdateMipLevel(0, pitchX, pitchY);

    for (int y = 0; y < ysize; y++)
    {
        for (int x = 0; x < xsize; x++)
        {
            int sourceX = x * pSource->GetXSize() / xsize;
            int sourceY = y * pSource->GetYSize() / ysize;
            pData[y * pitchX + x] = pSourceData[sourceY * sourcePitchX + sourceX];
        }
    }

    memcpy(pTexture->UpdatePalette(), pSource->UpdatePalette(),
           ThumbNailImageFormat::kNumPaletteEntries * kBytesPerPaletteEntry);

    pTexture->UpdateEnd();
    pSource->UpdateEnd();
    TextureUtils::PostUpdateEnd(pSource, bSourceSwizzled);
    return pTexture;
}

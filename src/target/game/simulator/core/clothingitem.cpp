#include "target/game/simulator/core/clothingitem.h"
#include "target/game/esim.h"
#include "catalogtoken.h"

ClothingItem::ClothingItem(short nID, bool bMale)
{
    m_nCurrentHitPoints = 0;
    m_nNeighborID = 0;
    m_nID = nID;
    m_bodyPart = Character::kSIM_UNUSED_BODY_PART_TSC6;
    m_nClothingSetIndex = 0;
    m_nStyleIndex = 0;
    m_nTextureIndex = 0;
    m_nDegradationState = 0;
    m_bMale = bMale;
    m_bIsDamaged = false;

    const ClothingItems* pClothingItemLookup = InventoryItems::GetClothingItemLookupFromID(m_nID);
    if (pClothingItemLookup)
    {
        m_bodyPart = CasUtils::GetBodyPartByName(pClothingItemLookup->bodyPart);
        m_nClothingSetIndex =
            CasUtils::GetClothingSetIndexByName(m_bMale, m_bodyPart, pClothingItemLookup->clothingSetName);
        m_nStyleIndex = 0;
        m_nTextureIndex = 0;
        m_nDegradationState = 0;

        const Sim::BodyPartGeometryTSC6* pBodyPartData = GetClothingSetData();
        if (pBodyPartData)
        {
            m_nCurrentHitPoints = pBodyPartData->hitPoints;
            m_bIsDamaged = false;
        }
    }
}

void ClothingItem::DoStream(ReconBuffer* r, int version)
{
    r->Recon16(&m_nID, 1);
    signed char tempInt8 = m_bodyPart;
    r->Recon8(&tempInt8, 1);
    m_bodyPart = (Character::eBodyPart)tempInt8;
    r->Recon8((signed char*)&m_nClothingSetIndex, 1);
    r->Recon8((signed char*)&m_nStyleIndex, 1);
    r->Recon8((signed char*)&m_nTextureIndex, 1);
    r->Recon8((signed char*)&m_nDegradationState, 1);
    r->Recon16(&m_nNeighborID, 1);
    r->Recon32(&m_nCurrentHitPoints, 1);
    r->ReconBool(&m_bMale);
    if (version >= 123)
    {
        r->ReconBool(&m_bIsDamaged);
    }
}

void ClothingItem::CopyFromSimBodyPart(SimBodyPart* pSimBodyPart)
{
    if (!pSimBodyPart || pSimBodyPart->GetType() != m_bodyPart)
    {
        return;
    }

    m_nClothingSetIndex = pSimBodyPart->GetClothingSetIndex();
    m_nStyleIndex = pSimBodyPart->StyleIndex();
    m_nTextureIndex = pSimBodyPart->TextureIndex();
    m_nDegradationState = pSimBodyPart->DegradationState();
}

const Sim::BodyPartGeometryTSC6* ClothingItem::GetClothingSetData() const
{ return CasUtils::GetClothingSetData(m_bMale, m_bodyPart, m_nClothingSetIndex); }

const Sim::BodyPartTypeInfoTSC6* ClothingItem::GetBodyPartTypeInfo() const
{
    const Sim::BodyPartTypeInfoTableTSC6* pBodyPartTypeInfoTable = CasUtils::GetBodyPartTypeInfoTable();
    if (!pBodyPartTypeInfoTable)
    {
        return NULL;
    }

    unsigned char bodyPartIndex = CasUtils::GetBodyPartIndex(m_bodyPart);
    return &pBodyPartTypeInfoTable->bodyPartTypeInfo[bodyPartIndex];
}

const ClothingItems* ClothingItem::GetClothingItemLookup() const
{
    if (m_nID <= 0)
    {
        return NULL;
    }
    return InventoryItems::GetClothingItemLookupFromID(m_nID);
}

CatalogToken* ClothingItem::GetCatalogToken() const
{
    const ClothingItems* pClothingItemLookup = GetClothingItemLookup();
    if (!pClothingItemLookup)
    {
        return NULL;
    }

    return pClothingItemLookup->catalogToken;
}

bool ClothingItem::IsDyable()
{
    const Sim::BodyPartTypeInfoTSC6* pBodyPartTypeInfo = GetBodyPartTypeInfo();
    if (!pBodyPartTypeInfo)
    {
        return false;
    }

    // RETAIL BUG: the dyeable bit is in the clothing set's flags; no type info has it (retail-bugs.md 31)
    if (!(pBodyPartTypeInfo->flags & Sim::kBodyPartFlagDyeable))
    {
        return false;
    }

    const Sim::BodyPartGeometryTSC6* pClothingSetData = GetClothingSetData();
    if (pClothingSetData == NULL)
    {
        return false;
    }

    if (pClothingSetData->textureVariations.size() > 1)
    {
        return true;
    }

    return false;
}

unsigned int ClothingItem::GetSmallIconID()
{
    unsigned int nIconTextureID = 0;
    SimBodyPart* pBodyPart = SimBodyPart::CreateInstance(m_bodyPart, m_bMale);
    if (pBodyPart)
    {
        pBodyPart->CopyFromClothingItem(this);
        nIconTextureID = pBodyPart->GetIconTextureID();
        delete pBodyPart;
    }
    else
    {
        const CatalogToken* pCatalogToken = GetCatalogToken();
        if (pCatalogToken)
        {
            nIconTextureID = pCatalogToken->m_SmallIconID;
        }
    }

    return nIconTextureID;
}

bool ClothingItem::DegradeToState(unsigned char nDegradationState)
{
    if (IsWorn())
    {
        Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByID(m_nNeighborID);
        if (!pNeighbor)
        {
            return false;
        }

        CasSimDescription* pSimDesc = pNeighbor->GetSelector()->GetSimDescription();
        if (!pSimDesc)
        {
            return false;
        }

        BitFlags<unsigned int> nDegRepResult;
        bool bChanged = true;
        bool bNeedToUpdateSimModel = false;
        while (bChanged && pSimDesc->GetDegradationState(m_bodyPart) < nDegradationState)
        {
            bChanged = false;
            nDegRepResult = pSimDesc->GetBodyPart(m_bodyPart)->Degrade();
            if (nDegRepResult[Sim::kDegRepResultDegradationStateChanged] ||
                nDegRepResult[Sim::kDegRepResultStyleChanged])
            {
                bNeedToUpdateSimModel = true;
                bChanged = true;
            }
        }

        if (bNeedToUpdateSimModel)
        {
            pNeighbor->UpdateSimModel(nDegRepResult);
        }
    }
    else
    {
        SimBodyPart* pSimBodyPart = SimBodyPart::CreateInstance(m_bodyPart, m_bMale);
        pSimBodyPart->CopyFromClothingItem(this);
        pSimBodyPart->SetClothingItem(this);

        bool bChanged = true;
        while (bChanged && m_nDegradationState < nDegradationState)
        {
            bChanged = false;
            BitFlags<unsigned int> nDegRepResult = pSimBodyPart->Degrade();
            CopyFromSimBodyPart(pSimBodyPart);
            SetCurrentHitPoints(pSimBodyPart->GetHitPointsPerDegradationState());
            if (nDegRepResult[Sim::kDegRepResultDegradationStateChanged] ||
                nDegRepResult[Sim::kDegRepResultStyleChanged])
            {
                bChanged = true;
            }
        }

        delete pSimBodyPart;
    }
    return true;
}

void ClothingItem::Degrade()
{
    if (IsWorn())
    {
        Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByID(m_nNeighborID);
        if (!pNeighbor)
        {
            return;
        }

        CasSimDescription* pSimDesc = pNeighbor->GetSelector()->GetSimDescription();
        if (!pSimDesc)
        {
            return;
        }

        BitFlags<unsigned int> nDegRepResult = pSimDesc->GetBodyPart(m_bodyPart)->Degrade();
        pNeighbor->UpdateSimModel(nDegRepResult);
    }
    else
    {
        SimBodyPart* pSimBodyPart = SimBodyPart::CreateInstance(m_bodyPart, m_bMale);
        pSimBodyPart->CopyFromClothingItem(this);
        pSimBodyPart->SetClothingItem(this);
        pSimBodyPart->Degrade();
        CopyFromSimBodyPart(pSimBodyPart);
        SetCurrentHitPoints(pSimBodyPart->GetHitPointsPerDegradationState());
        delete pSimBodyPart;
    }
}

void ClothingItem::Repair()
{
    if (IsWorn())
    {
        Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByID(m_nNeighborID);
        if (!pNeighbor)
        {
            return;
        }

        CasSimDescription* pSimDesc = pNeighbor->GetSelector()->GetSimDescription();
        if (!pSimDesc)
        {
            return;
        }

        BitFlags<unsigned int> nDegRepResult = pSimDesc->Repair(m_bodyPart);
        pNeighbor->UpdateSimModel(nDegRepResult);
    }
    else
    {
        SimBodyPart* pSimBodyPart = SimBodyPart::CreateInstance(m_bodyPart, m_bMale);
        pSimBodyPart->CopyFromClothingItem(this);
        pSimBodyPart->SetClothingItem(this);
        pSimBodyPart->Repair();
        CopyFromSimBodyPart(pSimBodyPart);
        SetCurrentHitPoints(pSimBodyPart->GetHitPointsPerDegradationState());
        SetIsDamaged(false);
        delete pSimBodyPart;
    }
}

void ClothingItem::RepairToFull()
{
    if (IsWorn())
    {
        Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByID(m_nNeighborID);
        if (!pNeighbor)
        {
            return;
        }

        cXPerson* pPerson = pNeighbor->GetPerson();
        if (!pPerson)
        {
            return;
        }

        CasSimDescription* pSimDesc = pPerson->GetSimDescription();
        if (!pSimDesc)
        {
            return;
        }

        bool bChanged;
        bool bNeedToUpdateSimModel = false;
        do
        {
            bChanged = false;
            BitFlags<unsigned int> nDegRepResult = pSimDesc->Repair(m_bodyPart);
            if (nDegRepResult[Sim::kDegRepResultDegradationStateChanged] ||
                nDegRepResult[Sim::kDegRepResultStyleChanged])
            {
                bNeedToUpdateSimModel = true;
                bChanged = true;
            }
        } while (bChanged);

        if (bNeedToUpdateSimModel)
        {
            ESim* pESim = pPerson->GetESimPerson();
            if (pESim)
            {
                pESim->UpdateSimModel();
            }
        }
    }
    else
    {
        SimBodyPart* pSimBodyPart = SimBodyPart::CreateInstance(m_bodyPart, m_bMale);
        pSimBodyPart->CopyFromClothingItem(this);
        pSimBodyPart->SetClothingItem(this);

        bool bChanged;
        do
        {
            bChanged = false;
            BitFlags<unsigned int> nDegRepResult = pSimBodyPart->Repair();
            CopyFromSimBodyPart(pSimBodyPart);
            SetCurrentHitPoints(pSimBodyPart->GetHitPointsPerDegradationState());
            SetIsDamaged(false);
            if (nDegRepResult[Sim::kDegRepResultDegradationStateChanged] ||
                nDegRepResult[Sim::kDegRepResultStyleChanged])
            {
                bChanged = true;
            }
        } while (bChanged);

        delete pSimBodyPart;
    }
}

static const int kMaxClothingNameLength = 100;

signed short ClothingItem::FindClothingItemID(const char* szBodyPartName, const char* szClothingSetName)
{
    const ERQTable<ClothingItems>* pClothingItemsTable;
    GetObjectFolder()->GetObjectsDatabase()->GetTable<ClothingItems>("ClothingItems", &pClothingItemsTable);
    if (!pClothingItemsTable)
    {
        return 0;
    }

    for (size_t i = 0; i < pClothingItemsTable->uNumRows; i++)
    {
        if (strncmp(szBodyPartName, pClothingItemsTable->pData[i].bodyPart, kMaxClothingNameLength) == 0 &&
            strncmp(szClothingSetName, pClothingItemsTable->pData[i].clothingSetName, kMaxClothingNameLength) == 0)
        {
            return pClothingItemsTable->pData[i].tokenID;
        }
    }

    return 0;
}

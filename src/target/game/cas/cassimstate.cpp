#include "target/game/cas/cassimdescription.h"
#include "target/game/cas/caseventresetcharacter.h"

#include "target/game/cas/caslistener.h"

#include "target/game/cas/cassimstate.h"
#include "target/game/cas/caseventinitcharacter.h"
#include "target/game/cas/caseventchangecharacter.h"
#include "target/game/cas/caseventmorphcharacter.h"
#include "target/game/cas/caseventstorecharacter.h"
#include "target/game/cas/caseventresetcharacterdraw.h"
#include "target/game/cas/morphutilities.h"
#include "target/game/cas/casutils.h"
#include "target/game/cas/casmediator.h"
#include "target/game/cas/simbodypart.h"
#include "target/game/simulator/core/clothingitem.h"
#include "target/game/ui/core/uidb.h"
#include "common/base/core/wcharutil.h"
#include "common/base/e_standard_macros.h"

CasSimState::CasSimState()
{
    m_pDescription = NULL;
    m_pStoredDescription = NULL;
    m_CharId = 0;
    m_pDescription = new CasSimDescription(false);
    m_pStoredDescription = new CasSimDescription(false);
}

CasSimState::CasSimState(const CasSimDescription& description, int charId)
{
    m_pDescription = NULL;
    m_pStoredDescription = NULL;
    m_CharId = charId;
    m_pDescription = new CasSimDescription(description);
    m_pStoredDescription = new CasSimDescription(description);
}

CasSimState::~CasSimState()
{
    if (m_pDescription)
    {
        SAFE_DELETE(m_pDescription);
    }
    if (m_pStoredDescription)
    {
        SAFE_DELETE(m_pStoredDescription);
    }
}

void CasSimState::HandleEventInitCharacter(const CasEventInitCharacter& event)
{
    CasSimDescription& simDesc = event.GetSimDescription();
    if (m_CharId != event.getId())
    {
        return;
    }

    m_pStoredDescription->CopyFrom(simDesc);
    m_pDescription->CopyFrom(simDesc);
}

void CasSimState::HandleEventResetCharacter(const CasEventResetCharacter& event)
{
    if (m_pDescription == NULL || m_pStoredDescription == NULL)
    {
        return;
    }

    Character::eSpecies prevSpecies = m_pDescription->GetSpecies();
    Character::eSpecies currSpecies = event.GetSpecies();
    if (prevSpecies != currSpecies)
    {
        bool bMale = true;
        switch (currSpecies)
        {
            case Character::kSimFemale:
                bMale = false;
                break;
            case Character::kSimMale:
                bMale = true;
                break;
        }

        unsigned short firstName[CasSimDescription::kMaxNameLength];
        unsigned short lastName[CasSimDescription::kMaxNameLength];
        ewcsncpy(firstName, m_pStoredDescription->m_firstName, CasSimDescription::kMaxNameLength);
        ewcsncpy(lastName, m_pStoredDescription->m_lastName, CasSimDescription::kMaxNameLength);
        m_pStoredDescription->ClearSim(bMale, false, true);
        ewcsncpy(m_pStoredDescription->m_firstName, firstName, CasSimDescription::kMaxNameLength);
        ewcsncpy(m_pStoredDescription->m_lastName, lastName, CasSimDescription::kMaxNameLength);
    }

    bool bUseArchetype = CasUtils::UseArchetype();
    if (!bUseArchetype)
    {
        signed short nNeighborID = UIDB::UIDBGetInt("CAS_neighborID");
        for (unsigned char bodyPart = Character::kSIM_BODY_PARTS_TSC6_BEGIN;
             bodyPart <= Character::kSIM_BODY_PARTS_TSC6_END; bodyPart++)
        {
            SimBodyPart* pSimBodyPart = m_pDescription->GetBodyPart((Character::eBodyPart)bodyPart);
            SimBodyPart* pOriginalSimBodyPart = m_pStoredDescription->GetBodyPart((Character::eBodyPart)bodyPart);
            if (!pSimBodyPart || !pOriginalSimBodyPart)
            {
                continue;
            }

            ClothingItem* pCurrentClothingItem = pSimBodyPart->GetClothingItem();
            ClothingItem* pOriginalClothingItem = pOriginalSimBodyPart->GetClothingItem();
            if (pCurrentClothingItem != pOriginalClothingItem ||
                (pOriginalClothingItem && pOriginalClothingItem->GetNeighborID() == 0))
            {
                if (pCurrentClothingItem)
                {
                    pCurrentClothingItem->SetNeighborID(0);
                }

                if (pOriginalClothingItem)
                {
                    pOriginalClothingItem->SetNeighborID(nNeighborID);
                }
            }
        }
    }

    m_pDescription->CopyFrom(*m_pStoredDescription);
    CasEventResetCharacterDraw drawEvent(prevSpecies != currSpecies, true, 0, false);
    GetMediator()->PostEvent(drawEvent);
}

void CasSimState::HandleEventStoreCharacter(const CasEventStoreCharacter&)
{ m_pStoredDescription->CopyFrom(*m_pDescription); }

void CasSimState::HandleEventChangeCharacter(const CasEventChangeCharacter& event)
{
    unsigned char oldIndex = 0;
    unsigned char newIndex = 0;
    m_pDescription->HandleEventChangeCharacter(event, oldIndex, newIndex);
    if (event.GetChangeType() == CasEventChangeCharacter::NEXT ||
        event.GetChangeType() == CasEventChangeCharacter::PREVIOUS)
    {
        CasEventChangeCharacter changeEvent(event.GetPart(), CasEventChangeCharacter::SET, newIndex, oldIndex, false);
        GetMediator()->PostEvent(changeEvent);
    }
}

void CasSimState::HandleEventMorphCharacter(const CasEventMorphCharacter& event)
{
    if (!m_pDescription)
    {
        return;
    }

    switch (event.GetMorphRegion())
    {
        case CasEventMorphCharacter::SIM_TORSO:
            m_pDescription->LatticeMorphValue(Sim::kLATTICE_MORPH_REGION_SIM_TORSO) = event.GetMorphValue();
            break;
        case CasEventMorphCharacter::SIM_ARMS:
            m_pDescription->LatticeMorphValue(Sim::kLATTICE_MORPH_REGION_SIM_ARMS) = event.GetMorphValue();
            break;
        case CasEventMorphCharacter::SIM_HEAD:
            m_pDescription->LatticeMorphValue(Sim::kLATTICE_MORPH_REGION_SIM_HEAD) = event.GetMorphValue();
            break;
        case CasEventMorphCharacter::SIM_LEGS:
            m_pDescription->LatticeMorphValue(Sim::kLATTICE_MORPH_REGION_SIM_LEGS) = event.GetMorphValue();
            break;
        case CasEventMorphCharacter::SIM_EYES:
        case CasEventMorphCharacter::SIM_NOSE:
        case CasEventMorphCharacter::SIM_LIPS:
        case CasEventMorphCharacter::SIM_CHIN:
        {
            Sim::eMorphTargetRegion morphTargetParamRegion =
                MorphTargetParam::Instance()->ConvertEventRegionToMorphTargetParamRegion(event.GetMorphRegion());
            m_pDescription->SetMorphTargetValue(morphTargetParamRegion, event.GetMorphValue());
            break;
        }
        default:
            break;
    }
}

void CasSimState::SetSimDescription(const CasSimDescription& description, int charId)
{
    if (m_pDescription)
    {
        SAFE_DELETE(m_pDescription);
    }
    if (m_pStoredDescription)
    {
        SAFE_DELETE(m_pStoredDescription);
    }

    m_CharId = charId;
    m_pDescription = new CasSimDescription(description);
    m_pStoredDescription = new CasSimDescription(description);
}

CasSimDescription* CasSimState::GetSimDescription() { return m_pDescription; }

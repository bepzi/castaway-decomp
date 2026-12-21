#include "target/game/cas/casnpceditor.h"
#include "common/base/core/e_string.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/cas/simmodel.h"
#include "target/game/cas/cassimdescription.h"
#include "common/base/core/bitflags.h"
#include "target/game/cas/simbodypart.h"
#include "target/game/simulator/core/globs.h"
#include "common/engine/utility/e_ctrl.h"
#include "target/game/ui/core/uiaudio.h"
#include "common/base/core/e_vec2.h"
#include "common/engine/resource/e_rfont.h"
#include "target/game/cas/cassimrenderer.h"
#include "target/game/cas/casmediator.h"
#include "target/game/cas/caseventinitcharacter.h"
#include "target/game/simulator/core/recon.h"
#include "common/engine/utility/tgawriter.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/base/core/e_file.h"
#include "target/game/appmain.h"
#include "common/engine/resource/e_resource.h"
#include "common/engine/resource/e_rtexture.h"
#include "common/engine/graphics/e_texturedef.h"
#include "common/engine/utility/configreader.h"
#include "casutils.h"
#include "simtexturepart.h"
#include "skincompositor.h"
#include <common/base/core/e_filesystem.h>
#include "target/game/simulator/core/nghresfile.h"
#include "common/base/core/wcharutil.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/memorycardcache.h"
#include "common/base/core/allocpoolmanager.h"
#include "common/base/e_standard_heap.h"
#include "common/base/ngc/e_ngcfilesystem.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/global.h"
#include "common/engine/graphics/e_rc.h"
#include "target/game/gamedata.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/samples.h"
#include "common/base/e_standard_macros.h"

char* CasNpcEditor::s_NPCEditTypeNames[3] = { "none", "NPC", "Icon" };
const CasNpcEditor::ButtonInfo CasNpcEditor::s_buttonInfo[7] = {
    { "R", E_BTN_R }, { "Y", E_BTN_Y }, { "Y", E_BTN_Y }, { "Z", E_BTN_Z }, { "Y + Z", E_BTN_Y | E_BTN_Z },
    { "A", E_BTN_A }, { "B", E_BTN_B }
};
const char* CasNpcEditor::CAS_ICON_EDITOR_CONFIG_FILENAME = "cas_icon_editor.ini";
const float CasNpcEditor::LOAD_PREVIEW_TIME = 3.0f;

CasNpcEditor::CasNpcEditor() : m_editType(kEDIT_NONE), m_guid(0), m_npcIndex(0), m_secondsUntilLoad(0.0f)
{
    m_pBodyPart = NULL;
    m_bMale = false;
    m_nCurrentBodyPart = Character::kSIM_HEAD_TSC6;
    m_nCurrentBodyPartIndex = 0;
    m_nCurrentActualModelIndex = 0;
    m_nCurrentActualStyleIndex = 0;
    m_nCurrentActualModelCodeIndex = 0;
    m_bTattooPass = false;
    m_nCurrentTattooLocation = Sim::kTATTOO_FACE;
    m_nCurrentTattooIndex = 0;
    m_initialBodyPart = Character::kSIM_HEAD_TSC6;
    m_initialSpecies = Character::kInvalidSpecies;
    m_nInitialClothingSetIndex = 0;
    m_nInitialStyleIndex = 0;
    m_nInitialTextureIndex = 0;
    m_nInitialDegradationState = 0;
    m_nIconHeight = 0x80;
    m_nIconWidth = 0x80;
    m_nIconDepth = 0x20;
    m_bInitialLoadDone = false;
    m_bUseShadowMap = false;
    m_firstName[0] = 0;
    m_lastName[0] = 0;
}

CasNpcEditor::~CasNpcEditor() { SAFE_DELETE(m_pBodyPart); }

void CasNpcEditor::Enable(CasNpcEditor::eNPCEditTypeFlag nEditType)
{
    if (nEditType < kEDIT_TYPES_END)
    {
        m_editType = nEditType;
        m_strRootDir = "";
        m_strThumbnailsDir = "";
        m_strTexturesDir = "";
        switch (nEditType)
        {
            case kEDIT_ICONS:
                ReadIconConfig();
                break;
        }
    }
    else
    {
        m_editType = kEDIT_NONE;
    }
}

void CasNpcEditor::Update(float fDeltaSeconds)
{
    if (m_editType != kEDIT_NONE)
    {
        if (!m_bInitialLoadDone)
        {
            DoInitialLoad();
        }
        if (IsLoadInProgress())
        {
            m_secondsUntilLoad -= fDeltaSeconds;
            if (m_secondsUntilLoad <= 0.0f)
            {
                m_secondsUntilLoad = 0.0f;
                if (LoadCurrentCharacter())
                {
                    UIAUDIO::Instance()->PlaySound(SUCCESS_SOUND);
                }
                else
                {
                    UIAUDIO::Instance()->PlaySound(FAILURE_SOUND);
                }
            }
        }
        bool bLoadButtonPressed = _pCtrlMan->GetController(0)->GetBtnPressed(s_buttonInfo[0].mask, 0);
        bool bAdvanceLoadButtonPressed = _pCtrlMan->GetController(0)->GetBtnPressed(s_buttonInfo[2].mask, 0);
        bool bSaveButtonPressed = _pCtrlMan->GetController(0)->GetBtnPressed(s_buttonInfo[3].mask, 0);
        bool bSaveAllButtonPressed = _pCtrlMan->GetController(0)->GetBtnDown(s_buttonInfo[4].mask, 0);
        bool bNextBodyPartButtonPressed = _pCtrlMan->GetController(0)->GetBtnPressed(s_buttonInfo[5].mask, 0);
        bool bReloadIconConfigButtonPressed = _pCtrlMan->GetController(0)->GetBtnPressed(s_buttonInfo[6].mask, 0);
        if (m_editType == kEDIT_NPC)
        {
            bAdvanceLoadButtonPressed = false;
        }
        if ((bLoadButtonPressed || bAdvanceLoadButtonPressed) && !bSaveButtonPressed && !bSaveAllButtonPressed)
        {
            if (m_editType == kEDIT_NPC)
            {
                short npcCount = GetNghResFile()->Count('User');
                unsigned int nextNpcIndex = m_npcIndex + 1;
                if (nextNpcIndex > npcCount)
                {
                    nextNpcIndex = 1;
                }
                UserDataSaveLoad npcData;
                if (GetNpcData(nextNpcIndex, &npcData))
                {
                    m_npcIndex = nextNpcIndex;
                    m_secondsUntilLoad = LOAD_PREVIEW_TIME;
                    CopyWStringToCharStr(npcData.GetSimDescription().m_firstName, m_firstName, sizeof(m_firstName));
                    CopyWStringToCharStr(npcData.GetSimDescription().m_lastName, m_lastName, sizeof(m_lastName));
                    m_guid = npcData.GetGUID();
                    MakeDataset(npcData);
                }
                else
                {
                    UIAUDIO::Instance()->PlaySound(FAILURE_SOUND);
                }
            }
            else if (m_editType == kEDIT_ICONS)
            {
                bool bSuccess = true;
                if (bLoadButtonPressed)
                {
                    if (!IncrementIcon())
                    {
                        bSuccess = false;
                    }
                }
                else if (bAdvanceLoadButtonPressed)
                {
                    if (!DecrementIcon())
                    {
                        bSuccess = false;
                    }
                }
                if (!bSuccess)
                {
                    UIAUDIO::Instance()->PlaySound(FAILURE_SOUND);
                }
                m_secondsUntilLoad = LOAD_PREVIEW_TIME;
            }
        }
        else if (!IsLoadInProgress() && bSaveButtonPressed)
        {
            if (bSaveAllButtonPressed)
            {
                if (m_editType == kEDIT_NPC)
                {
                    if (SaveAllNpcs())
                    {
                        UIAUDIO::Instance()->PlaySound(SUCCESS_SOUND);
                    }
                    else
                    {
                        UIAUDIO::Instance()->PlaySound(FAILURE_SOUND);
                    }
                }
                else if (m_editType == kEDIT_ICONS)
                {
                    if (SaveAllIcons())
                    {
                        UIAUDIO::Instance()->PlaySound(SUCCESS_SOUND);
                    }
                    else
                    {
                        UIAUDIO::Instance()->PlaySound(FAILURE_SOUND);
                    }
                }
            }
            else
            {
                if (SaveSim())
                {
                    UIAUDIO::Instance()->PlaySound(SUCCESS_SOUND);
                }
                else
                {
                    UIAUDIO::Instance()->PlaySound(FAILURE_SOUND);
                }
            }
        }
        else if (!IsLoadInProgress() && bNextBodyPartButtonPressed)
        {
            if (m_editType == kEDIT_ICONS)
            {
                if (!m_bTattooPass)
                {
                    m_nCurrentBodyPart = (Character::eBodyPart)((unsigned char)m_nCurrentBodyPart + 1 <
                                                                        Character::kSIM_BODY_PARTS_TSC6_BEGIN_DB ?
                                                                    Character::kSIM_BODY_PARTS_TSC6_END_DB :
                                                                    ((unsigned char)m_nCurrentBodyPart + 1 >
                                                                             Character::kSIM_BODY_PARTS_TSC6_END_DB ?
                                                                         Character::kSIM_BODY_PARTS_TSC6_BEGIN_DB :
                                                                         (unsigned char)m_nCurrentBodyPart + 1));
                    m_nCurrentBodyPartIndex = CasUtils::GetBodyPartDBIndex(m_nCurrentBodyPart);
                    if (m_nCurrentBodyPart == Character::kSIM_HEAD_TSC6)
                    {
                        m_bTattooPass = true;
                    }
                    SetBodyPartData();
                }
                else
                {
                    m_bTattooPass = false;
                }
                UIAUDIO::Instance()->PlaySound(SUCCESS_SOUND);
            }
            else
            {
                UIAUDIO::Instance()->PlaySound(FAILURE_SOUND);
            }
        }
        else if (!IsLoadInProgress() && bReloadIconConfigButtonPressed)
        {
            if (m_editType == kEDIT_ICONS)
            {
                if (ReadIconConfig())
                {
                    UIAUDIO::Instance()->PlaySound(SUCCESS_SOUND);
                }
                else
                {
                    UIAUDIO::Instance()->PlaySound(FAILURE_SOUND);
                }
            }
            else
            {
                UIAUDIO::Instance()->PlaySound(FAILURE_SOUND);
            }
        }
    }
}

void CasNpcEditor::Draw(ERC* prc)
{
    char szLine[64];
    if (m_editType != kEDIT_NONE)
    {
        float fBGX1 = 0.43f;
        _globals.m_pFont->Select(prc);
        _globals.m_pFont->SetSize(15.0f, 1.0f, true);
        _globals.m_pFont->SetColor(EVec4(1.0f, 1.0f, 1.0f, 1.0f));
        unsigned int nLine = 0;
        prc->Rect(EVec2(fBGX1, 0.85f), EVec2(1.0f, 1.0f), EVec2(0.0f, 0.0f), EVec2(0.0f, 0.0f),
                  EVec4(0.1f, 0.1f, 0.1f, 0.5f), 0.0f);
        const CasSimDescription* pSimDesc = GetMediator()->GetEditSimDescription();
        if (pSimDesc == NULL)
        {
            Snprintf(szLine, 0x40, "No character description");
            _globals.m_pFont->Draw(prc, szLine, EVec2(0.01f + fBGX1, 0.86f + 0.04f * nLine++), E_FAX_LEFT, E_FAY_TOP,
                                   NULL, NULL, E_MATTYPE_APPLYCHAR, NULL, true);
            return;
        }
        if (m_editType == kEDIT_NPC)
        {
            if (m_npcIndex == 0)
            {
                Snprintf(szLine, 0x40, "No NPC loaded");
                _globals.m_pFont->Draw(prc, szLine, EVec2(0.01f + fBGX1, 0.86f + 0.04f * nLine++), E_FAX_LEFT,
                                       E_FAY_TOP, NULL, NULL, E_MATTYPE_APPLYCHAR, NULL, true);
                Snprintf(szLine, 0x40, "%s=Load Next, %s=Save", s_buttonInfo[0].text, s_buttonInfo[3].text);
                _globals.m_pFont->Draw(prc, szLine, EVec2(0.01f + fBGX1, 0.86f + 0.04f * nLine++), E_FAX_LEFT,
                                       E_FAY_TOP, NULL, NULL, E_MATTYPE_APPLYCHAR, NULL, true);
                Snprintf(szLine, 0x40, "%s: Saves All NPCs", s_buttonInfo[4].text);
                _globals.m_pFont->Draw(prc, szLine, EVec2(0.01f + fBGX1, 0.86f + 0.04f * nLine++), E_FAX_LEFT,
                                       E_FAY_TOP, NULL, NULL, E_MATTYPE_APPLYCHAR, NULL, true);
            }
            else
            {
                short npcCount = GetNghResFile()->Count('User');
                if (IsLoadInProgress())
                {
                    Snprintf(szLine, 0x40, "Loading in %1.2f seconds:", m_secondsUntilLoad);
                }
                else
                {
                    Snprintf(szLine, 0x40, "Press %s to save:", s_buttonInfo[3].text);
                }
                _globals.m_pFont->Draw(prc, szLine, EVec2(0.01f + fBGX1, 0.86f + 0.04f * nLine++), E_FAX_LEFT,
                                       E_FAY_TOP, NULL, NULL, E_MATTYPE_APPLYCHAR, NULL, true);
                Snprintf(szLine, 0x40, "NPC %s %s (%d of %d)", m_firstName, m_lastName, m_npcIndex, npcCount);
                _globals.m_pFont->Draw(prc, szLine, EVec2(0.01f + fBGX1, 0.86f + 0.04f * nLine++), E_FAX_LEFT,
                                       E_FAY_TOP, NULL, NULL, E_MATTYPE_APPLYCHAR, NULL, true);
                Snprintf(szLine, 0x40, "guid: %d (0x%X)", m_guid, m_guid);
                _globals.m_pFont->Draw(prc, szLine, EVec2(0.01f + fBGX1, 0.86f + 0.04f * nLine++), E_FAX_LEFT,
                                       E_FAY_TOP, NULL, NULL, E_MATTYPE_APPLYCHAR, NULL, true);
            }
        }
        else if (m_editType == kEDIT_ICONS)
        {
            if (IsLoadInProgress())
            {
                Snprintf(szLine, 0x40, "Loading in %1.2f seconds:", m_secondsUntilLoad);
            }
            else
            {
                Snprintf(szLine, 0x40, "Press %s to save:", s_buttonInfo[3].text);
            }
            _globals.m_pFont->Draw(prc, szLine, EVec2(0.01f + fBGX1, 0.86f + 0.04f * nLine++), E_FAX_LEFT, E_FAY_TOP,
                                   NULL, NULL, E_MATTYPE_APPLYCHAR, NULL, true);
            if (m_pBodyPart)
            {
                if (m_bTattooPass && m_pBodyPart->GetTattooLocation() != Sim::kTATTOO_INVALID_LOCATION)
                {
                    CasSimDescription* pSimDesc = GetMediator()->GetEditSimDescription();
                    if (pSimDesc)
                    {
                        EString strTattooClothingSetName =
                            pSimDesc->GetTattooClothingSetName(m_pBodyPart->GetTattooLocation());
                        Snprintf(szLine, 0x40, "%s [%s:%02i/%02i]", m_pBodyPart->GetBodyPartTypeInfo()->name,
                                 strTattooClothingSetName.c_str(), m_nCurrentTattooIndex,
                                 CasUtils::GetNumTattooTextures(m_bMale, m_pBodyPart->GetTattooLocation()) - 1);
                        _globals.m_pFont->Draw(prc, szLine, EVec2(0.01f + fBGX1, 0.86f + 0.04f * nLine++), E_FAX_LEFT,
                                               E_FAY_TOP, NULL, NULL, E_MATTYPE_APPLYCHAR, NULL, true);
                    }
                }
                else
                {
                    Snprintf(szLine, 0x40, "%s [%s:%02i/%02i]", m_pBodyPart->GetBodyPartTypeInfo()->name,
                             m_pBodyPart->GetClothingSetData()->setName, m_pBodyPart->GetClothingSetIndex(),
                             m_pBodyPart->GetNumPossibleClothingSets() - 1);
                    _globals.m_pFont->Draw(prc, szLine, EVec2(0.01f + fBGX1, 0.86f + 0.04f * nLine++), E_FAX_LEFT,
                                           E_FAY_TOP, NULL, NULL, E_MATTYPE_APPLYCHAR, NULL, true);
                    Snprintf(szLine, 0x40, "[M:%02i/%02i] [T:%02i/%02i] [D:%02i/%02i]", m_pBodyPart->ModelIndex(),
                             m_pBodyPart->GetType() == Character::kSIM_HAIR_TSC6 ?
                                 m_pBodyPart->GetNumPossibleStyles(0) - 1 :
                                 m_pBodyPart->GetNumPossibleModels() - 1,
                             m_pBodyPart->TextureIndex(), m_pBodyPart->GetNumPossibleTextureVariations() - 1,
                             m_pBodyPart->DegradationState(), m_pBodyPart->GetNumPossibleDegradationStates() - 1);
                    _globals.m_pFont->Draw(prc, szLine, EVec2(0.01f + fBGX1, 0.86f + 0.04f * nLine++), E_FAX_LEFT,
                                           E_FAY_TOP, NULL, NULL, E_MATTYPE_APPLYCHAR, NULL, true);
                }
            }
        }
    }
}

bool CasNpcEditor::LoadCurrentCharacter()
{
    if (m_editType == kEDIT_NPC)
    {
        UserDataSaveLoad npcData;
        if (!GetNpcData(m_npcIndex, &npcData))
        {
            return false;
        }
        PersistentData::tSimType simType;
        if (GetNeighborhood() != NULL)
        {
            Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByGUID(npcData.GetGUID());
            if (pNeighbor != NULL)
            {
                simType = pNeighbor->GetSimType();
            }
            else
            {
                return false;
            }
        }
        else
        {
            return false;
        }
        if (simType == PersistentData::kAdult)
        {
            GetMediator()->PostEvent(CasEventInitCharacter(npcData.GetSimDescription(), true, 0, true));
            CasSimRenderer* pRenderer = GetMediator()->GetSimRenderer();
            pRenderer->UpdateClothingChange();
            pRenderer->SetFaceImage(pRenderer->CreateImage(Sim::kIMAGE_MODEL_SET_TYPE_PORTRAIT, 0x20, 0x20, 8, 0));
        }
    }
    else if (m_editType == kEDIT_ICONS)
    {
        CasSimDescription* pSimDesc = GetMediator()->GetEditSimDescription();
        if (pSimDesc == NULL)
        {
            return false;
        }
        if (m_bTattooPass)
        {
            if (m_pBodyPart->GetTattooLocation() != Sim::kTATTOO_INVALID_LOCATION)
            {
                pSimDesc->TattooIndex(m_pBodyPart->GetTattooLocation()) = m_nCurrentTattooIndex;
            }
        }
        else
        {
            SimBodyPart* pBodyPart = pSimDesc->GetBodyPart(m_nCurrentBodyPart);
            pBodyPart->CopyFrom(m_pBodyPart);
            pBodyPart->Validate();
        }
        GetMediator()->PostEvent(CasEventInitCharacter(*pSimDesc, true, 0, true));
        CasSimRenderer* pRenderer = GetMediator()->GetSimRenderer();
        pRenderer->UpdateClothingChange();
        if (m_bMale != pSimDesc->GetFlag(kCharacterFlagMale))
        {
            SetBodyPartData();
        }
        unsigned char bodyPartDBIndex = m_pBodyPart->GetBodyPartDBIndex();
        ETexture* pIconTexture = m_pBodyPart->CreateIcon(
            pRenderer->GetSimModel(), &m_iconImageInfo[bodyPartDBIndex].cameraPos,
            &m_iconImageInfo[bodyPartDBIndex].cameraTarget, m_iconImageInfo[bodyPartDBIndex].fCameraFOV,
            m_iconImageInfo[bodyPartDBIndex].nBackgroundImageID, m_iconImageInfo[bodyPartDBIndex].nAnimationID,
            m_nIconWidth, m_nIconHeight, m_nIconDepth, m_bUseShadowMap);
        pRenderer->SetFaceImage(pIconTexture);
    }
    return true;
}

bool CasNpcEditor::SaveSim()
{
    switch (m_editType)
    {
        case kEDIT_NPC:
            return SaveNpc();
        case kEDIT_ICONS:
            return SaveIcon();
        default:
            return false;
    }
}

bool CasNpcEditor::SaveNpc()
{
    if (m_editType != kEDIT_NPC)
    {
        return false;
    }
    if (m_npcIndex == 0)
    {
        return false;
    }
    int err = GetNghResFile()->LoadFromFile(_app.GetNghName());
    if (err)
    {
        return false;
    }
    short npcCount = GetNghResFile()->Count('User');
    if (m_npcIndex > npcCount)
    {
        return false;
    }
    CasSimDescription* pSimDesc = GetMediator()->GetEditSimDescription();
    if (pSimDesc == NULL)
    {
        return false;
    }
    UserDataSaveLoad userData;
    userData.SetGUID(m_guid);
    userData.SetSimDescription(new CasSimDescription(*pSimDesc));
    char firstName[32];
    char lastName[32];
    CopyWStringToCharStr(userData.GetSimDescription().m_firstName, firstName, sizeof(firstName));
    CopyWStringToCharStr(userData.GetSimDescription().m_lastName, lastName, sizeof(lastName));
    CopyCharStrToWString(firstName, userData.GetSimDescription().m_firstName, sizeof(firstName));
    CopyCharStrToWString(lastName, userData.GetSimDescription().m_lastName, sizeof(lastName));
    userData.GetSimDescription().SetFlag(kCharacterFlagPrecompositedSkin, true);
    err = ReconSaveObject<UserDataSaveLoad>(&userData, GetNghResFile(), 'User', m_npcIndex, GetSaveFileVersion());
    if (err)
    {
        return false;
    }
    GetNeighborhood()->Load(GetNghResFile());
    ObjSelector* sel = GetObjectFolder()->GetSelectorByGUID(m_guid);
    if (sel == NULL)
    {
        return false;
    }
    EString strFilePath;
    strFilePath.Format("new-default.ngh");
    err = GetNghResFile()->SaveToFileInMemoryBlocks((const char*)strFilePath);
    if (err)
    {
        return false;
    }
    EFile* pNewNGHFile = NULL;
    EFile* pOldNGHFile = NULL;
    if (_eorFileSys.Create(pNewNGHFile, strFilePath.c_str(), "rb", EFile::DT_HOST, EFile::AM_UNSPECIFIED, 0))
    {
        unsigned int nBytes = pNewNGHFile->GetLength();
        if (nBytes == MemoryCardCache::GetTotalSaveGameSize() && (nBytes & 0x3FF) == 0 &&
            _eorFileSys.Create(pOldNGHFile, _app.GetNghName(), "wb", EFile::DT_HOST, EFile::AM_UNSPECIFIED, 0))
        {
            unsigned char* pMem = (unsigned char*)MainHeap()->MallocWrapper(0x400, 0);
            unsigned int nBytesCopied = 0;
            while (nBytesCopied < MemoryCardCache::GetTotalSaveGameSize())
            {
                unsigned int nBytesRead = pNewNGHFile->Read(pMem, 0x400);
                if (nBytesRead != 0x400)
                {
                    break;
                }
                unsigned int nBytesWritten = pOldNGHFile->Write(pMem, 0x400);
                if (nBytesWritten != 0x400)
                {
                    break;
                }
                nBytesCopied += 0x400;
            }
            MainHeap()->Free(pMem);
            _eorFileSys.Destroy(pOldNGHFile);
        }
        _eorFileSys.Destroy(pNewNGHFile);
    }
    CopyWStringToCharStr(userData.GetSimDescription().m_firstName, m_firstName, sizeof(m_firstName));
    CopyWStringToCharStr(userData.GetSimDescription().m_lastName, m_lastName, sizeof(m_lastName));
    bool bResult = false;
    if (WriteCompositedTextures(userData.GetSimDescription()))
    {
        bResult = true;
    }
    CasSimRenderer* pRenderer = GetMediator()->GetSimRenderer();
    if (pRenderer)
    {
        TGAWriter writer;
        TDF_INFO tdfSettings;
        bool bImagesWritten = false;
        EString strFileName;
        ETexture* pFace = pRenderer->CreateImage(Sim::kIMAGE_MODEL_SET_TYPE_PORTRAIT, 0x80, 0x80, 0x20, 0);
        if (pFace)
        {
            tdfSettings.width = 0x40;
            tdfSettings.height = 0x40;
            tdfSettings.filter = "Mitchell";
            tdfSettings.clamp = "Clamp";
            strFileName.Format("npc_bigthumb_%s_%s", m_firstName, m_lastName);
            strFileName.MakeLegalSymbolName();
            strFilePath.Format("%s%s", m_strThumbnailsDir.c_str(), strFileName.c_str());
            strFilePath.MakeLower();
            bImagesWritten = writer.Write((const char*)strFilePath, pFace, true, true, &tdfSettings, false);
            tdfSettings.width = 0x20;
            tdfSettings.height = 0x20;
            strFileName.Format("npc_thumb_%s_%s", m_firstName, m_lastName);
            strFileName.MakeLegalSymbolName();
            strFilePath.Format("%s%s", m_strThumbnailsDir.c_str(), strFileName.c_str());
            strFilePath.MakeLower();
            bImagesWritten =
                bImagesWritten && writer.Write((const char*)strFilePath, pFace, true, true, &tdfSettings, false);
            GFX_SAFE_DESTROY(pFace)
        }
        bResult = bResult && bImagesWritten;
    }
    else
    {
        bResult = false;
    }
    return bResult;
}

void CasNpcEditor::MakeDataset(const UserDataSaveLoad&) const {}

bool CasNpcEditor::SaveAllNpcs()
{
    short npcCount = GetNghResFile()->Count('User');
    CasSimRenderer* pRenderer = GetMediator()->GetSimRenderer();
    TGAWriter writer;
    bool bResult = true;
    EString strFilePath;
    if (pRenderer == NULL)
    {
        return false;
    }
    for (short i = 1; i <= npcCount; i++)
    {
        bool bImagesWritten = false;
        UserDataSaveLoad npcData;
        EString strFileName;
        if (GetNpcData(i, &npcData))
        {
            m_npcIndex = i;
            CopyWStringToCharStr(npcData.GetSimDescription().m_firstName, m_firstName, sizeof(m_firstName));
            CopyWStringToCharStr(npcData.GetSimDescription().m_lastName, m_lastName, sizeof(m_lastName));
            m_guid = npcData.GetGUID();
            GetMediator()->PostEvent(CasEventInitCharacter(npcData.GetSimDescription(), true, 0, true));
            CasSimRenderer* pRenderer = GetMediator()->GetSimRenderer();
            pRenderer->UpdateClothingChange();
            bResult = bResult && WriteCompositedTextures(npcData.GetSimDescription());
            TDF_INFO tdfSettings;
            ETexture* pFace = pRenderer->CreateImage(Sim::kIMAGE_MODEL_SET_TYPE_PORTRAIT, 0x80, 0x80, 0x20, 0);
            if (pFace)
            {
                tdfSettings.width = 0x40;
                tdfSettings.height = 0x40;
                tdfSettings.filter = "Mitchell";
                tdfSettings.clamp = "Clamp";
                strFileName.Format("npc_bigthumb_%s_%s", m_firstName, m_lastName);
                strFileName.MakeLegalSymbolName();
                strFilePath.Format("%s%s", m_strThumbnailsDir.c_str(), strFileName.c_str());
                strFilePath.MakeLower();
                bImagesWritten = writer.Write((const char*)strFilePath, pFace, true, true, &tdfSettings, false);
                tdfSettings.width = 0x20;
                tdfSettings.height = 0x20;
                strFileName.Format("npc_thumb_%s_%s", m_firstName, m_lastName);
                strFileName.MakeLegalSymbolName();
                strFilePath.Format("%s%s", m_strThumbnailsDir.c_str(), strFileName.c_str());
                strFilePath.MakeLower();
                bImagesWritten =
                    bImagesWritten && writer.Write((const char*)strFilePath, pFace, true, true, &tdfSettings, false);
                GFX_SAFE_DESTROY(pFace)
            }
            bResult = bResult && bImagesWritten;
        }
    }
    return true;
}

EString CasNpcEditor::GetNPCCompositeTextureName(CasSimDescription& simDesc, unsigned char quadrant)
{
    EString strBaseName;
    strBaseName.Format("%08x_npc", m_guid);
    return simDesc.GetCompositeTextureName(strBaseName.c_str(), (Sim::eSimPartsMapLocation)quadrant);
}

bool CasNpcEditor::WriteCompositedTextures(CasSimDescription& simDesc)
{
    bool bRet = true;
    ETextureDef td;
    SimTexturePart::GetSkinTextureDef(td, true);
    SkinCompositor skinCompositor;
    TGAWriter writer;
    for (unsigned char quadrant = 0; quadrant < 4; quadrant++)
    {
        EString strFileName = GetNPCCompositeTextureName(simDesc, quadrant);
        EString strFilePath;
        ERTexture* pRTexture = new ERTexture();
        ETexture* pTexture = _pGfx->CreateTexture(td);
        if (pTexture == NULL)
        {
            delete pRTexture;
            continue;
        }
        pRTexture->Attach(pTexture);
        pRTexture->SetResSize(td.paletteSize * ((unsigned int)td.bitsPerPaletteEntry >> 3) +
                              ((unsigned int)td.bitsPerImagePixel >> 3) * (td.xsize * td.ysize));
        skinCompositor.CreateSkinQuadrantHiRes(pRTexture, quadrant, simDesc);
        strFilePath.Format("%s%s", m_strTexturesDir.c_str(), strFileName.c_str());
        strFilePath.MakeLower();
        bRet = bRet && writer.Write(strFilePath.c_str(), pRTexture->m_pTexture, true, false, NULL, false);
        pRTexture->DelRef();
    }
    return bRet;
}

bool CasNpcEditor::SaveAllIcons()
{
    m_nCurrentActualModelIndex = 0;
    m_nCurrentActualStyleIndex = 0;
    m_nCurrentActualModelCodeIndex = 0;
    m_bTattooPass = false;
    for (unsigned char i = Character::kSIM_FACIALFEATURE_TSC6; i <= Character::kSIM_BODY_PARTS_TSC6_END_DB; i++)
    {
        m_nCurrentBodyPart = (Character::eBodyPart)i;
        m_nCurrentBodyPartIndex = CasUtils::GetBodyPartDBIndex(m_nCurrentBodyPart);
        if (!m_iconImageInfo[m_nCurrentBodyPartIndex].bExclude)
        {
            SetBodyPartData();
            do
            {
                if (m_nCurrentBodyPart == Character::kSIM_HAIR_TSC6)
                {
                    if (m_pBodyPart->IsGeneric() && strnicmp(m_pBodyPart->GetClothingSetName(), "generic", 0x14) == 0)
                    {
                        continue;
                    }
                }
                else if (m_nCurrentBodyPart == Character::kSIM_FACIALFEATURE_TSC6)
                {
                    if (!m_bMale)
                    {
                        continue;
                    }
                }
                LoadCurrentCharacter();
                SaveIcon();
            } while (IncrementIcon());
            m_pBodyPart->SetToDefault(m_bMale);
            CasSimDescription* pSimDesc = GetMediator()->GetEditSimDescription();
            SimBodyPart* pBodyPart = pSimDesc->GetBodyPart(m_nCurrentBodyPart);
            pBodyPart->CopyFrom(m_pBodyPart);
            pBodyPart->Validate();
            GetMediator()->PostEvent(CasEventInitCharacter(*pSimDesc, true, 0, true));
            GetMediator()->GetSimRenderer()->UpdateClothingChange();
        }
    }
    m_bTattooPass = true;
    for (unsigned char i = Character::kSIM_BODY_PARTS_TSC6_BEGIN_DB; i <= Character::kSIM_BODY_PARTS_TSC6_END_DB; i++)
    {
        m_nCurrentBodyPart = (Character::eBodyPart)i;
        m_nCurrentBodyPartIndex = CasUtils::GetBodyPartDBIndex(m_nCurrentBodyPart);
        if (!m_iconImageInfo[m_nCurrentBodyPartIndex].bExclude && m_iconImageInfo[m_nCurrentBodyPartIndex].bTattooPass)
        {
            m_nCurrentTattooIndex = 0;
            SetBodyPartData();
            do
            {
                LoadCurrentCharacter();
                SaveIcon();
            } while (IncrementIcon());
        }
    }
    return true;
}

bool CasNpcEditor::SaveIcon()
{
    if (m_editType != kEDIT_ICONS)
    {
        return false;
    }
    if (GetMediator()->GetEditSimDescription() == NULL)
    {
        return false;
    }
    if (m_pBodyPart == NULL)
    {
        return false;
    }
    unsigned char bodyPartDBIndex = m_pBodyPart->GetBodyPartDBIndex();
    if (bodyPartDBIndex == Character::kINVALID_BODY_PART)
    {
        return false;
    }
    bool bResult = false;
    CasSimRenderer* pRenderer = GetMediator()->GetSimRenderer();
    if (pRenderer)
    {
        ETexture* pIconTexture = m_pBodyPart->CreateIcon(
            pRenderer->GetSimModel(), &m_iconImageInfo[bodyPartDBIndex].cameraPos,
            &m_iconImageInfo[bodyPartDBIndex].cameraTarget, m_iconImageInfo[bodyPartDBIndex].fCameraFOV,
            m_iconImageInfo[bodyPartDBIndex].nBackgroundImageID, m_iconImageInfo[bodyPartDBIndex].nAnimationID,
            m_nIconWidth, m_nIconHeight, m_nIconDepth, m_bUseShadowMap);
        if (m_pBodyPart->GetType() == Character::kSIM_ARM_ACCESSORY_TSC6)
        {
            m_pBodyPart->ModelIndex() = m_nCurrentActualModelIndex;
            m_pBodyPart->ModelCodeIndex() =
                m_pBodyPart->CalculateModelCodeIndexFromModelIndex(m_pBodyPart->ModelIndex());
            m_pBodyPart->StyleIndex() = m_pBodyPart->CalculateStyleIndexFromModelIndex(m_pBodyPart->ModelIndex());
        }
        if (pIconTexture)
        {
            TGAWriter writer;
            TDF_INFO tdfSettings;
            EString strFileName;
            EString strFilePath;
            tdfSettings.width = 0x40;
            tdfSettings.height = 0x40;
            tdfSettings.filter = "Mitchell";
            tdfSettings.clamp = "Clamp";
            if (m_bTattooPass)
            {
                strFileName = CasUtils::GetTattooIconTextureName(m_bMale, m_pBodyPart->GetTattooLocation(),
                                                                 m_nCurrentTattooIndex);
            }
            else
            {
                strFileName.Format("%s", m_pBodyPart->GetIconTextureName().c_str());
            }
            strFileName.MakeLegalSymbolName();
            strFilePath.Format("%s%s", m_strThumbnailsDir.c_str(), strFileName.c_str());
            strFilePath.MakeLower();
            bResult = writer.Write((const char*)strFilePath, pIconTexture, true, false, &tdfSettings, false);
            GFX_SAFE_DESTROY(pIconTexture)
        }
        if (m_pBodyPart->GetType() == Character::kSIM_ARM_ACCESSORY_TSC6)
        {
            m_pBodyPart->ModelIndex() = 0;
            m_pBodyPart->ModelCodeIndex() =
                m_pBodyPart->CalculateModelCodeIndexFromModelIndex(m_pBodyPart->ModelIndex());
            m_pBodyPart->StyleIndex() = m_pBodyPart->CalculateStyleIndexFromModelIndex(m_pBodyPart->ModelIndex());
        }
    }
    return bResult;
}

bool CasNpcEditor::GetNpcData(unsigned int npcIndex, UserDataSaveLoad* npcData) const
{
    short npcCount = GetNghResFile()->Count('User');
    if (npcIndex > npcCount)
    {
        return false;
    }
    Memory::HandleNode* handle = GetNghResFile()->GetByIndex('User', npcIndex, NULL);
    if (!handle)
    {
        return false;
    }
    ReconLoadObject<UserDataSaveLoad>(npcData, handle, 'User', NULL);
    npcData->GetSimDescription().Verify();
    return true;
}

bool CasNpcEditor::IsLoadInProgress() const { return m_secondsUntilLoad > 0.0f; }

void CasNpcEditor::DoInitialLoad()
{
    if (m_initialBodyPart >= Character::kSIM_HEAD_TSC6 && m_initialBodyPart <= Character::kSIM_ADDON_LOWER_BODY_TSC6)
    {
        m_nCurrentBodyPart = m_initialBodyPart;
        m_nCurrentBodyPartIndex = CasUtils::GetBodyPartDBIndex(m_nCurrentBodyPart);
    }
    if (m_initialSpecies != Character::kInvalidSpecies)
    {
        CasSimDescription* pSimDesc = GetMediator()->GetEditSimDescription();
        if (pSimDesc)
        {
            bool bCurrentlyIsMale = pSimDesc->GetFlag(kCharacterFlagMale);
            if (m_initialSpecies == Character::kSimMale)
            {
                if (!bCurrentlyIsMale)
                {
                    pSimDesc->InitializeToDefaultCostume(true);
                }
            }
            else if (bCurrentlyIsMale)
            {
                pSimDesc->InitializeToDefaultCostume(false);
            }
        }
    }
    SetBodyPartData();
    if (m_pBodyPart)
    {
        m_pBodyPart->SetClothingSetIndex(m_nInitialClothingSetIndex);
        m_pBodyPart->StyleIndex() = m_nInitialStyleIndex;
        m_pBodyPart->ModelCodeIndex() = m_pBodyPart->CalculateModelCodeIndexFromStyleIndex(m_pBodyPart->StyleIndex());
        m_pBodyPart->ModelIndex() = m_pBodyPart->CalculateModelIndexFromModelCodeIndexAndStyleIndex(
            m_pBodyPart->ModelCodeIndex(), m_pBodyPart->StyleIndex());
        m_pBodyPart->TextureIndex() = m_nInitialTextureIndex;
        m_pBodyPart->DegradationState() = m_nInitialDegradationState;
    }
    m_bInitialLoadDone = true;
    m_secondsUntilLoad = 0.01f;
}

bool CasNpcEditor::ReadIconConfig()
{
    for (int i = 0; i < NUM_ICONS; i++)
    {
        m_iconImageInfo[i].cameraPos.Set(0.3f, -3.05f, 1.52f);
        m_iconImageInfo[i].cameraTarget.Set(-1.52f, 2.74f, 0.61f);
        m_iconImageInfo[i].fCameraFOV = 14.0f;
        m_iconImageInfo[i].nBackgroundImageID = 0;
        m_iconImageInfo[i].nAnimationID = 0;
        m_iconImageInfo[i].bExclude = false;
    }
    if (!m_bInitialLoadDone)
    {
        m_nCurrentBodyPart = Character::kSIM_HEAD_TSC6;
        m_nCurrentBodyPartIndex = CasUtils::GetBodyPartDBIndex(Character::kSIM_HEAD_TSC6);
    }
    ConfigReader cr;
    if (!cr.Init(CAS_ICON_EDITOR_CONFIG_FILENAME, EFile::DT_HOST))
    {
        return false;
    }
    int nNumSections = cr.GetNumSections();
    for (int i = 0; i < nNumSections; i++)
    {
        const char* szSectionName = cr.GetSectionName(i);
        const char* szTemp = NULL;
        if (!m_bInitialLoadDone && strnicmp(szSectionName, "start", 100) == 0)
        {
            if (cr.GetStringValue(i, "gender", szTemp))
            {
                if (strnicmp(szTemp, "male", 10) == 0)
                {
                    m_initialSpecies = Character::kSimMale;
                }
                else
                {
                    m_initialSpecies = Character::kSimFemale;
                }
            }
            if (cr.GetStringValue(i, "bodyPart", szTemp))
            {
                Character::eBodyPart bp = CasUtils::GetBodyPartByName(szTemp);
                if (bp >= Character::kSIM_HEAD_TSC6 && bp <= Character::kSIM_ADDON_LOWER_BODY_TSC6)
                {
                    m_initialBodyPart = bp;
                }
            }
            int nIndex;
            if (cr.GetIntValue(i, "clothingSetIndex", nIndex))
            {
                m_nInitialClothingSetIndex = nIndex;
            }
            if (cr.GetIntValue(i, "styleIndex", nIndex))
            {
                m_nInitialStyleIndex = nIndex;
            }
            if (cr.GetIntValue(i, "textureIndex", nIndex))
            {
                m_nInitialTextureIndex = nIndex;
            }
            if (cr.GetIntValue(i, "degradationState", nIndex))
            {
                m_nInitialDegradationState = nIndex;
            }
            if (cr.GetIntValue(i, "iconHeight", nIndex))
            {
                m_nIconHeight = (unsigned char)nIndex;
            }
            if (cr.GetIntValue(i, "iconWidth", nIndex))
            {
                m_nIconWidth = (unsigned char)nIndex;
            }
            if (cr.GetIntValue(i, "iconDepth", nIndex))
            {
                m_nIconDepth = (unsigned char)nIndex;
            }
            if (!cr.GetBoolValue(i, "useShadowMap", m_bUseShadowMap))
            {
                m_bUseShadowMap = false;
            }
        }
        else
        {
            Character::eBodyPart bodyPart = CasUtils::GetBodyPartByName(szSectionName);
            if (bodyPart >= Character::kSIM_HEAD_TSC6 && bodyPart <= Character::kSIM_ADDON_LOWER_BODY_TSC6)
            {
                unsigned char bodyPartDBIndex = CasUtils::GetBodyPartDBIndex(bodyPart);
                if (bodyPartDBIndex != Character::kINVALID_BODY_PART)
                {
                    float fX;
                    float fY;
                    float fZ;
                    if (cr.GetFloatValue(i, "px", fX) && cr.GetFloatValue(i, "py", fY) && cr.GetFloatValue(i, "pz", fZ))
                    {
                        m_iconImageInfo[bodyPartDBIndex].cameraPos.Set(fX, fY, fZ);
                    }
                    if (cr.GetFloatValue(i, "tx", fX) && cr.GetFloatValue(i, "ty", fY) && cr.GetFloatValue(i, "tz", fZ))
                    {
                        m_iconImageInfo[bodyPartDBIndex].cameraTarget.Set(fX, fY, fZ);
                    }
                    if (cr.GetFloatValue(i, "fov", fX))
                    {
                        m_iconImageInfo[bodyPartDBIndex].fCameraFOV = fX;
                    }
                    if (cr.GetStringValue(i, "BackgroundTexture", szTemp))
                    {
                        m_iconImageInfo[bodyPartDBIndex].nBackgroundImageID = EResourceManager::CalcId(szTemp, true);
                    }
                    if (cr.GetStringValue(i, "Animation", szTemp))
                    {
                        m_iconImageInfo[bodyPartDBIndex].nAnimationID = EResourceManager::CalcId(szTemp, true);
                    }
                    bool bTemp = false;
                    if (cr.GetBoolValue(i, "Exclude", bTemp))
                    {
                        m_iconImageInfo[bodyPartDBIndex].bExclude = bTemp;
                    }
                    if (!cr.GetBoolValue(i, "IncludeTattooPass", bTemp))
                    {
                        m_iconImageInfo[bodyPartDBIndex].bTattooPass = bTemp;
                    }
                }
            }
        }
    }
    return true;
}

void CasNpcEditor::SetBodyPartData()
{
    CasSimDescription* pSimDesc = GetMediator()->GetEditSimDescription();
    if (pSimDesc)
    {
        m_bMale = pSimDesc->GetFlag(kCharacterFlagMale);
    }
    SAFE_DELETE(m_pBodyPart);
    m_pBodyPart = SimBodyPart::CreateInstance(m_nCurrentBodyPart, m_bMale);
}

bool CasNpcEditor::IncrementIcon()
{
    if (m_bTattooPass)
    {
        unsigned char nMaxTattooTextures = CasUtils::GetNumTattooTextures(m_bMale, Sim::kTATTOO_FACE);
        if (m_nCurrentTattooIndex + 1 < nMaxTattooTextures)
        {
            m_nCurrentTattooIndex += 1;
            return true;
        }
    }
    else
    {
        if (m_pBodyPart->DegradationState() + 1 < m_pBodyPart->GetNumPossibleDegradationStates())
        {
            m_pBodyPart->DegradationState()++;
            return true;
        }
        if (m_pBodyPart->GetClothingSetIndex() + 1 < m_pBodyPart->GetNumPossibleClothingSets())
        {
            m_pBodyPart->DegradationState() = 0;
        }
        if (m_pBodyPart->TextureIndex() + 1 < m_pBodyPart->GetNumPossibleTextureVariations())
        {
            m_pBodyPart->TextureIndex()++;
            return true;
        }
        if (m_pBodyPart->GetClothingSetIndex() + 1 < m_pBodyPart->GetNumPossibleClothingSets())
        {
            m_pBodyPart->TextureIndex() = 0;
        }
        if (m_pBodyPart->GetType() == Character::kSIM_HAIR_TSC6)
        {
            if (m_pBodyPart->ModelIndex() + 1 < m_pBodyPart->GetNumPossibleStyles(0))
            {
                m_pBodyPart->ModelIndex()++;
                m_pBodyPart->ModelCodeIndex() =
                    m_pBodyPart->CalculateModelCodeIndexFromModelIndex(m_pBodyPart->ModelIndex());
                m_pBodyPart->StyleIndex() = m_pBodyPart->CalculateStyleIndexFromModelIndex(m_pBodyPart->ModelIndex());
                return true;
            }
        }
        else if (m_pBodyPart->GetType() == Character::kSIM_ARM_ACCESSORY_TSC6)
        {
            if (m_nCurrentActualModelIndex + 1 < m_pBodyPart->GetNumPossibleModels())
            {
                m_nCurrentActualModelIndex += 1;
                m_nCurrentActualModelCodeIndex =
                    m_pBodyPart->CalculateModelCodeIndexFromModelIndex(m_nCurrentActualModelIndex);
                m_nCurrentActualStyleIndex = m_pBodyPart->CalculateStyleIndexFromModelIndex(m_nCurrentActualModelIndex);
                m_pBodyPart->ModelIndex() = 0;
                m_pBodyPart->ModelCodeIndex() = 0;
                m_pBodyPart->StyleIndex() = 0;
                return true;
            }
        }
        else
        {
            if (m_pBodyPart->ModelIndex() + 1 < m_pBodyPart->GetNumPossibleModels())
            {
                m_pBodyPart->ModelIndex()++;
                m_pBodyPart->ModelCodeIndex() =
                    m_pBodyPart->CalculateModelCodeIndexFromModelIndex(m_pBodyPart->ModelIndex());
                m_pBodyPart->StyleIndex() = m_pBodyPart->CalculateStyleIndexFromModelIndex(m_pBodyPart->ModelIndex());
                return true;
            }
        }
        if (m_pBodyPart->GetClothingSetIndex() + 1 < m_pBodyPart->GetNumPossibleClothingSets())
        {
            m_pBodyPart->ModelIndex() = 0;
            if (m_pBodyPart->GetType() == Character::kSIM_ARM_ACCESSORY_TSC6)
            {
                m_nCurrentActualModelIndex = 0;
            }
        }
        m_pBodyPart->ModelCodeIndex() = m_pBodyPart->CalculateModelCodeIndexFromModelIndex(m_pBodyPart->ModelIndex());
        m_pBodyPart->StyleIndex() = m_pBodyPart->CalculateStyleIndexFromModelIndex(m_pBodyPart->ModelIndex());
        if (m_pBodyPart->GetClothingSetIndex() + 1 < m_pBodyPart->GetNumPossibleClothingSets())
        {
            m_pBodyPart->SetClothingSetIndex(m_pBodyPart->GetClothingSetIndex() + 1);
            m_pBodyPart->SwitchToFirstAvailableDegradationStage();
            return true;
        }
    }
    return false;
}

bool CasNpcEditor::DecrementIcon()
{
    if (m_pBodyPart->DegradationState() != 0)
    {
        m_pBodyPart->DegradationState()--;
        return true;
    }
    if (m_pBodyPart->TextureIndex() != 0)
    {
        m_pBodyPart->TextureIndex()--;
        m_pBodyPart->DegradationState() = (m_pBodyPart->GetNumPossibleDegradationStates() - 1 < 0) ?
                                              0 :
                                              m_pBodyPart->GetNumPossibleDegradationStates() - 1;
        return true;
    }
    if (m_pBodyPart->ModelIndex() != 0)
    {
        m_pBodyPart->ModelIndex()--;
        m_pBodyPart->ModelCodeIndex() = m_pBodyPart->CalculateModelCodeIndexFromModelIndex(m_pBodyPart->ModelIndex());
        m_pBodyPart->StyleIndex() = m_pBodyPart->CalculateStyleIndexFromModelIndex(m_pBodyPart->ModelIndex());
        m_pBodyPart->TextureIndex() = (m_pBodyPart->GetNumPossibleTextureVariations() - 1 < 0) ?
                                          0 :
                                          m_pBodyPart->GetNumPossibleTextureVariations() - 1;
        m_pBodyPart->DegradationState() = (m_pBodyPart->GetNumPossibleDegradationStates() - 1 < 0) ?
                                              0 :
                                              m_pBodyPart->GetNumPossibleDegradationStates() - 1;
        return true;
    }
    if (m_pBodyPart->GetClothingSetIndex() != 0)
    {
        m_pBodyPart->SetClothingSetIndex(m_pBodyPart->GetClothingSetIndex() - 1);
        if (m_pBodyPart->GetType() == Character::kSIM_HAIR_TSC6)
        {
            m_pBodyPart->ModelIndex() =
                (m_pBodyPart->GetNumPossibleStyles(0) - 1 < 0) ? 0 : m_pBodyPart->GetNumPossibleStyles(0) - 1;
        }
        else
        {
            m_pBodyPart->ModelIndex() =
                (m_pBodyPart->GetNumPossibleModels() - 1 < 0) ? 0 : m_pBodyPart->GetNumPossibleModels() - 1;
        }
        m_pBodyPart->ModelCodeIndex() = m_pBodyPart->CalculateModelCodeIndexFromModelIndex(m_pBodyPart->ModelIndex());
        m_pBodyPart->StyleIndex() = m_pBodyPart->CalculateStyleIndexFromModelIndex(m_pBodyPart->ModelIndex());
        m_pBodyPart->TextureIndex() = (m_pBodyPart->GetNumPossibleTextureVariations() - 1 < 0) ?
                                          0 :
                                          m_pBodyPart->GetNumPossibleTextureVariations() - 1;
        m_pBodyPart->DegradationState() = (m_pBodyPart->GetNumPossibleDegradationStates() - 1 < 0) ?
                                              0 :
                                              m_pBodyPart->GetNumPossibleDegradationStates() - 1;
        return true;
    }
    return false;
}

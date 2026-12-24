#include "target/game/ui/targets/cas_grid_target.h"
#include "common/engine/manager/e_textureman.h"
#include "common/engine/manager/e_shaderman.h"
#include "target/game/global.h"
#include "target/game/cas/casmediator.h"
#include "target/game/cas/cassimdescription.h"
#include "target/game/ui/targets/castarget_tsc6.h"
#include "target/game/cas/simmodel.h"
#include "target/game/ui/core/uidb.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/utility/e_ctrl.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/cas/casutils.h"
#include "target/game/simulator/core/inventory.h"
#include "target/game/simulator/core/inventoryitem.h"
#include "target/game/ui/core/uiqd.h"
#include "common/engine/utility/e_vibrate.h"
#include "target/game/optionsrecon.h"
#include "target/game/aptauxpceorgl.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"
#include "target/game/cas/caseventchangefocus.h"

char* const CASGridTarget::GridGadgetShaderTable[kNumIconShaders] = {
    "CGR_item00", "CGR_item01", "CGR_item02", "CGR_item03", "CGR_item04", "CGR_item05", "CGR_item06", "CGR_item07",
    "CGR_item08", "CGR_item09", "CGR_item10", "CGR_item11", "CGR_item12", "CGR_item13", "CGR_item14", "CGR_item15"
};

CASGridTarget::CASGridTarget(CasMediator& mediator)
    : m_highlightOption(0)
    , m_startOption(0)
    , m_totalOptions(0)
    , m_partUIFocus(0)
    , m_buttonFilter(0)
    , m_pBlankShader(NULL)
    , m_partUIFocusIsMale(false)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_WiiMoteToGridInteractor(10, "cgrSel", NULL, NULL)
    , m_CursorTracker(-30, SCREEN_WIDTH, -35, SCREEN_HEIGHT)
#endif
{
    UI_OBJECT_BASE_INIT(CASGridTarget, "CASGridTarget");
    memset(m_pIconShaders, 0, sizeof(m_pIconShaders));

    InstallGetVariableCommand("CGR_firstSelect");
    InstallGetVariableCommand("CGR_showKissCode");
    InstallGetVariableCommand("CGR_TotInv");
    InstallGetVariableCommand("CGR_NewInv");
    InstallGetVariableCommand("CGR_UnavInv");

    InstallSetVariableCommand("CGR_Hi");
    InstallSetVariableCommand("CGR_ScrollCB");
    InstallSetVariableCommand("CGR_ShadMax");
    InstallSetVariableCommand("CGR_ShadToItem");
#if defined(EA_PLATFORM_REVOLUTION)
    InstallSetVariableCommand("CGR_rgKey");
    InstallSetVariableCommand("CGR_rgOffSetX");
    InstallSetVariableCommand("CGR_rgOffSetY");
    InstallSetVariableCommand("CGR_rgSizeX");
    InstallSetVariableCommand("CGR_rgSizeY");
    InstallSetVariableCommand("CGR_Rollover");
#endif

    InstallGetLocalizableCommand("CGR_kissingCode");
    InstallGetLocalizableCommand("CGR_itemTag");

    CreateSelectionShaders();
    Install2DObject("CGR_item00", kShader_empty, 0);
    Install2DObject("CGR_item01", kShader_empty, 0);
    Install2DObject("CGR_item02", kShader_empty, 0);
    Install2DObject("CGR_item03", kShader_empty, 0);
    Install2DObject("CGR_item04", kShader_empty, 0);
    Install2DObject("CGR_item05", kShader_empty, 0);
    Install2DObject("CGR_item06", kShader_empty, 0);
    Install2DObject("CGR_item07", kShader_empty, 0);
    Install2DObject("CGR_item08", kShader_empty, 0);
    Install2DObject("CGR_item09", kShader_empty, 0);
    Install2DObject("CGR_item10", kShader_empty, 0);
    Install2DObject("CGR_item11", kShader_empty, 0);
    Install2DObject("CGR_item12", kShader_empty, 0);
    Install2DObject("CGR_item13", kShader_empty, 0);
    Install2DObject("CGR_item14", kShader_empty, 0);
    Install2DObject("CGR_item15", kShader_empty, 0);

    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_CGR);
    mediator.AddListener(this);
    Initialize();
}

CASGridTarget::~CASGridTarget()
{
    GetMediator()->RemoveListener(this);
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_CGR);
    _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex())->RemoveFilter(m_buttonFilter);
    for (int i = 0; i < kNumIconShaders; i++)
    {
        SAFE_DEL_REF(m_pIconShaders[i]);
    }

    SAFE_DEL_REF(m_pBlankShader);
    UIObjectBaseClean();
}

void CASGridTarget::Initialize()
{
    if (GetMediator() == NULL || GetMediator()->GetNavTarget() == NULL)
    {
        return;
    }

    m_buttonFilter = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex())
                         ->AddFilter(0, "Cas_Grid_Filter", EController::kDefaultFilterPriority);
    CASTargetTSC6* pNavTarget = GetMediator()->GetNavTarget();
    m_partUIFocus = pNavTarget->GetCurrentUIFocus();
    m_partUIFocusIsMale =
        UIDB::UIDBGetInt("CAS_gender") == SimModelTSC6::ConvertSpeciesToGenderIndex(Character::kSimMale);

    m_totalOptions = 0;
    if (pNavTarget->GetCASTarget() == NULL)
    {
        return;
    }

    Sim::eTattooLocation bodyTexture;
    Character::eBodyPart bodyPart;
    CasMediator* pMediator = GetMediator();
    CasSimDescription* pSimDesc = pMediator->GetEditSimDescription();
    if (pSimDesc == NULL)
    {
        m_totalOptions = 0;
    }
    else if (ConvertUiFocusToBodyTextureType(m_partUIFocus, bodyTexture))
    {
        m_totalOptions = pSimDesc->GetValidTattooIndexes(bodyTexture, m_partList);
    }
    else if (ConvertUiFocusToBodyPart(m_partUIFocus, bodyPart))
    {
        m_totalOptions = pSimDesc->GetValidClothingSetIndexes(bodyPart, m_partList);
    }
}

void CASGridTarget::SetVariable(const char* szVar, const char* szValue)
{
    if (strcmp("CGR_Hi", szVar) == 0)
    {
        m_highlightOption = AtoI(szValue);
    }
    else if (strcmp("CGR_ScrollCB", szVar) == 0) {}
    else if (strcmp("CGR_ShadMax", szVar) == 0) {}
    else if (strcmp("CGR_ShadToItem", szVar) == 0)
    {
        int scanresult;
        int gridindex = -1;
        int shaderindex = -1;
        scanresult = Sscanf(szValue, "%d,%d", &gridindex, &shaderindex);
        if (scanresult == 2 && gridindex >= 0)
        {
            if (shaderindex == -1)
            {
                Install2DObject(GridGadgetShaderTable[gridindex], m_pBlankShader, 0);
            }
            else if (m_partList[shaderindex].m_nIconTextureID != 0)
            {
                ERTexture* pIconTexture = _textureman.AddRef(m_partList[shaderindex].m_nIconTextureID, NULL, 0);
                if (pIconTexture != NULL)
                {
                    m_pIconShaders[gridindex]->SwapTexture(pIconTexture, 0);
                    Install2DObject(GridGadgetShaderTable[gridindex], m_pIconShaders[gridindex], 0);
                }
                else
                {
                    Install2DObject(GridGadgetShaderTable[gridindex], kShader_icon_info, 0);
                }
            }
            else
            {
                Install2DObject(GridGadgetShaderTable[gridindex], kShader_icon_info, 0);
            }
        }
    }
#if defined(EA_PLATFORM_REVOLUTION)
    else if (strcmp("CGR_rgKey", szVar) == 0)
    {
        m_WiiMoteToGridInteractor.AddKey(szValue);
    }
    else if (strcmp("CGR_rgOffSetX", szVar) == 0)
    {
        m_WiiMoteToGridInteractor.SetXOffset(AtoI(szValue));
    }
    else if (strcmp("CGR_rgOffSetY", szVar) == 0)
    {
        m_WiiMoteToGridInteractor.SetYOffset(AtoI(szValue));
    }
    else if (strcmp("CGR_rgSizeX", szVar) == 0)
    {
        m_WiiMoteToGridInteractor.SetSizeX(AtoI(szValue));
    }
    else if (strcmp("CGR_rgSizeY", szVar) == 0)
    {
        m_WiiMoteToGridInteractor.SetSizeY(AtoI(szValue));
    }
    else if (strcmp("CGR_Rollover", szVar) == 0)
    {
        if (_globals.m_pOptionsRecon->m_bRumble)
        {
            _globals.m_pVibrate->VibrateMotorOne(0, 1.0f, 0.05f);
        }
    }
#endif
}

char* CASGridTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc((m_totalOptions < 1 ? 1 : m_totalOptions) * kGRID_STRING_ELEMENT_SIZE);
    retStr[0] = 0;

    if (strcmp("CGR_firstSelect", szVar) == 0)
    {
        Sprintf(retStr, "%d", ConvertCurUIFocusToCharDescriptionField(GetMediator()->GetEditSimDescription()));
    }
    else if (strcmp("CGR_showKissCode", szVar) == 0) {}
    else if (strcmp("CGR_TotInv", szVar) == 0)
    {
        Sprintf(retStr, "%d", m_totalOptions);
    }
    else if (strcmp("CGR_NewInv", szVar) == 0) {}
    else if (strcmp("CGR_UnavInv", szVar) == 0) {}

    strlen(retStr);
    return retStr;
}

unsigned short* CASGridTarget::GetLocalizable(const char*) { return NULL; }

void CASGridTarget::SubGetLocalizable(const char* szVar, unsigned short* wideStr, int stringSize)
{
    if (strcmp("CMU_title", szVar) == 0)
    {
        switch (m_partUIFocus)
        {
            case CAS_UI_FOCUS_BODY_HAIR:
            case CAS_UI_FOCUS_FASHION_HEAD_HAIR:
                ewcscpy(wideStr, _globals.GetNewUIString("cas_head_hair", NULL));
                Install2DObject("CMU_titleIcon", kShader_hair, 0);
                break;
            case CAS_UI_FOCUS_FASHION_HEAD_FACIALTATTOO:
                if (!CasUtils::UseArchetype() || IsCharacterMale())
                {
                    ewcscpy(wideStr, _globals.GetNewUIString("cas_body_male_facial_tattoos", NULL));
                    Install2DObject("CMU_titleIcon", kShader_tattoo_face, 0);
                }
                else
                {
                    ewcscpy(wideStr, _globals.GetNewUIString("cas_body_makeup", NULL));
                    Install2DObject("CMU_titleIcon", kShader_makeup, 0);
                }
                break;
            case CAS_UI_FOCUS_FASHION_HEAD_FACIALFEATURE:
                if (IsCharacterMale())
                {
                    ewcscpy(wideStr, _globals.GetNewUIString("cas_body_moustache", NULL));
                    Install2DObject("CMU_titleIcon", kShader_facial_hair, 0);
                }
                break;
            case CAS_UI_FOCUS_FASHION_HEAD_HATS:
                ewcscpy(wideStr, _globals.GetNewUIString("cas_body_hat", NULL));
                Install2DObject("CMU_titleIcon", kShader_hats, 0);
                break;
            case CAS_UI_FOCUS_FASHION_HEAD_GLASSES:
                ewcscpy(wideStr, _globals.GetNewUIString("cas_body_glasses", NULL));
                Install2DObject("CMU_titleIcon", kShader_glasses, 0);
                break;
            case CAS_UI_FOCUS_FASHION_TOP_UNDERSHIRTS:
                ewcscpy(wideStr, _globals.GetNewUIString("cas_tops_under", NULL));
                Install2DObject("CMU_titleIcon", kShader_undershirts, 0);
                break;
            case CAS_UI_FOCUS_FASHION_BOTTOM_PANTS_SKIRTS:
                if (IsCharacterMale())
                {
                    ewcscpy(wideStr, _globals.GetNewUIString("cas_body_pants", NULL));
                }
                else
                {
                    ewcscpy(wideStr, _globals.GetNewUIString("cas_body_pants_skirts", NULL));
                }

                Install2DObject("CMU_titleIcon", kShader_pants_skirts, 0);
                break;
            case CAS_UI_FOCUS_FASHION_BOTTOM_SHOES:
                ewcscpy(wideStr, _globals.GetNewUIString("cas_body_shoes", NULL));
                Install2DObject("CMU_titleIcon", kShader_shoes, 0);
                break;
            case CAS_UI_FOCUS_FASHION_ACCESSORIES_ARM:
                ewcscpy(wideStr, _globals.GetNewUIString("cas_acc_arm", NULL));
                Install2DObject("CMU_titleIcon", kShader_arm_accessories, 0);
                break;
            case CAS_UI_FOCUS_FASHION_ACCESSORIES_WAIST:
                ewcscpy(wideStr, _globals.GetNewUIString("cas_acc_waist", NULL));
                Install2DObject("CMU_titleIcon", kShader_waist_accessories, 0);
                break;
            case CAS_UI_FOCUS_FASHION_ACCESSORIES_JEWELRY:
                ewcscpy(wideStr, _globals.GetNewUIString("cas_body_jewelry", NULL));
                Install2DObject("CMU_titleIcon", kShader_accessories, 0);
                break;
        }
    }
    else if (strcmp("CGR_kissingCode", szVar) == 0) {}
    else if (strcmp("CGR_itemTag", szVar) == 0) {}

    E_ASSERT(ewcslen(wideStr) < stringSize);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    E_ASSERT(ewcslen(wideStr) < stringSize);
}

void CASGridTarget::Update()
{
#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD && ReadControllerCursorPosition(_pCtrlMan))
    {
        EVec2 dummy(0.0f);
        m_CursorTracker.Update(dummy, m_CursorPoint, dummy, false, m_CurrentControllerCursorPosXY);
        m_WiiMoteToGridInteractor.FindKeyByCursorIntersection(m_CursorPoint);
    }
#endif
}

bool CASGridTarget::IsOptionAvailable(int option)
{
    signed short nNeighborID = CasUtils::GetCASNeighborID();
    InventoryItems* pInventory = CasUtils::GetCASInventory();
    if (!pInventory)
    {
        return true;
    }

    InventoryItem* pItem = pInventory->GetItemByInstanceID(m_partList[option].m_nClothingItemInstanceID);
    if (!pItem)
    {
        return true;
    }

    signed short nOwnerID = pItem->GetOwnerID();
    return nOwnerID == 0 || nOwnerID == nNeighborID;
}

bool CASGridTarget::ConvertUiFocusToBodyPart(unsigned int focus, Character::eBodyPart& bodyPart)
{
    switch (focus)
    {
        case CAS_UI_FOCUS_BODY_HAIR:
        case CAS_UI_FOCUS_FASHION_HEAD_HAIR:
            bodyPart = Character::kSIM_HAIR_TSC6;
            break;
        case CAS_UI_FOCUS_FASHION_HEAD_FACIALFEATURE:
            bodyPart = Character::kSIM_FACIALFEATURE_TSC6;
            break;
        case CAS_UI_FOCUS_FASHION_HEAD_HATS:
            bodyPart = Character::kSIM_HAT_TSC6;
            break;
        case CAS_UI_FOCUS_FASHION_HEAD_GLASSES:
            bodyPart = Character::kSIM_GLASSES_TSC6;
            break;
        case CAS_UI_FOCUS_FASHION_TOP_UNDERSHIRTS:
            bodyPart = Character::kSIM_TORSO_TSC6;
            break;
        case CAS_UI_FOCUS_FASHION_BOTTOM_PANTS_SKIRTS:
            bodyPart = Character::kSIM_LOWERBODY_TSC6;
            break;
        case CAS_UI_FOCUS_FASHION_BOTTOM_SHOES:
            bodyPart = Character::kSIM_SHOES_TSC6;
            break;
        case CAS_UI_FOCUS_FASHION_ACCESSORIES_ARM:
            bodyPart = Character::kSIM_ARM_ACCESSORY_TSC6;
            break;
        case CAS_UI_FOCUS_FASHION_ACCESSORIES_WAIST:
            bodyPart = Character::kSIM_BELT_TSC6;
            break;
        case CAS_UI_FOCUS_FASHION_ACCESSORIES_JEWELRY:
            bodyPart = Character::kSIM_NECKLACE_EARRING_TSC6;
            break;
        default:
            return false;
    }

    return true;
}

bool CASGridTarget::ConvertUiFocusToBodyTextureType(unsigned int focus, Sim::eTattooLocation& tattooLocation)
{
    switch (focus)
    {
        case CAS_UI_FOCUS_FASHION_HEAD_FACIALTATTOO:
            tattooLocation = Sim::kTATTOO_FACE;
            break;
        default:
            return false;
    }

    return true;
}

Character::eBodyPart CASGridTarget::GetCurrentUIFocusBodyPart()
{
    Character::eBodyPart bodyPart = Character::kSIM_UNUSED_BODY_PART_TSC6;
    ConvertUiFocusToBodyPart(m_partUIFocus, bodyPart);
    return bodyPart;
}

char* CASGridTarget::GetNewInventoryList()
{
    int numItems = m_partList.size();
    if (numItems == 0)
    {
        return NULL;
    }

    char* retData = (char*)SimsAptMalloc(numItems * kGRID_STRING_ELEMENT_SIZE + 1);
    strcpy(retData, "");
    char* retInsert = retData;

    for (int i = 0; i < numItems; i++)
    {
        if (m_partList[i].m_nClothingItemInstanceID > 0)
        {
            Sprintf(retInsert, i < 10 ? "0%d," : "%d,", i);
            retInsert += strlen(retInsert);
        }
    }

    return retData;
}

char* CASGridTarget::GetDeletableList()
{
    int numItems = m_partList.size();
    if (numItems == 0)
    {
        return NULL;
    }

    char* retData = (char*)SimsAptMalloc(numItems * kGRID_STRING_ELEMENT_SIZE + 1);
    strcpy(retData, "");
    char* retInsert = retData;

    for (int i = 0; i < numItems; i++)
    {
        if ((m_partList[i].m_nFlags & Sim::ClothingSetIndexInfo::kFlagUndeletable) == 0)
        {
            Sprintf(retInsert, i < 10 ? "0%d," : "%d,", i);
            retInsert += strlen(retInsert);
        }
    }

    return retData;
}

bool CASGridTarget::ConvertCurUIFocusToChangeEvent(int& changeEvent)
{
    bool retResult = true;
    switch (m_partUIFocus)
    {
        case CAS_UI_FOCUS_BODY_HAIR:
        case CAS_UI_FOCUS_FASHION_HEAD_HAIR:
            changeEvent = CasEventChangeCharacter::HAIR;
            break;
        case CAS_UI_FOCUS_FASHION_HEAD_FACIALTATTOO:
            changeEvent = CasEventChangeCharacter::TATTOO_FACE;
            break;
        case CAS_UI_FOCUS_FASHION_HEAD_FACIALFEATURE:
            if (IsCharacterMale())
            {
                changeEvent = CasEventChangeCharacter::FACIAL_FEATURE;
            }
            else
            {
                retResult = false;
            }
            break;
        case CAS_UI_FOCUS_FASHION_HEAD_HATS:
            changeEvent = CasEventChangeCharacter::HAT;
            break;
        case CAS_UI_FOCUS_FASHION_HEAD_GLASSES:
            changeEvent = CasEventChangeCharacter::GLASSES;
            break;
        case CAS_UI_FOCUS_FASHION_TOP_UNDERSHIRTS:
            changeEvent = CasEventChangeCharacter::INNER_LAYER_TORSO;
            break;
        case CAS_UI_FOCUS_FASHION_BOTTOM_PANTS_SKIRTS:
            changeEvent = CasEventChangeCharacter::LOWERBODY;
            break;
        case CAS_UI_FOCUS_FASHION_BOTTOM_SHOES:
            changeEvent = CasEventChangeCharacter::SHOES;
            break;
        case CAS_UI_FOCUS_FASHION_ACCESSORIES_ARM:
            changeEvent = CasEventChangeCharacter::ARM_ACCESSORY;
            break;
        case CAS_UI_FOCUS_FASHION_ACCESSORIES_WAIST:
            changeEvent = CasEventChangeCharacter::BELT;
            break;
        case CAS_UI_FOCUS_FASHION_ACCESSORIES_JEWELRY:
            changeEvent = CasEventChangeCharacter::NECKLACE_EARRING;
            break;
        default:
            retResult = false;
            break;
    }

    return retResult;
}

int CASGridTarget::ConvertCurUIFocusToCharDescriptionField(CasSimDescription* pSimDesc)
{
    int currSelection;
    Character::eBodyPart bodyPart;
    Sim::eTattooLocation tattooLocation;

    if (ConvertUiFocusToBodyPart(m_partUIFocus, bodyPart))
    {
        currSelection = pSimDesc->GetClothingSetUIIndex(bodyPart);
    }
    else if (ConvertUiFocusToBodyTextureType(m_partUIFocus, tattooLocation))
    {
        currSelection = pSimDesc->GetTattooIndex(tattooLocation);
    }
    else
    {
        currSelection = 0;
    }

    return currSelection;
}

void CASGridTarget::CreateSelectionShaders()
{
    m_pIconShaders[0] = _shaderman.AddRef(kShader_cas_csl_icon00, NULL, 0);
    m_pIconShaders[1] = _shaderman.AddRef(kShader_cas_csl_icon01, NULL, 0);
    m_pIconShaders[2] = _shaderman.AddRef(kShader_cas_csl_icon02, NULL, 0);
    m_pIconShaders[3] = _shaderman.AddRef(kShader_cas_csl_icon03, NULL, 0);
    m_pIconShaders[4] = _shaderman.AddRef(kShader_cas_csl_icon04, NULL, 0);
    m_pIconShaders[5] = _shaderman.AddRef(kShader_cas_csl_icon05, NULL, 0);
    m_pIconShaders[6] = _shaderman.AddRef(kShader_cas_csl_icon06, NULL, 0);
    m_pIconShaders[7] = _shaderman.AddRef(kShader_cas_csl_icon07, NULL, 0);
    m_pIconShaders[8] = _shaderman.AddRef(kShader_cas_csl_icon08, NULL, 0);
    m_pIconShaders[9] = _shaderman.AddRef(kShader_cas_csl_icon09, NULL, 0);
    m_pIconShaders[10] = _shaderman.AddRef(kShader_cas_csl_icon10, NULL, 0);
    m_pIconShaders[11] = _shaderman.AddRef(kShader_cas_csl_icon11, NULL, 0);
    m_pIconShaders[12] = _shaderman.AddRef(kShader_cas_csl_icon12, NULL, 0);
    m_pIconShaders[13] = _shaderman.AddRef(kShader_cas_csl_icon13, NULL, 0);
    m_pIconShaders[14] = _shaderman.AddRef(kShader_cas_csl_icon14, NULL, 0);
    m_pIconShaders[15] = _shaderman.AddRef(kShader_cas_csl_icon15, NULL, 0);
    m_pBlankShader = _shaderman.AddRef(kShader_cursor_color, NULL, 0);
}

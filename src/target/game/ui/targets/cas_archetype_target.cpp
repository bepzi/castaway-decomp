#include "target/game/ui/targets/cas_archetype_target.h"
#include "target/game/ui/targets/castarget_tsc6.h"
#include "target/game/ui/targets/tsupport.h"
#include "common/base/stdio/ea_printf.h"
#include <EASTL/memory.h>
#include <EASTL/internal/generic_iterator.h>
#include <EASTL/algorithm.h>
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"

const char* CASArchetypeTarget::GetTextVariableName(int n)
{
    if (n == 0)
        return "CHT_Title";
    if (n == 1)
        return "CHT_Name";
    return "CHT_Desc";
}

CASArchetypeTarget::CASArchetypeTarget(CasMediator& mediator)
    : m_selectedArchetype(Sim::kCHARACTER_ARCHETYPE_RANGER)
    , m_archetypeShaderTable("CHT_TypeIcon%s", Sim::kCHARACTER_ARCHETYPE_END, 1)
    , m_buttonFilter(0)
    , m_storedSimDescription(false)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_WiiMoteToGridInteractor(9, "chtSel", NULL, NULL)
    , m_CursorTracker(-30, SCREEN_WIDTH, -35, SCREEN_HEIGHT)
    , m_CursorPoint(0.0f)
#endif
{
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &CASArchetypeTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &CASArchetypeTarget::SetVariable);
    m_getlocFtor =
        makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &CASArchetypeTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &CASArchetypeTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);

    m_className = "CASArchetypeTarget";
    UIObjectBaseInit();

    InstallGetLocalizableCommand("CHT_Title");
    InstallGetLocalizableCommand("CHT_Name");
    InstallGetLocalizableCommand("CHT_Desc");

    InstallGetVariableCommand("CHT_InitCell");
    InstallSetVariableCommand("CHT_Cancel");
    InstallSetVariableCommand("CHT_CurrCell");
    InstallSetVariableCommand("CHT_rgKey");
    InstallSetVariableCommand("CHT_rgOffSetX");
    InstallSetVariableCommand("CHT_rgOffSetY");
    InstallSetVariableCommand("CHT_rgSizeX");
    InstallSetVariableCommand("CHT_rgSizeY");
    InstallSetVariableCommand("CHT_Rollover");

    Install2DObject(m_archetypeShaderTable[Sim::kCHARACTER_ARCHETYPE_RANGER], kShader_arch_ranger, 0);
    Install2DObject(m_archetypeShaderTable[Sim::kCHARACTER_ARCHETYPE_TEACHER], kShader_arch_teacher, 0);
    Install2DObject(m_archetypeShaderTable[Sim::kCHARACTER_ARCHETYPE_MECHANIC], kShader_arch_mechanic, 0);
    Install2DObject(m_archetypeShaderTable[Sim::kCHARACTER_ARCHETYPE_EXECUTIVE], kShader_arch_executive, 0);
    Install2DObject(m_archetypeShaderTable[Sim::kCHARACTER_ARCHETYPE_CHEF], kShader_arch_chef, 0);
    Install2DObject(m_archetypeShaderTable[Sim::kCHARACTER_ARCHETYPE_MUSICIAN], kShader_arch_musician, 0);
    Install2DObject(m_archetypeShaderTable[Sim::kCHARACTER_ARCHETYPE_DOCTOR], kShader_arch_doctor, 0);
    Install2DObject("CHT_TitleIcon", kShader_arch_title, 0);

    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_CAS_CHT);
    mediator.AddListener(this);

    m_buttonFilter = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex())
                         ->AddFilter(0, "Cas_Archetype_Filter", EController::kDefaultFilterPriority);
    m_storedSimDescription.CopyFrom(*GetMediator()->GetSimState()->GetSimDescription());
}

CASArchetypeTarget::~CASArchetypeTarget()
{
    GetMediator()->RemoveListener(this);
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_CAS_CHT);
    _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex())->RemoveFilter(m_buttonFilter);
    UIObjectBaseClean();
}

void CASArchetypeTarget::SetVariable(const char* szCommand, const char* szParams)
{
    if (UIObjectBase::varcmp("CHT_CurrCell", szCommand))
    {
        Sscanf(szParams, "%d", &m_selectedArchetype);
        UIAUDIO::Instance()->PlaySound(kSample_ui_cas_browse);
    }
#if defined(EA_PLATFORM_REVOLUTION)
    else if (strcmp("CHT_rgKey", szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.AddKey(szParams);
    }
    else if (strcmp("CHT_rgOffSetX", szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.SetXOffset(AtoI(szParams));
    }
    else if (strcmp("CHT_rgOffSetY", szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.SetYOffset(AtoI(szParams));
    }
    else if (strcmp("CHT_rgSizeX", szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.SetSizeX(AtoI(szParams));
    }
    else if (strcmp("CHT_rgSizeY", szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.SetSizeY(AtoI(szParams));
    }
#endif
    else if (strcmp("CHT_Rollover", szCommand) == 0)
    {
        if (_globals.m_pOptionsRecon->m_bRumble)
        {
            _globals.m_pVibrate->VibrateMotorOne(0, 1.0f, 0.05f);
        }
    }
}

char* CASArchetypeTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(CASTargetTSC6::kCAS_UI_STRING_SIZE);
    retStr[0] = 0;

    if (UIObjectBase::varcmp("CHT_InitCell", szVar))
    {
#if defined(EA_PLATFORM_REVOLUTION)
        m_WiiMoteToGridInteractor.ResetSelectedRowCol();
#endif
        CasSimDescription* pSimDesc = GetMediator()->GetEditSimDescription();
        if (pSimDesc == NULL)
        {
            return retStr;
        }

        m_selectedArchetype = (Sim::eArchetype)pSimDesc->GetArchetype();
        Snprintf(retStr, CASTargetTSC6::kCAS_UI_STRING_SIZE, "%d", m_selectedArchetype);
    }

    retStr[CASTargetTSC6::kCAS_UI_STRING_SIZE - 1] = 0;
    strlen(retStr);
    return retStr;
}

unsigned short* CASArchetypeTarget::GetLocalizable(const char* szVar)
{
    unsigned short widestring[4096];
    unsigned short* pResultString;
    widestring[0] = 0;

    if (szVar[0] == '0' || szVar[0] == '1')
    {
        szVar++;
    }

    if (strncmp("CHT_Name", szVar, 8) == 0)
    {
        ParseNameText(m_selectedArchetype, widestring);
    }
    else if (strncmp("CHT_Desc", szVar, 8) == 0)
    {
        ParseDescriptionText(m_selectedArchetype, widestring);
    }
    else if (UIObjectBase::varcmp("CHT_Title", szVar))
    {
        ewcscpy(widestring, _globals.GetNewUIString("cas_arch_title", NULL));
    }
    else
    {
        return NULL;
    }

    ewcslen(widestring);
    UIQDTarget::UIQDSubstitutionStrings(widestring);
    ewcslen(widestring);

    pResultString = (unsigned short*)SimsAptMalloc((ewcslen(widestring) + 1) * sizeof(*pResultString));
    ewcscpy(pResultString, widestring);
    return pResultString;
}

void CASArchetypeTarget::ParseDescriptionText(Sim::eArchetype archetype, unsigned short* outStr)
{
    switch (archetype)
    {
        case Sim::kCHARACTER_ARCHETYPE_RANGER:
            ewcscpy(outStr, _globals.GetNewUIString("cas_arch_ranger_desc", NULL));
            break;
        case Sim::kCHARACTER_ARCHETYPE_TEACHER:
            ewcscpy(outStr, _globals.GetNewUIString("cas_arch_teacher_desc", NULL));
            break;
        case Sim::kCHARACTER_ARCHETYPE_MECHANIC:
            ewcscpy(outStr, _globals.GetNewUIString("cas_arch_mechanic_desc", NULL));
            break;
        case Sim::kCHARACTER_ARCHETYPE_EXECUTIVE:
            ewcscpy(outStr, _globals.GetNewUIString("cas_arch_executive_desc", NULL));
            break;
        case Sim::kCHARACTER_ARCHETYPE_CHEF:
            ewcscpy(outStr, _globals.GetNewUIString("cas_arch_chef_desc", NULL));
            break;
        case Sim::kCHARACTER_ARCHETYPE_MUSICIAN:
            ewcscpy(outStr, _globals.GetNewUIString("cas_arch_musician_desc", NULL));
            break;
        case Sim::kCHARACTER_ARCHETYPE_DOCTOR:
            ewcscpy(outStr, _globals.GetNewUIString("cas_arch_doctor_desc", NULL));
            break;
        default:
            ewcscpy(outStr, (const unsigned short*)L"");
            break;
    }
}

void CASArchetypeTarget::ParseNameText(Sim::eArchetype archetype, unsigned short* outStr)
{
    if (IsCharacterMale())
    {
        switch (archetype)
        {
            case Sim::kCHARACTER_ARCHETYPE_RANGER:
                ewcscpy(outStr, _globals.GetNewUIString("cas_arch_ranger_m", NULL));
                break;
            case Sim::kCHARACTER_ARCHETYPE_TEACHER:
                ewcscpy(outStr, _globals.GetNewUIString("cas_arch_teacher_m", NULL));
                break;
            case Sim::kCHARACTER_ARCHETYPE_MECHANIC:
                ewcscpy(outStr, _globals.GetNewUIString("cas_arch_mechanic_m", NULL));
                break;
            case Sim::kCHARACTER_ARCHETYPE_EXECUTIVE:
                ewcscpy(outStr, _globals.GetNewUIString("cas_arch_executive_m", NULL));
                break;
            case Sim::kCHARACTER_ARCHETYPE_CHEF:
                ewcscpy(outStr, _globals.GetNewUIString("cas_arch_chef_m", NULL));
                break;
            case Sim::kCHARACTER_ARCHETYPE_MUSICIAN:
                ewcscpy(outStr, _globals.GetNewUIString("cas_arch_musician_m", NULL));
                break;
            case Sim::kCHARACTER_ARCHETYPE_DOCTOR:
                ewcscpy(outStr, _globals.GetNewUIString("cas_arch_doctor_m", NULL));
                break;
            default:
                ewcscpy(outStr, (const unsigned short*)L"");
                break;
        }
    }
    else
    {
        switch (archetype)
        {
            case Sim::kCHARACTER_ARCHETYPE_RANGER:
                ewcscpy(outStr, _globals.GetNewUIString("cas_arch_ranger_f", NULL));
                break;
            case Sim::kCHARACTER_ARCHETYPE_TEACHER:
                ewcscpy(outStr, _globals.GetNewUIString("cas_arch_teacher_f", NULL));
                break;
            case Sim::kCHARACTER_ARCHETYPE_MECHANIC:
                ewcscpy(outStr, _globals.GetNewUIString("cas_arch_mechanic_f", NULL));
                break;
            case Sim::kCHARACTER_ARCHETYPE_EXECUTIVE:
                ewcscpy(outStr, _globals.GetNewUIString("cas_arch_executive_f", NULL));
                break;
            case Sim::kCHARACTER_ARCHETYPE_CHEF:
                ewcscpy(outStr, _globals.GetNewUIString("cas_arch_chef_f", NULL));
                break;
            case Sim::kCHARACTER_ARCHETYPE_MUSICIAN:
                ewcscpy(outStr, _globals.GetNewUIString("cas_arch_musician_f", NULL));
                break;
            case Sim::kCHARACTER_ARCHETYPE_DOCTOR:
                ewcscpy(outStr, _globals.GetNewUIString("cas_arch_doctor_f", NULL));
                break;
            default:
                ewcscpy(outStr, (const unsigned short*)L"");
                break;
        }
    }
}

void CASArchetypeTarget::Update()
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

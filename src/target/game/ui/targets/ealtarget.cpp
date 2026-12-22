#include "target/game/ui/targets/ealtarget.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/helpdialog.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/targets/ingtarget.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/aptauxpceorgl.h"
#include "common/engine/manager/e_quickdataman.h"
#include <string.h>
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"

static const char* const EALTargetName = "EALTarget";
static const char* const EAL_exists = "EAL_exists";
static const char* const EAL_start = "EAL_start";
static const char* const EAL_end = "EAL_end";
static const char* const EAL_select = "EAL_select";
static const char* const EAL_cancel = "EAL_cancel";
static const char* const EAL_square = "EAL_square";
static const char* const EAL_circle = "EAL_circle";

static const int kEALReturnStringSize = 128;

EALTarget::EALTarget() : m_ControllerFilterID0(0), m_bInitialized(false), m_bDone(false), m_buttonCombo(0)
{
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &EALTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &EALTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &EALTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &EALTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);

    const char* name = EALTargetName;
    m_className = name;
    UIObjectBaseInit();

    InstallGetVariableCommand(EAL_exists);
    InstallSetVariableCommand(EAL_start);
    InstallSetVariableCommand(EAL_end);
    InstallSetVariableCommand(EAL_select);
    InstallSetVariableCommand(EAL_cancel);
    InstallSetVariableCommand(EAL_square);
    InstallSetVariableCommand(EAL_circle);

    InstallAudio(ING_SndCancel, kSample_sims_ea_logo);
    m_ControllerFilterID0 = pushAptButtonFilterALL(name);
    InstallUpdate(UIUpdateTable::eHighPriority);
    InstallCurrentLanguageLogoShader();
    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_Logo);
}

EALTarget::~EALTarget()
{
    UIObjectBaseClean();
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_Logo);
    popAptButtonFilter(m_ControllerFilterID0);
}

void EALTarget::SetVariable(const char* zVarName, const char*)
{
    if (varcmp(EAL_start, zVarName))
    {
        UIAUDIO::Instance()->PlaySound(kSample_sims_ea_logo);
    }
    else if (varcmp(EAL_end, zVarName))
    {
        m_bDone = true;
    }
    else if (varcmp(EAL_select, zVarName)) {}
    else if (varcmp(EAL_circle, zVarName)) {}
    else if (varcmp(EAL_cancel, zVarName)) {}
    else if (varcmp(EAL_square, zVarName))
    {
        m_buttonCombo = 0;
    }
}

char* EALTarget::GetVariable(const char* zVarName)
{
    char* pResultString = (char*)SimsAptMalloc(kEALReturnStringSize);
    memset(pResultString, 0, kEALReturnStringSize);
    if (varcmp(EAL_exists, zVarName))
    {
        m_bInitialized = true;
        strcpy(pResultString, "loaded");
    }
    strlen(pResultString);
    return pResultString;
}

unsigned short* EALTarget::GetLocalizable(const char*)
{
    unsigned short widestring[4096] = { 0 };
    return NULL;
}

void EALTarget::Update() {}

bool EALTarget::IsDone() { return m_bDone; }

void EALTarget::InstallCurrentLanguageLogoShader()
{
    switch (_quickdataman.GetCurrentLanguage())
    {
        case kLanguageDefault:
        case kLanguageEnglish:
            Install2DObject("EAL_loc_txt", kShader_logo_text_en, 0);
            break;
        case kLanguageFrench:
            Install2DObject("EAL_loc_txt", kShader_logo_text_fr, 0);
            break;
        case kLanguageGerman:
            Install2DObject("EAL_loc_txt", kShader_logo_text_de, 0);
            break;
        case kLanguageItalian:
            Install2DObject("EAL_loc_txt", kShader_logo_text_it, 0);
            break;
        case kLanguageSpanish:
            Install2DObject("EAL_loc_txt", kShader_logo_text_es, 0);
            break;
        case kLanguageDutch:
            Install2DObject("EAL_loc_txt", kShader_logo_text_nl, 0);
            break;
        case kLanguageDanish:
            Install2DObject("EAL_loc_txt", kShader_logo_text_da, 0);
            break;
        case kLanguageSwedish:
            Install2DObject("EAL_loc_txt", kShader_logo_text_sv, 0);
            break;
        case kLanguageNorwegian:
            Install2DObject("EAL_loc_txt", kShader_logo_text_no, 0);
            break;
        case kLanguagePolish:
            Install2DObject("EAL_loc_txt", kShader_logo_text_pl, 0);
            break;
        case kLanguageFinnish:
            Install2DObject("EAL_loc_txt", kShader_logo_text_fi, 0);
            break;
        case kLanguagePortuguese:
            Install2DObject("EAL_loc_txt", kShader_logo_text_pr, 0);
            break;
        case kLanguageGreek:
            Install2DObject("EAL_loc_txt", kShader_logo_text_gr, 0);
            break;
        default:
            break;
    }
}

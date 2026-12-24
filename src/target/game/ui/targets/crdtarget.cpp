#include "common/engine/graphics/e_window.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/targets/crdtarget.h"
#include "target/game/ui/targets/structdrawcbparams.h"
#include "target/game/ui/core/uiqd.h"
#include "target/game/aptstring.h"
#include "target/game/aptauxpceorgl.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/resource/e_rfont.h"
#include "common/engine/utility/e_ctrl.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/graphics/e_rc.h"
#include "common/base/core/e_array.h"
#include "common/engine/graphics/e_texture.h"
#include "common/engine/graphics/e_shaderdef.h"
#include "common/base/core/e_mat4.h"
#include "common/engine/graphics/e_texturedef.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/core/uireflow.h"
#include "common/engine/core/e_engine.h"
#include "common/base/core/wcharutil.h"
#include <cstring>
#include "target/game/ui/core/uiuserdrawcb.h"
#include "target/game/ui/targets/k2ytarget.h"
#include "target/game/ui/targets/m2mtarget.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"

enum CreditsState
{
    kCreditsStopped = 0,
    kCreditsScrolling = 1,
    kCreditsPaused = 2
};

static const int kCreditsFadeDurationMS = 250;
static const int kCreditsPhotoScrollFrames = 3600;
static const int kNumCreditsBlocks = 20;
static const int kCreditsTextSize = 5377;
static const int kCreditsFadeMaskSize = 64;

CRDTarget::CRDTarget(UIObjectBase* pCallingTarget)
    : m_CRDLoaded(false)
    , m_CRDActive(false)
    , m_tweenActive(false)
    , m_displayState(false)
    , m_pCallingTarget(pCallingTarget)
{
    UI_OBJECT_BASE_INIT(CRDTarget, "CRDTarget");
    InstallUpdate(UIUpdateTable::eHighPriority);
    InstallDraw(UIDrawTable::eLowPriority);

    InstallGetVariableCommand("CRD_exists");
    InstallGetVariableCommand("CRD_credits_done");
    InstallGetVariableCommand("CRD_flipbook_mode");

    InstallSetVariableCommand("CRD_show_callback");
    InstallSetVariableCommand("CRD_hide_callback");
    InstallSetVariableCommand("CRD_start_credits");
    InstallSetVariableCommand("CRD_end_credits");
    InstallSetVariableCommand("CRD_X_BUTTON");

    Install2DObject("CRD_background", kShader_ui_alpha_mask, 0);
    Install2DObject("CRD_team1", kShader_team_picture1, 0);
    Install2DObject("CRD_team2", kShader_team_picture2, 0);
    Install2DObject("CRD_team3", kShader_team_picture3, 0);
    Install2DObject("CRD_team4", kShader_team_picture4, 0);

    if (m_initialized)
    {
        m_userDrawCBFtor = new CBFunctor2<ERC*, structDrawCBparams*>;
        *m_userDrawCBFtor =
            makeFunctor((CBFunctor2<ERC*, structDrawCBparams*>*)NULL, *this, &CRDTarget::ScrollingCallback);
        m_pUserDrawCBTable->InstallEntry("CRD_credits_box", m_userDrawCBFtor, m_className);
    }

    m_filterId = pushAptButtonFilterALL("Credits - CRDTarget");
    m_creditsDone = 0;
    m_startCredits = kCreditsStopped;
    m_creditsStartTime = 0.0f;
    m_creditsFadeRange = 0.4f;
    renderSurface = NULL;
    prevWin = NULL;
    pAlphaTex = NULL;
    pShad = NULL;
    m_pCreditsText = NULL;
    m_nCreditsLineHeight = 0.0f;
    m_creditsSpeed = 1.0f;
    m_nNextBlock = 0;
    m_cheatState = false;

    win = new EWindow;
#if defined(EA_PLATFORM_REVOLUTION)
    CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "CRDTarget::HideCredits");
#endif
}

CRDTarget::~CRDTarget()
{
#if defined(EA_PLATFORM_REVOLUTION)
    if (m_CURRefID)
    {
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "CRDTarget::HideCredits");
    }
#endif

    popAptButtonFilter(m_filterId);

    if (m_cheatEnabled)
    {
        HidePhoto();
        m_cheatEnabled = false;
    }

    if (win)
    {
        SAFE_DELETE(win);
    }
    if (m_startCredits)
    {
        EndCredits();
    }

    if (m_CRDActive)
    {
        _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_Credits);
    }

    UIObjectBaseClean();
}

void CRDTarget::SetVariable(const char* szCommand, const char*)
{
    if (!strcmp("CRD_show_callback", szCommand))
    {
        m_tweenActive = false;
        StartCredits();
    }
    else if (!strcmp("CRD_hide_callback", szCommand))
    {
        m_tweenActive = false;
        if (m_pCallingTarget)
        {
            m_pCallingTarget->SetVariable("CRD_Completed", "0");
        }
    }
    else if (!strcmp("CRD_end_credits", szCommand))
    {
        HideCredits();
    }
    else if (!strcmp("CRD_X_BUTTON", szCommand))
    {
#if !defined(EA_PLATFORM_REVOLUTION)
        HideCredits();
#endif
    }
}

char* CRDTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(kReturnStringSize);
    retStr[0] = 0;

    if (!strcmp("CRD_exists", szVar))
    {
        m_CRDLoaded = true;
        strcpy(retStr, "loaded");
    }
    else if (!strcmp("CRD_credits_done", szVar))
    {
        Sprintf(retStr, "%d", m_creditsDone);
    }
    else if (!strcmp("CRD_flipbook_mode", szVar))
    {
        Sprintf(retStr, "%d", 0);
    }

    E_ASSERT(strlen(retStr) < kReturnStringSize);
    return retStr;
}

unsigned short* CRDTarget::GetLocalizable(const char*)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(kLocalizableStringSize * sizeof(*wideStr));
    wideStr[0] = 0;

    E_ASSERT(ewcslen(wideStr) < kLocalizableStringSize);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    E_ASSERT(ewcslen(wideStr) < kLocalizableStringSize);

    unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

void CRDTarget::Draw(ERC*) {}

void CRDTarget::Update()
{
    if (!m_CRDLoaded)
    {
        return;
    }
    if (!m_displayState)
    {
        return;
    }

    bool cheatState = _globals.IsPlayerCheatOn(EGlobal::kPlayerCheatCreditsPhoto);
    if (cheatState != m_cheatState)
    {
        m_cheatEnabled = !m_cheatEnabled;
        if (m_cheatEnabled)
        {
            ShowPhoto();
        }
        else
        {
            HidePhoto();
        }
        m_cheatState = cheatState;
    }

    if (!m_cheatEnabled)
    {
        return;
    }

    float interp = m_cheatTickCount / (float)kCreditsPhotoScrollFrames;
    m_cheatTickCount++;
    if (interp > 1.0f)
    {
        m_cheatEnabled = false;
        HidePhoto();
    }
    else
    {
        int pos = SCREEN_WIDTH * (1.0f - interp) + -1600.0f * interp;
        UIReflow reflow;
        reflow.ResetPosition("CRD_photo", pos, 24);
    }
}

void CRDTarget::ShowCredits()
{
    m_displayState = true;
    m_cheatEnabled = false;
    if (_globals.IsPlayerCheatOn(EGlobal::kPlayerCheatCreditsPhoto))
    {
        m_cheatState = true;
    }
    else
    {
        m_cheatState = false;
    }

    if (m_CRDActive)
    {
        return;
    }
    if (m_tweenActive)
    {
        return;
    }

    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_Credits);

    UIReflow reflow;
    reflow.OpenReflowBlock();
    reflow.Reflow_Id("CRD");
    reflow.Reflow_Alpha(0);
    reflow.Reflow_Id("CRD_background");
    reflow.Reflow_ColorOverride(0x77);
    reflow.SubmitReflowBlock();

    reflow.OpenTweenBlock("CRD", kCreditsFadeDurationMS, 0, "CRD_show_callback");
    reflow.Tween_Alpha(255);
    reflow.SubmitTweenBlock();

    m_CRDActive = true;
    m_tweenActive = true;
}

void CRDTarget::HideCredits()
{
#if defined(EA_PLATFORM_REVOLUTION)
    if (m_CURRefID)
    {
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "CRDTarget::HideCredits");
    }
#endif

    UIReflow reflow;
    if (m_CRDActive && !m_tweenActive)
    {
        reflow.OpenTweenBlock("CRD", kCreditsFadeDurationMS, 0, "CRD_hide_callback");
        reflow.Tween_Alpha(0);
        reflow.SubmitTweenBlock();
        m_tweenActive = true;
    }
}

void CRDTarget::StartCredits()
{
    if (m_startCredits == kCreditsStopped)
    {
        m_creditsStartTime = _sysclock.GetSec();
    }
    else if (m_startCredits == kCreditsScrolling)
    {
        EndCredits();
        m_creditsStartTime = _sysclock.GetSec();
    }

    m_startCredits = kCreditsScrolling;
    m_creditsDone = 0;
}

void CRDTarget::EndCredits()
{
    m_creditsDone = 1;
    m_startCredits = kCreditsStopped;

    if (pShad)
    {
        _pGfx->Destroy(pShad);
        pShad = NULL;
    }
    if (pAlphaTex)
    {
        _pGfx->Destroy(pAlphaTex);
        pAlphaTex = NULL;
    }
    if (renderSurface)
    {
        _pGfx->Destroy(renderSurface);
        renderSurface = NULL;
    }
    if (m_pCreditsText)
    {
        SAFE_DELETE_ARR(m_pCreditsText);
    }
}

void CRDTarget::CreateFadeMask()
{
    EShaderDef sd;

    def.xsize = kCreditsFadeMaskSize;
    def.ysize = kCreditsFadeMaskSize;
    def.bitsPerImagePixel = 32;
    def.imageFormat = E_TEX_IMAGE_RGBA;
    pAlphaTex = _pGfx->CreateTexture(def);

    int pitchX;
    int pitchY;
    pAlphaTex->UpdateBegin(E_TEXUPDATE_DISCARD);
    unsigned char* pPixel = (unsigned char*)pAlphaTex->UpdateMipLevel(0, pitchX, pitchY);
    for (int y = 0; y < kCreditsFadeMaskSize; y++)
    {
        for (int x = 0; x < kCreditsFadeMaskSize; x++)
        {
            pPixel[0] = 255;
            pPixel[1] = 255;
            pPixel[2] = 255;
            pPixel[3] = y * 255 / (kCreditsFadeMaskSize - 1);
            pPixel += 4;
        }
    }
    pAlphaTex->UpdateEnd();
    pAlphaTex->Invalidate();

    sd.geometryModes = 0;
    EShaderRenderPassDef& rpd = sd.rp[0];
    rpd.pTexture = pAlphaTex;
    rpd.rasterModes = E_RASTER_ALPHABLEND | E_RASTER_TEXTURE;
    rpd.combine = E_COMBINE_MODULATE;
    pShad = _pGfx->CreateShader(sd);
}

void CRDTarget::InitCreditsTextFetch()
{
    m_pCreditsText = new unsigned short[kCreditsTextSize];
    memset(m_pCreditsText, 0, kCreditsTextSize * sizeof(*m_pCreditsText));
    ewcscpy(m_pCreditsText, _globals.GetNewUIString("creditsblock0", NULL));
    m_pCreditsTextPos = m_pCreditsText;
    m_nNextBlock = 1;
}

void CRDTarget::ScrollingCallback(ERC* prc, const structDrawCBparams* params)
{
    bool drawnFirst;
    float curYoffset;
    float pghHeight;
    float firstHeight;
    float scrollAmount;
    float flashAlpha;
    unsigned short tmpChar16;
    unsigned short* curTextOffset;
    unsigned short* tmpTextOffset;
    char nextRow[16];
    int carryOverCount;
    EVec2 tl;
    EVec2 br;
    EVec4 vCol;
    EVec4 cTrans(0.0f);
    EVec4 cScale(1.0f);
    EMat4 tmpM;
    static EVec2 textWidHei;
    static float yBaseOffset;

    if (!m_startCredits || m_creditsDone)
    {
        return;
    }

    float fontSize = 14.0f;
    _globals.m_pFont->SetSize(fontSize, 1.0f, true);
    vCol = EVec4(1.0f, 1.0f, 1.0f, 1.0f);
    vCol.Mult(vCol, *params->nColourScale);
    vCol += *params->nColourTranslate;
    _globals.m_pFont->SetColor(vCol);
    flashAlpha = params->nColourScale->w + params->nColourTranslate->w;

    if (!m_pCreditsText)
    {
        m_nCreditsLineHeight = _globals.m_pFont->GetStringSize((const unsigned short*)L"Katrina", NULL, false).y;
        yBaseOffset = params->BR->y - m_nCreditsLineHeight;
        InitCreditsTextFetch();
    }

    prc->ZTest(false, E_ZTEST_LEQUAL, 0, 0);
    prc->StencilClear(0.0f, 0.0f, 1.0f, 1.0f, 0);
    prc->Stencil(E_STENCILWRITE_COLOR_ALPHA, E_STENCILTEST_NONE, 0);

    curYoffset = yBaseOffset;
    curTextOffset = m_pCreditsTextPos;
    drawnFirst = false;
    firstHeight = 0.0f;
    tmpM.Id();

    while (curYoffset <= params->BR->y - m_nCreditsLineHeight)
    {
        bool doDraw = false;
        tmpTextOffset = curTextOffset;
        while (*tmpTextOffset != 0 && *tmpTextOffset != L'\n' && *tmpTextOffset != L'\r')
        {
            doDraw = true;
            tmpTextOffset++;
        }

        if (*tmpTextOffset == L'\n' || *tmpTextOffset == L'\r')
        {
            if (doDraw)
            {
                prc->StencilClear(0.0f, 0.0f, 1.0f, 1.0f, 0);
                prc->Stencil(E_STENCILWRITE_COLOR_ALPHA, E_STENCILTEST_NONE, 0);

                tmpChar16 = *tmpTextOffset;
                *tmpTextOffset = 0;

                AptParagraph* pPgh = new AptParagraph;

                tl.y = 0.0f;
                tl.x = 0.0f;
                br.x = params->BR->x - params->TL->x;
                br.y = m_nCreditsLineHeight;
                tmpM.Translate(params->TL->x, curYoffset, 0.0f);

                float inLine = params->TL->y + (0.5f + m_creditsFadeRange / 2.0f) *
                                                   ((params->BR->y - m_nCreditsLineHeight) - params->TL->y);
                float outLine = params->TL->y + (0.5f - m_creditsFadeRange / 2.0f) *
                                                    ((params->BR->y - m_nCreditsLineHeight) - params->TL->y);
                if (curYoffset > inLine)
                {
                    cScale.w = 1.0f - (curYoffset - inLine) / ((params->BR->y - m_nCreditsLineHeight) - inLine);
                }
                else if (curYoffset < outLine)
                {
                    cScale.w = 1.0f - (outLine - curYoffset) / (outLine - params->TL->y);
                }
                else
                {
                    cScale.w = 1.0f;
                }
                cScale.w *= flashAlpha;

                pPgh->Build(tl, br, fontSize, vCol, AptStringAlignment_Center, curTextOffset);
                *tmpTextOffset = tmpChar16;

                if (pPgh->m_pLineList->m_pNext)
                {
                    while (tmpTextOffset != curTextOffset && pPgh->m_pLineList->m_pNext)
                    {
                        delete pPgh;
                        tmpTextOffset--;

                        while (tmpTextOffset != curTextOffset && *tmpTextOffset != L' ' && *tmpTextOffset != L'|')
                        {
                            tmpTextOffset--;
                        }

                        tmpChar16 = *tmpTextOffset;
                        *tmpTextOffset = 0;
                        pPgh = new AptParagraph;
                        pPgh->Build(tl, br, fontSize, vCol, AptStringAlignment_Center, curTextOffset);
                        *tmpTextOffset = tmpChar16;
                    }
                    *tmpTextOffset = L'\n';
                }

                pghHeight = pPgh->GetParagraphHeight();

                _globals.m_pFont->SetColor(vCol);
                _globals.m_pFont->Select(prc);
                prc->SetRasterModes(E_RASTER_ALPHABLEND | E_RASTER_TEXTURE, 0);
                prc->SetBlendMode(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_SRC, E_BLEND_DST, 0.95f, 0);
                pPgh->Draw(prc, &tmpM, &cScale, &cTrans);
                delete pPgh;

                curYoffset += pghHeight;
                if (!drawnFirst)
                {
                    firstHeight = pghHeight;
                }
            }
            else
            {
                curYoffset += m_nCreditsLineHeight;
                if (!drawnFirst)
                {
                    firstHeight = m_nCreditsLineHeight;
                }
            }
            drawnFirst = true;

            if (tmpTextOffset[0] == L'\r' && tmpTextOffset[1] == L'\r' && tmpTextOffset[2] == L'\n')
            {
                curTextOffset = tmpTextOffset + 3;
            }
            else if (tmpTextOffset[0] == L'\r' && tmpTextOffset[1] == L'\n')
            {
                curTextOffset = tmpTextOffset + 2;
            }
            else
            {
                curTextOffset = tmpTextOffset + 1;
            }
        }
        else
        {
            char numStr[8];
            strcpy(nextRow, "creditsblock");
            Sprintf(numStr, "%d", m_nNextBlock);
            strcat(nextRow, numStr);

            m_nNextBlock = (m_nNextBlock + 1) % kNumCreditsBlocks;

            carryOverCount = tmpTextOffset - m_pCreditsTextPos;
            int curOffset = curTextOffset - m_pCreditsTextPos;
            memmove(m_pCreditsText, m_pCreditsTextPos, carryOverCount * sizeof(*m_pCreditsText));
            ewcscpy(m_pCreditsText + carryOverCount, _globals.GetNewUIString(nextRow, NULL));

            m_pCreditsTextPos = m_pCreditsText;
            curTextOffset = m_pCreditsTextPos + curOffset;
        }
    }

    if (m_startCredits == kCreditsPaused)
    {
        scrollAmount = 0.0f;
    }
    else
    {
        scrollAmount = (_dt * (params->BR->y - params->TL->y)) * 0.1f * m_creditsSpeed;
    }

    EController* pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    if (pCtrl->GetBtnDown(E_BTN_R, EController::kIgnoreFilters))
    {
        scrollAmount *= 5.0f;
    }
    else if (pCtrl->GetBtnDown(E_BTN_L, EController::kIgnoreFilters))
    {
        scrollAmount = 0.0f;
    }

    if (scrollAmount > firstHeight)
    {
        scrollAmount = firstHeight;
    }
    yBaseOffset -= scrollAmount;

    if (yBaseOffset < params->TL->y)
    {
        yBaseOffset += firstHeight;
        while (*m_pCreditsTextPos != L'\r' && *m_pCreditsTextPos != L'\n' && *m_pCreditsTextPos != 0)
        {
            m_pCreditsTextPos++;
        }

        if (*m_pCreditsTextPos == 0)
        {
            EndCredits();
        }
        else if (m_pCreditsTextPos[0] == L'\r' && m_pCreditsTextPos[1] == L'\r' && m_pCreditsTextPos[2] == L'\n')
        {
            m_pCreditsTextPos += 3;
        }
        else if (m_pCreditsTextPos[0] == L'\r' && m_pCreditsTextPos[1] == L'\n')
        {
            m_pCreditsTextPos += 2;
        }
        else
        {
            m_pCreditsTextPos += 1;
        }
    }
}

void CRDTarget::ShowPhoto()
{
    UIReflow reflow;
    reflow.OpenReflowBlock();
    reflow.Reflow_Id("CRD_photo");
    reflow.Reflow_Visibility(true);
    reflow.Reflow_X(SCREEN_WIDTH);
    reflow.SubmitReflowBlock();
    m_cheatTickCount = 0;
}

void CRDTarget::HidePhoto() const
{
    UIReflow reflow;
    reflow.ResetVisibility("CRD_photo", false);
}

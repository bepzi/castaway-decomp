#include "target/game/aptstring.h"
#include "target/game/simulator/core/queue.h"
#include <math.h>
#include "common/base/core/e_math.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec4.h"
#include "common/base/core/wcharutil.h"
#include "common/engine/resource/e_rfont.h"
#include "common/engine/resource/rparticle.h"
#include "common/engine/core/e_engine.h"
#include "common/base/e_standard_macros.h"
#include "common/engine/resource/e_rshader.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/graphics/e_window.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/simulator/utility/bstring2.h"
#include "target/game/global.h"

Queue<LoadingFlashItems, 256> loadingQueue;

static EVec4 WT_COLOR = EVec4(0.0f, 0.0625f, 0.53125f, 1.0f);
EMat4 AptFormat::s_restoreMatrix;

static const float kBlinkMinAlpha = 0.18f;
static const float kWaveAngleSpeed = 560.0f;
static const float kWaveAngleRange = 256.0f;
static const float kBulgeLettersPerSecond = 15.0f;
static const float kTipsyTicksPerSecond = 60.0f;
static const float kRevealLettersPerSecond = 5.0f;
static const int kNumFontFXPositions = 128;

static const float kTagPercentScale = 2.56f;
static const float kMinFontTagScale = 0.25f;
static const int kMaxLineFeeds = 20;
static const int kMaxHexFieldWidth = 8;

AptFormat::AptFormat(AptWord* pWord)
    : m_bSize(false)
    , m_bColor(false)
    , m_bBlink(false)
    , m_bPulse(false)
    , m_RotMode(FMTROT_NONE)
    , m_bParticles(false)
    , m_bOutline(false)
    , m_bSearchlight(false)
    , m_bFormatEnabled(true)
    , m_fontSize(12.0f)
    , m_rotStartTime(0.0f)
    , m_pulseBaseSize(0.0f)
    , m_fontFXdata(NULL)
    , m_slightAngle(0.0f)
    , m_pWord(pWord)
{
    m_pvBlinkCycle = new EVec4(0.4f, 0.5f, 0.6f, 0.7f);
    m_pvPulseCycle = new EVec4(0.4f, 0.5f, 0.6f, 0.7f);
    m_vRotVal = EVec2(0.0f, 0.0f);
    m_pvColor = new EVec4;
    m_timeMarker = _sysclock.GetSec();
    m_vOutlineColor = EVec3(1.0f, 0.0f, 0.0f);
    m_vShadowColor = EVec3(0.0f);
}

AptFormat::~AptFormat()
{
    delete m_pvColor;
    delete m_pvPulseCycle;
    delete m_pvBlinkCycle;

    if (m_fontFXdata)
    {
        SAFE_DELETE(m_fontFXdata);
    }
}

void AptFormat::Draw(EMat4* trans, const EVec4* colourScale, const EVec4* colourTranslate)
{
    if (m_bSize)
    {
        gpFont->SetSize(m_fontSize, 1.0f, true);
    }

    if (!m_bFormatEnabled)
    {
        return;
    }

    if (m_bColor)
    {
        EVec4 tmpColor(*m_pvColor);
        if (colourScale && colourTranslate)
        {
            tmpColor.w *= colourScale->w;
            tmpColor.w += colourTranslate->w;
        }

        gpFont->SetColor(tmpColor);
    }

    if (m_bPulse && m_pvPulseCycle->x && m_pvPulseCycle->y && m_pvPulseCycle->z && m_pvPulseCycle->w &&
        m_pvPulseCycle->x < m_pvPulseCycle->y && m_pvPulseCycle->y < m_pvPulseCycle->z &&
        m_pvPulseCycle->z < m_pvPulseCycle->w)
    {
        float realTime = _sysclock.GetSec();
        float time = fmodf(realTime, m_pvPulseCycle->w);
        if (time < m_pvPulseCycle->x)
        {
            gpFont->SetSize(m_fontSize, 1.0f, true);
        }
        else if (time < m_pvPulseCycle->y)
        {
            gpFont->SetSize(m_fontSize - (time - m_pvPulseCycle->x) / (m_pvPulseCycle->y - m_pvPulseCycle->x) *
                                             (m_fontSize - m_pulseBaseSize),
                            1.0f, true);
        }
        else if (time >= m_pvPulseCycle->z)
        {
            gpFont->SetSize(m_pulseBaseSize + (time - m_pvPulseCycle->z) / (m_pvPulseCycle->w - m_pvPulseCycle->z) *
                                                  (m_fontSize - m_pulseBaseSize),
                            1.0f, true);
        }
    }

    EVec4 blinkColor;
    if (m_bBlink && m_pvBlinkCycle->x && m_pvBlinkCycle->y && m_pvBlinkCycle->z && m_pvBlinkCycle->w &&
        m_pvBlinkCycle->x < m_pvBlinkCycle->y && m_pvBlinkCycle->y < m_pvBlinkCycle->z &&
        m_pvBlinkCycle->z < m_pvBlinkCycle->w)
    {
        float realTime = _sysclock.GetSec();
        float time = fmodf(realTime, m_pvBlinkCycle->w);
        if (time >= m_pvBlinkCycle->z)
        {
            blinkColor = gpFont->GetColor();
            blinkColor.w = kBlinkMinAlpha + (1.0f - kBlinkMinAlpha) *
                                                ((time - m_pvBlinkCycle->z) / (m_pvBlinkCycle->w - m_pvBlinkCycle->z));
            gpFont->SetColor(blinkColor);
        }
        else if (time >= m_pvBlinkCycle->y)
        {
            blinkColor = gpFont->GetColor();
            blinkColor.w = kBlinkMinAlpha;
            gpFont->SetColor(blinkColor);
        }
        else if (time >= m_pvBlinkCycle->x)
        {
            blinkColor = gpFont->GetColor();
            blinkColor.w =
                1.0f - (1.0f - kBlinkMinAlpha) * ((time - m_pvBlinkCycle->x) / (m_pvBlinkCycle->y - m_pvBlinkCycle->x));
            gpFont->SetColor(blinkColor);
        }
    }

    if (m_RotMode != FMTROT_NONE && trans)
    {
        float realTime = _sysclock.GetSec();
        float time;
        float theta;
        if (m_rotStartTime == 0.0f)
        {
            m_rotStartTime = realTime;
        }

        switch (m_RotMode)
        {
            case FMTROT_NONE:
                break;

            case FMTROT_WORD_ROCK:
            case FMTROT_LETTER_ROCK:
                time = realTime - m_rotStartTime;
                theta = sinf(time * m_vRotVal[0]) * m_vRotVal[1];
                s_restoreMatrix = *trans;
                m_fontFXdata->effect = (m_RotMode == FMTROT_LETTER_ROCK) ? FONTFX_LETTER_ROTATE : FONTFX_WORD_ROTATE;
                m_fontFXdata->rotateEffect.angle = kFontFXAngleScale * theta;
                break;

            case FMTROT_LETTER_ROTATE:
                if (!m_fontFXdata)
                {
                    break;
                }

                time = fmodf(realTime - m_rotStartTime, m_vRotVal[1]);
                s_restoreMatrix = *trans;
                if (time < m_vRotVal[0])
                {
                    theta = TWO_PI * (0.5f + 0.5f * -cosf(PI * (time / m_vRotVal[0])));
                    if (fmodf(realTime - m_rotStartTime, 2.0f * m_vRotVal[1]) >= m_vRotVal[1])
                    {
                        theta = TWO_PI - theta;
                    }
                    m_fontFXdata->effect = FONTFX_LETTER_ROTATE;
                    m_fontFXdata->rotateEffect.angle = kFontFXAngleScale * theta;
                }
                else
                {
                    m_fontFXdata->effect = FONTFX_NONE;
                    m_fontFXdata->rotateEffect.angle = 0;
                }
                break;

            case FMTROT_RESTORE:
                *trans = s_restoreMatrix;
                break;
        }
    }

    float realtime;
    int wordLen = 1;
    int tmpPos;
    if (m_pWord->m_pString)
    {
        wordLen = ewcslen(m_pWord->m_pString);
    }

    if (!m_fontFXdata)
    {
        return;
    }

    switch (m_fontFXdata->effect)
    {
        case FONTFX_RUMBLE:
        {
            realtime = _sysclock.GetSec();
            if (realtime - m_timeMarker > 1.0f / m_fontFXdata->rumbleEffect.fps)
            {
                m_timeMarker = realtime;
                m_fontFXdata->rumbleEffect.randomSeed = (int)(256.0f * fmodf(realtime, 1.0f));
            }
            break;
        }

        case FONTFX_WAVE:
            m_fontFXdata->waveEffect.angle =
                (int)fmodf(kWaveAngleSpeed * (_sysclock.GetSec() - m_timeMarker), kWaveAngleRange);
            break;

        case FONTFX_BULGE:
        {
            realtime = _sysclock.GetSec();
            tmpPos = (int)(kBulgeLettersPerSecond * (realtime - m_timeMarker)) % (wordLen * 2);
            if (tmpPos > wordLen - 1)
            {
                tmpPos = wordLen * 2 - 1 - tmpPos;
            }
            m_fontFXdata->bulgeEffect.position = (tmpPos < kNumFontFXPositions) ? tmpPos : kNumFontFXPositions - 1;
            break;
        }

        case FONTFX_TIPSY:
        {
            realtime = kTipsyTicksPerSecond * (_sysclock.GetSec() - m_timeMarker);
            m_fontFXdata->tipsyEffect.timeLo = (int)realtime;
            m_fontFXdata->tipsyEffect.timeHi = ((int)realtime >> 8) & 0xFF;
            break;
        }

        case FONTFX_REVEAL:
        {
            realtime = _sysclock.GetSec();
            tmpPos = (int)(kRevealLettersPerSecond * (realtime - m_timeMarker) *
                           (m_fontFXdata->revealEffect.speed / 128.0f));
            if (tmpPos >= wordLen + m_fontFXdata->revealEffect.pause)
            {
                m_timeMarker = realtime;
                tmpPos = 0;
            }
            m_fontFXdata->revealEffect.position = (tmpPos < kNumFontFXPositions) ? tmpPos : kNumFontFXPositions - 1;
            break;
        }

#if defined(EA_PLATFORM_REVOLUTION)
        case FONTFX_NONE:
#endif
        case FONTFX_OUTLINE:
        case FONTFX_LETTER_ROTATE:
        case FONTFX_WORD_ROTATE:
            break;
    }
}

void AptFormat::ProcessParticles(ERC*, EMat4*, EVec2&, EVec2&, float, float) {}

void AptFormat::CopyForward(AptFormat* src)
{
    m_bSize = src->m_bSize;
    m_bColor = src->m_bColor;
    m_bBlink = src->m_bBlink;
    m_bPulse = src->m_bPulse;
    m_RotMode = src->m_RotMode;
    m_bParticles = src->m_bParticles;
    m_bOutline = src->m_bOutline;
    m_bSearchlight = src->m_bSearchlight;
    m_fontSize = src->m_fontSize;
    m_rotStartTime = src->m_rotStartTime;
    *m_pvBlinkCycle = *src->m_pvBlinkCycle;
    *m_pvPulseCycle = *src->m_pvPulseCycle;
    m_pulseBaseSize = src->m_pulseBaseSize;
    m_vRotVal = src->m_vRotVal;
    *m_pvColor = *src->m_pvColor;

    if (src->m_fontFXdata)
    {
        if (!m_fontFXdata)
        {
            m_fontFXdata = new fontFXcommand;
        }
        *m_fontFXdata = *src->m_fontFXdata;
    }

    m_timeMarker = src->m_timeMarker;
    m_vOutlineColor = src->m_vOutlineColor;
    m_slightAngle = src->m_slightAngle;
    m_vShadowColor = src->m_vShadowColor;
}

void AptWord::Draw(ERC* prc, EMat4* trans, const EVec4* colourScale, const EVec4* colourTranslate)
{
    EFontMatrixType rotType = E_MATTYPE_APPLYWORD;
    fontFXcommand* fontFXdata = NULL;
    EVec2 vPos(m_vWordPos);

    if (m_pFormat)
    {
        if (m_pFormatRestore && (m_pFormat->m_bColor || m_pFormat->m_bBlink))
        {
            *m_pFormatRestore->m_pvColor = gpFont->GetColor();
            m_pFormatRestore->m_bColor = true;
        }

        m_pFormat->Draw(trans, colourScale, colourTranslate);
        m_pFormat->ProcessParticles(prc, trans, vPos, m_vSize, colourScale ? colourScale->w : 1.0f,
                                    colourTranslate ? colourTranslate->w : 0.0f);

        if (m_pFormat->m_RotMode == FMTROT_LETTER_ROCK || m_pFormat->m_RotMode == FMTROT_LETTER_ROTATE)
        {
            rotType = E_MATTYPE_APPLYCHAR;
        }

        fontFXdata = m_pFormat->m_fontFXdata;
    }

    EVec4 c(gpFont->GetColor());
    EVec2 dsOffset(2.0f, 2.0f);
    EVec4 shadowColor;
    if (m_pFormat && m_pFormat->m_bOutline)
    {
        shadowColor = m_pFormat->m_vOutlineColor;
        shadowColor.w = c.w;
        gpFont->SetColor(shadowColor);

        fontFXcommand tmpFX;
        tmpFX.effect = FONTFX_OUTLINE;
        gpFont->Draw(prc, m_pString, vPos, E_FAX_CENTER, E_FAY_CENTER, NULL, trans, rotType, &tmpFX, false);
        gpFont->Draw(prc, m_pString, vPos + EVec2(1.25f * dsOffset.x, 0.0f), E_FAX_CENTER, E_FAY_CENTER, NULL, trans,
                     rotType, &tmpFX, false);
        gpFont->SetColor(c);
    }

    if (m_pFormat && m_pFormat->m_bSearchlight)
    {
        EVec2 sOffset(cosf(m_pFormat->m_slightAngle), sinf(m_pFormat->m_slightAngle));
        sOffset *= 2.0f;
        sOffset.y *= 0.5f;

        EMat4 slightMat;
        slightMat.RotateZ(ANGLE_DTOR(45.0f));
        sOffset = slightMat.VectorRotate(EVec3(sOffset));
        m_pFormat->m_slightAngle += 4.0f * _dt / sOffset.Mag();

        dsOffset.x *= sOffset.x;
        dsOffset.y *= sOffset.y;
        if (trans)
        {
            trans->d[3][0] += dsOffset.x;
            trans->d[3][1] += dsOffset.y;
        }
        else
        {
            vPos += dsOffset;
        }

        shadowColor = m_pFormat->m_vShadowColor;
        shadowColor.w = c.w;
        gpFont->SetColor(shadowColor);
        gpFont->Draw(prc, m_pString, vPos, E_FAX_CENTER, E_FAY_CENTER, NULL, trans, rotType, fontFXdata, false);
        gpFont->SetColor(c);

        if (trans)
        {
            trans->d[3][0] -= dsOffset.x;
            trans->d[3][1] -= dsOffset.y;
        }
    }
    else if (c.x > 0.5f && c.y > 0.5f && c.z > 0.5f)
    {
        shadowColor = _BLACK;
        shadowColor.w = c.w;
        gpFont->SetColor(shadowColor);

        float oldTransX = trans->d[3][0];
        float oldTransY = trans->d[3][1];
        trans->d[3][0] = oldTransX + dsOffset.x;
        trans->d[3][1] = oldTransY + dsOffset.y;
        gpFont->Draw(prc, m_pString, vPos, E_FAX_CENTER, E_FAY_CENTER, NULL, trans, rotType, fontFXdata, false);

        trans->d[3][0] = oldTransX;
        trans->d[3][1] = oldTransY;
        gpFont->SetColor(c);
    }

    gpFont->Draw(prc, m_pString, vPos, E_FAX_CENTER, E_FAY_CENTER, NULL, trans, rotType, fontFXdata, false);

    if (m_pFormat && m_pFormatRestore)
    {
        m_pFormatRestore->Draw(trans, colourScale, colourTranslate);
    }
}

void AptWord::SetWord(const unsigned short* wordOrLine, int nChar16, EVec2& vPos)
{
    m_vWordPos = vPos;
    unsigned short* oldString = m_pString;

    unsigned short* newText = (unsigned short*)MainHeap()->MallocWrapper((nChar16 + 1) * sizeof(*newText), 0);
    ewcsncpy(newText, wordOrLine, nChar16);
    newText[nChar16] = 0;
    m_pString = newText;
    m_vSize = gpFont->GetStringSize(newText, NULL, false);

    if (oldString)
    {
        MainHeap()->Free(oldString);
    }
}

void AptWord::Resize(float restoreSize)
{
    if (m_pFormat && (m_pFormat->m_bSize || m_pFormat->m_bPulse))
    {
        gpFont->SetSize(m_pFormat->m_fontSize, 1.0f, true);
        m_vSize = gpFont->GetStringSize(m_pString, NULL, false);
        gpFont->SetSize(restoreSize, 1.0f, true);
    }
}

void AptWord::InsertSpace()
{
    int len = ewcslen(m_pString) + 2;
    unsigned short* newText = (unsigned short*)MainHeap()->MallocWrapper(len * sizeof(*newText), 0);
    ewcscpy(newText, m_pString);
    ewcscat(newText, (const unsigned short*)L" ");
    MainHeap()->Free(m_pString);
    m_pString = newText;

    if (m_pFormat && (m_pFormat->m_bSize || m_pFormat->m_bPulse))
    {
        gpFont->SetSize(m_pFormat->m_fontSize, 1.0f, true);
    }

    m_vSize = gpFont->GetStringSize(m_pString, NULL, false);

    if (m_pFormatRestore && m_pFormatRestore->m_bSize)
    {
        gpFont->SetSize(m_pFormatRestore->m_fontSize, 1.0f, true);
    }
}

void AptWord::AddSpace() { m_spaces++; }

void AptWord::AddLineFeed() { m_lineFeeds++; }

void AptWord::ForceFormat(const AptWord* carryOver)
{
    if (!m_pFormat)
    {
        m_pFormat = new AptFormat(this);
        m_pFormatRestore = new AptFormat(this);
    }

    if (!carryOver)
    {
        return;
    }

    if (carryOver->m_pFormat)
    {
        m_pFormat->CopyForward(carryOver->m_pFormat);
    }
    if (carryOver->m_pFormatRestore)
    {
        m_pFormatRestore->CopyForward(carryOver->m_pFormatRestore);
    }
}

static float GetPixelXSize()
{
    float xSize = 1.0f;
    return 0.93333334f * xSize;
}

void AptShaderWord::Draw(ERC* prc, EMat4* trans, const EVec4* colourScale, const EVec4* colourTranslate)
{
    EVec4 color(1.0f);
    float rectListArgs[16];
    ERShader* buttonShader = UIButtonImages::GetButtonShader(m_buttonIndex);
    if (!buttonShader)
    {
        return;
    }

    if (m_pFormat)
    {
        m_pFormat->Draw(trans, colourScale, colourTranslate);
    }

    if (colourScale && colourTranslate)
    {
        color.w = color.w * colourScale->w + colourTranslate->w;
    }

    m_vSize.y = gpFont->GetStringSize(BString2::s_empty.c_str(), NULL, false).y;
    if (m_vSize.y < UIButtonImages::GetButtonMinSize(m_buttonIndex))
    {
        m_vSize.y = UIButtonImages::GetButtonMinSize(m_buttonIndex);
    }

    m_vSize.x = m_vSize.y / GetPixelXSize();

    EVec2 vPos(m_vWordPos);
    buttonShader->Select(prc, 0);

    rectListArgs[0] = -0.5f * m_vSize.x;
    rectListArgs[1] = -0.5f * m_vSize.y;
    rectListArgs[2] = -rectListArgs[0];
    rectListArgs[3] = -rectListArgs[1];
    vPos = (*trans)[0] * (vPos.x - 0.5f * m_spaceWidth) + (*trans)[1] * vPos.y;

    rectListArgs[4] = 0.0f;
    rectListArgs[5] = 1.0f;
    rectListArgs[6] = 1.0f;
    rectListArgs[7] = 0.0f;

    E3DWindow* win3D = EWindow::GetCurrent3DWindow();
    EMat4 mIdentityTemp;
    const EMat4& proj = win3D ? win3D->GetNormalizedProjection() : mIdentityTemp;
    rectListArgs[8] = (*trans)[0].x * proj[0].x;
    rectListArgs[9] = (*trans)[0].y * proj[1].y;
    rectListArgs[10] = ((*trans)[3].x + vPos.x) * proj[0].x + proj[3].x;
    rectListArgs[11] = 0.0f;
    rectListArgs[12] = (*trans)[1].x * proj[0].x;
    rectListArgs[13] = (*trans)[1].y * proj[1].y;
    rectListArgs[14] = ((*trans)[3].y + vPos.y) * proj[1].y + proj[3].y;
    rectListArgs[15] = 0.0f;

    prc->RectListRot(1, rectListArgs, color, 0.0f);
    gpFont->Select(prc);

    if (m_pFormat && m_pFormatRestore)
    {
        m_pFormatRestore->Draw(NULL, colourScale, colourTranslate);
    }
}

void AptShaderWord::Resize(float restoreSize)
{
    if (!m_pFormat)
    {
        return;
    }
    if (!m_pFormat->m_bSize && !m_pFormat->m_bPulse)
    {
        return;
    }

    gpFont->SetSize(m_pFormat->m_fontSize, 1.0f, true);
    m_vSize.y = gpFont->GetStringSize(BString2::s_empty.c_str(), NULL, false).y;
    if (m_vSize.y < UIButtonImages::GetButtonMinSize(m_buttonIndex))
    {
        m_vSize.y = UIButtonImages::GetButtonMinSize(m_buttonIndex);
    }

    m_vSize.x = m_vSize.y / GetPixelXSize() + m_spaceWidth;

    gpFont->SetSize(restoreSize, 1.0f, true);
}

void AptShaderWord::SetShader(int buttonIndex)
{
    m_buttonIndex = buttonIndex;
    m_vSize.y = gpFont->GetStringSize(BString2::s_empty.c_str(), NULL, false).y;
    if (m_vSize.y < UIButtonImages::GetButtonMinSize(m_buttonIndex))
    {
        m_vSize.y = UIButtonImages::GetButtonMinSize(m_buttonIndex);
    }
    m_vSize.x = m_vSize.y / GetPixelXSize() + m_spaceWidth;
}

void AptShaderWord::InsertSpace()
{
    if (m_pFormat && (m_pFormat->m_bSize || m_pFormat->m_bPulse))
    {
        gpFont->SetSize(m_pFormat->m_fontSize, 1.0f, true);
    }

    AptWord tWord;
    EVec2 tPos(0.5f, 0.5f);
    tWord.SetWord((const unsigned short*)L" ", 1, tPos);
    m_spaceWidth = tWord.m_vSize.x;
    m_vSize.x += m_spaceWidth;

    if (m_pFormatRestore)
    {
        gpFont->SetSize(m_pFormatRestore->m_fontSize, 1.0f, true);
    }
}

void AptLine::AddWord(AptWord* newWord)
{
    if (!m_pWordList)
    {
        m_pWordList = newWord;
    }
    else
    {
        AptWord* word = m_pWordList;
        while (word->m_pNext)
        {
            word = word->m_pNext;
        }
        word->m_pNext = newWord;
    }

    newWord->m_pLine = this;
}

AptWord* AptLine::UnlinkWord(const AptWord* pWord)
{
    AptWord* pPrev = NULL;
    AptWord* pTmp = m_pWordList;
    while (pTmp && pTmp != pWord)
    {
        pPrev = pTmp;
        pTmp = pTmp->m_pNext;
    }

    if (pTmp && pPrev)
    {
        pPrev->m_pNext = pTmp->m_pNext;
    }
    else if (pTmp)
    {
        m_pWordList = pTmp->m_pNext;
    }

    return pTmp;
}

void AptLine::Draw(ERC* prc, EMat4* trans, const EVec4* colourScale, const EVec4* colourTranslate)
{
    if (m_pWordList)
    {
        AptWord* word = m_pWordList;
        while (word)
        {
            AptWord* next = word->m_pNext;
            word->Draw(prc, trans, colourScale, colourTranslate);
            word = next;
        }
    }
}

void AptParagraph::Draw(ERC* prc, EMat4* trans, const EVec4* colourScale, const EVec4* colourTranslate)
{
    if (m_pLineList)
    {
        AptLine* line = m_pLineList;
        while (line)
        {
            AptLine* next = line->m_pNext;
            line->Draw(prc, trans, colourScale, colourTranslate);
            line = next;
        }
    }
}

void AptParagraph::AddLine(AptLine* newLine)
{
    if (!m_pLineList)
    {
        m_pLineList = newLine;
    }
    else
    {
        AptLine* line = m_pLineList;
        while (line->m_pNext)
        {
            line = line->m_pNext;
        }
        line->m_pNext = newLine;
    }

    newLine->m_pParagraph = this;
}

void AptParagraph::Empty()
{
    m_lineCount = 0;
    if (m_pLineList)
    {
        AptLine* line = m_pLineList;
        while (line)
        {
            AptLine* next = line->m_pNext;
            delete line;
            line = next;
        }
        m_pLineList = NULL;
    }
}

#define UNLINK_TAG(line, word, prev, next) \
    {                                      \
        if ((prev) == (word))              \
        {                                  \
            (prev) = (next);               \
        }                                  \
        delete (line)->UnlinkWord(word);   \
        (word) = (prev);                   \
    }

void AptParagraph::Build(EVec2& vTL,
                         EVec2& vBR,
                         float fontSize,
                         EVec4& vColor,
                         AptStringAlignment align,
                         unsigned short* inText)
{
    Empty();
    m_printWidth = 0.0f;
    EVec2 vCenter = (vTL + vBR) / 2.0f;
    unsigned short* ptr = inText;

    m_vTL = vTL;
    m_vBR = vBR;
    m_pParagraphPos = vCenter;
    m_alignment = align;
    *m_pvColor = vColor;
    m_fontSize = fontSize;

    EVec2 vSize;
    vSize.x = vBR.x - vTL.x;
    // POTENTIAL RETAIL BUG: assigns where it meant to subtract
    vSize.y = vBR.y = vTL.y;

    gpFont->SetSize(m_fontSize, 1.0f, true);
    EVec2 vTextSize = gpFont->GetStringSize(ptr, NULL, false);
    m_vTextSize.y = vTL.y;

    bool bControls;
    if (ewcsstr(ptr, (const unsigned short*)L"<"))
    {
        bControls = true;
    }
    else if (ewcschr(ptr, L'\n'))
    {
        bControls = true;
    }
    else
    {
        bControls = ewcschr(ptr, L'|') != NULL;
    }

    if (!bControls && vTextSize.x <= vSize.x)
    {
        AptLine* line = new AptLine;
        AddLine(line);
        AptWord* word = new AptWord;
        line->AddWord(word);

        float lineStart;
        if (m_alignment == AptStringAlignment_Left)
        {
            lineStart = vTL.x;
        }
        else if (m_alignment == AptStringAlignment_Right)
        {
            lineStart = vBR.x;
            lineStart -= vTextSize.x;
        }
        else
        {
            lineStart = vSize.x / 2.0f + vTL.x;
            lineStart -= vTextSize.x / 2.0f;
        }

        EVec2 vLinePos;
        vLinePos.x = lineStart + vTextSize.x / 2.0f;
        vLinePos.y = vTL.y + vTextSize.y / 2.0f;
        word->SetWord(ptr, ewcslen(ptr), vLinePos);
        m_vTextSize = word->m_vSize;
        m_printWidth = vTextSize.x;
        return;
    }

    AptLine* pWordLine = new AptLine;
    pWordLine->m_pParagraph = this;
    unsigned short* pEnd = ptr + ewcslen(ptr);

    while (ptr < pEnd)
    {
        unsigned short* pSpace = ptr;
        bool done = false;
        bool space = false;
        bool fakeHyphen = false;
        bool linefeed = false;
        bool embedded = false;
        bool endEmbedded = false;

        do
        {
            if (*++pSpace == L'\n')
            {
                linefeed = true;
            }

            if (IsSpaceW(*pSpace))
            {
                space = true;
            }
            else if (*pSpace == L'|')
            {
                fakeHyphen = true;
            }
            else if (*pSpace == L'<')
            {
                embedded = true;
            }
            else if (*pSpace == L'>')
            {
                endEmbedded = true;
            }
            else if (pSpace == pEnd)
            {
                done = true;
            }
        } while (!fakeHyphen && !space && !done && !embedded && !endEmbedded);

        AptWord* word = new AptWord;
        pWordLine->AddWord(word);

        int len;
        if (space || linefeed || embedded)
        {
            len = pSpace - ptr;
            word->SetWord(ptr, len, vCenter);
        }
        else if (endEmbedded)
        {
            len = pSpace - ptr + 1;
            word->SetWord(ptr, len, vCenter);
        }
        else if (fakeHyphen)
        {
            len = pSpace - ptr + 1;
            unsigned short* tempBuffer = new unsigned short[len];
            ewcsncpy(tempBuffer, ptr, len);
            tempBuffer[len - 1] = L'-';
            word->SetWord(tempBuffer, len, vCenter);
            delete[] tempBuffer;
        }
        else
        {
            len = ewcslen(ptr);
            word->SetWord(ptr, len, vCenter);
        }

        if (linefeed)
        {
            word->AddLineFeed();
        }

        ptr += len;
        while (IsSpaceW(*ptr))
        {
            if (*ptr == L'\n')
            {
                word->AddLineFeed();
            }
            else if (*ptr == L' ')
            {
                word->AddSpace();
            }
            ptr++;
        }
    }

    if (bControls)
    {
        AptWord* word = pWordLine->m_pWordList;
        AptWord* prev = word;
        AptWord* next;
        for (; word; prev = word, word = next)
        {
            next = word->m_pNext;
            if (!ewcsstr(word->m_pString, (const unsigned short*)L"<"))
            {
                continue;
            }

            if (!ewcsncmp(word->m_pString, (const unsigned short*)L"<COLOR_", 7) && ewcslen(word->m_pString) == 16 &&
                next)
            {
                EVec4 vColor(1.0f, 0.0f, 1.0f, 1.0f);
                vColor.w = GetWideHexValue(word->m_pString, 7, 2) / 255.0f;
                vColor.x = GetWideHexValue(word->m_pString, 9, 2) / 255.0f;
                vColor.y = GetWideHexValue(word->m_pString, 11, 2) / 255.0f;
                vColor.z = GetWideHexValue(word->m_pString, 13, 2) / 255.0f;

                next->ForceFormat(word);
                next->m_pFormat->m_bColor = true;
                next->m_pFormatRestore->m_bColor = true;
                *next->m_pFormat->m_pvColor = vColor;
                *next->m_pFormatRestore->m_pvColor = *m_pvColor;

                UNLINK_TAG(pWordLine, word, prev, next);
            }
            else if (!ewcsncmp(word->m_pString, (const unsigned short*)L"<FONT_", 5) && ewcslen(word->m_pString) == 9 &&
                     next)
            {
                float scale = GetWideHexValue(word->m_pString, 6, 2) / 255.0f;
                scale *= kTagPercentScale;
                if (scale < kMinFontTagScale)
                {
                    scale = kMinFontTagScale;
                }

                next->ForceFormat(word);
                next->m_pFormat->m_bSize = true;
                next->m_pFormatRestore->m_bSize = true;
                next->m_pFormat->m_fontSize = m_fontSize * scale;
                next->m_pFormatRestore->m_fontSize = m_fontSize;

                UNLINK_TAG(pWordLine, word, prev, next);
            }
            else if (!ewcsncmp(word->m_pString, (const unsigned short*)L"<BUTTON_", 8) &&
                     ewcslen(word->m_pString) == 11)
            {
                int whichButton = GetWideHexValue(word->m_pString, 8, 2);
                if (whichButton < 0 || whichButton >= UIButtonImages::kNumButtonImages)
                {
                    continue;
                }

                AptShaderWord* pShaderWord = new AptShaderWord;
                pShaderWord->SetShader(whichButton);
                pShaderWord->m_pNext = next;
                pShaderWord->m_spaces = word->m_spaces;
                pShaderWord->m_lineFeeds = word->m_lineFeeds;

                if (word->m_pFormat)
                {
                    pShaderWord->ForceFormat(word);
                    if (pShaderWord->m_pFormat->m_bSize || pShaderWord->m_pFormat->m_bPulse)
                    {
                        pShaderWord->Resize(m_fontSize);
                    }
                }

                if (pWordLine->m_pWordList == word)
                {
                    pWordLine->m_pWordList = pShaderWord;
                }
                else
                {
                    prev->m_pNext = pShaderWord;
                }
                delete word;
                word = pShaderWord;
            }
            else if (!ewcsncmp(word->m_pString, (const unsigned short*)L"<WT>", 4) && ewcslen(word->m_pString) == 4 &&
                     next)
            {
                EVec4 vColor(WT_COLOR);
                next->ForceFormat(word);
                next->m_pFormat->m_bColor = true;
                next->m_pFormatRestore->m_bColor = true;
                *next->m_pFormat->m_pvColor = vColor;
                *next->m_pFormatRestore->m_pvColor = *m_pvColor;

                UNLINK_TAG(pWordLine, word, prev, next);
            }
            else if (!ewcsncmp(word->m_pString, (const unsigned short*)L"<PULSE_", 7) &&
                     (ewcslen(word->m_pString) == 18 || ewcslen(word->m_pString) == 14) && next)
            {
                UNLINK_TAG(pWordLine, word, prev, next);
            }
            else if (!ewcsncmp(word->m_pString, (const unsigned short*)L"<ROCK_", 6) &&
                     ewcslen(word->m_pString) == 13 && next)
            {
                UNLINK_TAG(pWordLine, word, prev, next);
            }
            else if (!ewcsncmp(word->m_pString, (const unsigned short*)L"<ROTATE_", 8) &&
                     ewcslen(word->m_pString) == 13 && next)
            {
                UNLINK_TAG(pWordLine, word, prev, next);
            }
            else if (!ewcsncmp(word->m_pString, (const unsigned short*)L"<BLINK_", 7) &&
                     (ewcslen(word->m_pString) == 16 || ewcslen(word->m_pString) == 12) && next)
            {
                EVec4 cycle;
                if (ewcslen(word->m_pString) == 16)
                {
                    cycle.x = GetWideHexValue(word->m_pString, 7, 2) / 255.0f;
                    cycle.y = GetWideHexValue(word->m_pString, 9, 2) / 255.0f;
                    cycle.z = GetWideHexValue(word->m_pString, 11, 2) / 255.0f;
                    cycle.w = GetWideHexValue(word->m_pString, 13, 2) / 255.0f;
                }
                else
                {
                    cycle.x = GetWideHexValue(word->m_pString, 7, 2) / 255.0f;
                    cycle.y = 0.01f + cycle.x;
                    cycle.z = GetWideHexValue(word->m_pString, 9, 2) / 255.0f;
                    cycle.w = 0.01f + cycle.z;
                }

                cycle *= kTagPercentScale;
                if (0.0f == cycle.w || 0.0f == cycle.z || 0.0f == cycle.y || 0.0f == cycle.x || cycle.x >= cycle.y ||
                    cycle.y >= cycle.z || cycle.z >= cycle.w)
                {
                    cycle.x = 0.4f;
                    cycle.y = 0.5f;
                    cycle.z = 0.6f;
                    cycle.w = 0.7f;
                }

                next->ForceFormat(word);
                next->m_pFormat->m_bBlink = true;
                *next->m_pFormat->m_pvBlinkCycle = cycle;
                next->m_pFormat->m_bSize = false;
                next->m_pFormatRestore->m_bSize = false;

                UNLINK_TAG(pWordLine, word, prev, next);
            }
            else if (!ewcsncmp(word->m_pString, (const unsigned short*)L"<PARTICLE_", 10) &&
                     ewcslen(word->m_pString) == 13 && next)
            {
                UNLINK_TAG(pWordLine, word, prev, next);
            }
            else if (!ewcsncmp(word->m_pString, (const unsigned short*)L"<RUMBLE_", 8) &&
                     ewcslen(word->m_pString) == 13 && next)
            {
                UNLINK_TAG(pWordLine, word, prev, next);
            }
            else if (!ewcsncmp(word->m_pString, (const unsigned short*)L"<WAVE_", 6) &&
                     ewcslen(word->m_pString) == 11 && next)
            {
                UNLINK_TAG(pWordLine, word, prev, next);
            }
            else if (!ewcsncmp(word->m_pString, (const unsigned short*)L"<OUTLINE_", 9) &&
                     ewcslen(word->m_pString) == 16 && next)
            {
                UNLINK_TAG(pWordLine, word, prev, next);
            }
            else if (!ewcsncmp(word->m_pString, (const unsigned short*)L"<SEARCHLIGHT_", 13) &&
                     ewcslen(word->m_pString) == 20 && next)
            {
                UNLINK_TAG(pWordLine, word, prev, next);
            }
            else if (!ewcsncmp(word->m_pString, (const unsigned short*)L"<BULGE_", 7) &&
                     ewcslen(word->m_pString) == 12 && next)
            {
                UNLINK_TAG(pWordLine, word, prev, next);
            }
            else if (!ewcsncmp(word->m_pString, (const unsigned short*)L"<TIPSY>", 7) && next)
            {
                UNLINK_TAG(pWordLine, word, prev, next);
            }
            else if (!ewcsncmp(word->m_pString, (const unsigned short*)L"<REVEAL_", 8) &&
                     ewcslen(word->m_pString) == 13 && next)
            {
                UNLINK_TAG(pWordLine, word, prev, next);
            }
        }
    }

    float lineY = vTL.y;
    do
    {
        AptLine* line = new AptLine;
        AddLine(line);

        float lineSize = 0.0f;
        int lastWordLineFeeds = 0;
        float maxLineHeight = lineSize;
        bool bLargestIsFromFontTag = false;
        bool done = false;
        AptWord* word = pWordLine->m_pWordList;
        while (!done && word)
        {
            word->Resize(m_fontSize);
            if (0.0f == lineSize || lineSize + word->m_vSize.x < vSize.x)
            {
                pWordLine->m_pWordList = pWordLine->m_pWordList->m_pNext;
                if (pWordLine->m_pWordList)
                {
                    if (word->m_spaces)
                    {
                        word->InsertSpace();
                    }
                    if (word->m_lineFeeds)
                    {
                        done = true;
                    }
                }

                line->AddWord(word);
                word->m_pNext = NULL;
                lineSize += word->m_vSize.x;
                lastWordLineFeeds = word->m_lineFeeds;

                if (word->m_vSize.y > maxLineHeight)
                {
                    maxLineHeight = word->m_vSize.y;
                    if (word->m_pFormat && word->m_pFormat->m_bSize && word->m_pFormat->m_fontSize > m_fontSize)
                    {
                        bLargestIsFromFontTag = true;
                    }
                    else
                    {
                        bLargestIsFromFontTag = false;
                    }
                }

                if (lineSize > m_printWidth)
                {
                    m_printWidth = lineSize;
                }
            }
            else
            {
                done = true;
            }

            word = pWordLine->m_pWordList;
        }

        if (lineY == vTL.y && bLargestIsFromFontTag)
        {
            lineY -= (maxLineHeight - vTextSize.y) / 2.0f;
            m_vTextSize.y = lineY;
        }

        word = line->m_pWordList;
        while (word)
        {
            AptWord* next = word->m_pNext;
            word->m_vWordPos.y = lineY + maxLineHeight / 2.0f;
            word = next;
        }

        AptWord* lineWord = line->m_pWordList;
        float lineWidth = 0.0f;
        while (lineWord)
        {
            lineWidth += lineWord->m_vSize.x;
            lineWord = lineWord->m_pNext;
        }

        if (lineWidth > m_vTextSize.x)
        {
            m_vTextSize.x = lineWidth;
        }

        float lineStart;
        if (m_alignment == AptStringAlignment_Left)
        {
            lineStart = vTL.x;
        }
        else if (m_alignment == AptStringAlignment_Right)
        {
            lineStart = vBR.x;
            lineStart -= lineWidth;
        }
        else
        {
            lineStart = vSize.x / 2.0f + vTL.x;
            lineStart -= lineWidth / 2.0f;
        }

        lineWord = line->m_pWordList;
        while (lineWord)
        {
            AptWord* next = lineWord->m_pNext;
            float wordWidth = lineWord->m_vSize.x;
            lineWord->m_vWordPos.x = lineStart + wordWidth / 2.0f;
            lineStart += wordWidth;
            lineWord = next;
        }

        lineY += maxLineHeight;
        lineY += GetLineGap();
        m_lineCount++;

        if (lastWordLineFeeds > 0)
        {
            if (lastWordLineFeeds > kMaxLineFeeds)
            {
                lastWordLineFeeds = kMaxLineFeeds;
            }

            while (lastWordLineFeeds > 1)
            {
                lineY += vTextSize.y;
                lastWordLineFeeds--;
            }
        }
    } while (pWordLine->m_pWordList);

    m_vTextSize.y = lineY - m_vTextSize.y;
    m_vTextSize.y -= GetLineGap();
    delete pWordLine;
}

int AptParagraph::GetWideHexValue(const unsigned short* str, int offset, int fieldWidth) const
{
    unsigned short buf[kMaxHexFieldWidth + 1];
    int value = 0;
    int len = ewcslen(str);
    E_ASSERT(offset + fieldWidth <= len);
    ewcsncpy(buf, str + offset, fieldWidth);
    buf[fieldWidth] = 0;

    value = 0;
    int power = 1;
    for (int pos = fieldWidth - 1; pos >= 0; pos--)
    {
        if (buf[pos] >= L'0' && buf[pos] <= L'9')
        {
            value += (buf[pos] - L'0') * power;
        }
        else if (buf[pos] >= L'A' && buf[pos] <= L'F')
        {
            value += (buf[pos] - L'A' + 10) * power;
        }
        else if (buf[pos] >= L'a' && buf[pos] <= L'f')
        {
            value += (buf[pos] - L'a' + 10) * power;
        }

        power *= 16;
    }

    return value;
}

int AptParagraph::GetHexValue(const char* str, int offset, int fieldWidth) const
{
    str += offset;

    int value = 0;
    int power = 1;
    for (int pos = fieldWidth - 1; pos >= 0; pos--)
    {
        if (str[pos] >= '0' && str[pos] <= '9')
        {
            value += (str[pos] - '0') * power;
        }
        else if (str[pos] >= 'A' && str[pos] <= 'F')
        {
            value += (str[pos] - 'A' + 10) * power;
        }
        else if (str[pos] >= 'a' && str[pos] <= 'f')
        {
            value += (str[pos] - 'a' + 10) * power;
        }

        power *= 16;
    }

    return value;
}

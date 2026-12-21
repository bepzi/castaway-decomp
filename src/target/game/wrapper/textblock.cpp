#include "target/game/wrapper/textblock.h"
#include "common/base/core/e_vec4.h"
#include "common/engine/resource/e_rfont.h"
#include "common/base/core/wcharutil.h"
#include "target/game/simulator/utility/bstring2.h"
#include <string.h>

void TextBlock::SetLayout(float fLineGap, bool bDropShadow, bool bVerticalCenter)
{
    SetLineGap(fLineGap);
    SetDropShadow(bDropShadow);
    SetVerticalCenter(bVerticalCenter);
    SetCenterJustify();
    SetDirty();
}

void TextBlock::Clear()
{
    m_pText = NULL;
    m_vPos = EVec2(0.0f);
    m_vDisplaySize = EVec2(0.0f);
    m_vDisplayPadSize = EVec2(0.0f);
    m_vActualSize = EVec2(0.0f);
    if (m_pvColor == NULL)
    {
        m_pvColor = new EVec4;
    }
    *m_pvColor = EVec4(1.0f);
    m_fShadowAlpha = 1.0f;
    m_fShadowSize = 2.0f;
    m_pFont = NULL;
    m_fFontSize = 0.0f;
    m_flags = 0;
    m_iScrollLine = 0;
    m_iDisplayLines = 0;
    m_iTotalLines = 0;
    m_fLineGap = 0.0f;
}

void TextBlock::DrawWrappedText(ERC* prc, EVec2& vPos, float fBottomY, float fAlpha)
{
    if (m_pText != NULL)
    {
        if (m_flags & kFlagDirty)
        {
            m_flags &= ~kFlagDirty;
            DrawWrappedText(NULL, vPos, fBottomY, 1.0f);
        }
        m_pFont->SetSize(m_fFontSize, 1.0f, true);
        EVec4 tColor(*m_pvColor);
        tColor.w *= fAlpha;
        if (tColor.w != 0.0f)
        {
            m_pFont->SetColor(tColor);
            m_pFont->Select(prc);
            float fWidth;
            float fLineInc = m_pFont->GetStringSize(BString2::s_empty.c_str(), NULL, true).y;
            fLineInc += m_fLineGap;
            const unsigned short* pStrCur;
            bool bGotLine;
            int iLineCnt = 0;
            pStrCur = m_pText;
            unsigned short sLine[256];
            EVec2 vNewStrW;
            int iSkippedLines = 0;
            EVec2 vCurTextPos(vPos);
            fWidth = m_vDisplaySize.x;
            if (fWidth != 0.0f)
            {
                fWidth -= 2.0f * m_vDisplayPadSize.x;
            }
            if ((m_flags & kFlagVerticalCenter) && prc != NULL)
            {
                vCurTextPos.y -= 0.5f * (m_iDisplayLines * fLineInc);
            }
            m_flags &= ~(kFlagPastBottom | kFlagScrolled);
            if (prc == NULL)
            {
                m_vActualSize = EVec2(0.0f);
                m_iDisplayLines = 0;
            }
            while (*pStrCur != 0)
            {
                int i = 0;
                memset(sLine, 0, sizeof(sLine));
                unsigned short* pBuffPos = sLine;
                bGotLine = false;
                int cPos0 = 0;
                float fWordW = 0.0f;
                while (*pStrCur != 0 && !bGotLine)
                {
                    *pBuffPos = *pStrCur;
                    if (*pStrCur == L'\n')
                    {
                        bGotLine = true;
                        pStrCur++;
                        continue;
                    }
                    vNewStrW = m_pFont->GetStringSize(pBuffPos, NULL, true);
                    if (IsSpaceW(*pStrCur))
                    {
                        cPos0 = i;
                        fWordW = 0.0f;
                    }
                    float fLastWw = vNewStrW.x;
                    fWordW += fLastWw;
                    if (fWidth > 0.0f && m_pFont->GetStringSize(sLine, NULL, true).x > fWidth)
                    {
                        int nCharsInWord = i - cPos0;
                        bGotLine = true;
                        iLineCnt++;
                        if (nCharsInWord != 0)
                        {
                            if (i - nCharsInWord == 0)
                            {
                                nCharsInWord = 0;
                                pStrCur--;
                            }
                            i -= nCharsInWord;
                            pStrCur -= nCharsInWord;
                            sLine[i] = 0;
                            i--;
                        }
                        else
                        {
                            sLine[i] = 0;
                            i--;
                        }
                    }
                    i++;
                    pBuffPos++;
                    pStrCur++;
                    if (i >= 254)
                    {
                        break;
                    }
                }
                if (bGotLine || sLine[0] != 0)
                {
                    sLine[i] = 0;
                    EVec2 vLineSize = m_pFont->GetStringSize(sLine, NULL, true);
                    if (prc == NULL && vLineSize.x > m_vActualSize.x)
                    {
                        m_vActualSize.x = vLineSize.x;
                    }
                    if (iSkippedLines >= m_iScrollLine)
                    {
                        if (prc != NULL)
                        {
                            EFontAlignX xAlign = E_FAX_LEFT;
                            if (!(m_flags & kFlagLeftJustify))
                            {
                                xAlign = E_FAX_CENTER;
                            }
                            EFontAlignY yAlign = E_FAY_TOP;
                            if (m_flags & kFlagAlignYCenter)
                            {
                                yAlign = E_FAY_CENTER;
                            }
                            if (m_flags & kFlagDropShadow)
                            {
                                m_pFont->DrawDs(prc, sLine, vCurTextPos, xAlign, yAlign, NULL, m_fShadowSize,
                                                m_fShadowAlpha * fAlpha, true);
                            }
                            else
                            {
                                m_pFont->Draw(prc, sLine, vCurTextPos, xAlign, yAlign, NULL, NULL, E_MATTYPE_APPLYCHAR,
                                              NULL, true);
                            }
                        }
                        vCurTextPos.x = vPos.x;
                        vCurTextPos.y += fLineInc;
                        if (prc == NULL)
                        {
                            m_iDisplayLines++;
                        }
                        if (vCurTextPos.y > fBottomY)
                        {
                            m_flags |= kFlagPastBottom;
                        }
                    }
                    else
                    {
                        iSkippedLines++;
                        m_flags |= kFlagScrolled;
                    }
                    if (prc == NULL)
                    {
                        m_vActualSize.y += fLineInc;
                    }
                }
            }
            if (prc == NULL)
            {
                m_iTotalLines = iLineCnt;
            }
        }
    }
}

void TextBlock::DrawText(ERC* prc, float fAlpha)
{
    EVec2 vTopLeft(m_vPos);
    EVec2 vCenter(m_vPos);
    if (!(m_flags & kFlagXPosCentered))
    {
        vCenter.x += 0.5f * m_vDisplaySize.x;
    }
    else
    {
        vTopLeft.x -= 0.5f * m_vDisplaySize.x;
    }
    if (!(m_flags & kFlagYPosCentered))
    {
        vCenter.y += 0.5f * m_vDisplaySize.y;
    }
    else
    {
        vTopLeft.y -= 0.5f * m_vDisplaySize.y;
    }
    EVec2 vPos(vTopLeft);
    if (!(m_flags & kFlagLeftJustify))
    {
        vPos.x = vCenter.x;
    }
    if (m_flags & kFlagVerticalCenter)
    {
        vPos.y = vCenter.y;
    }
    float fBottomY = vTopLeft.y + m_vDisplaySize.y - m_vDisplayPadSize.y;
    DrawWrappedText(prc, vPos, fBottomY, fAlpha);
}

void TextBlock::CalcSizes() { DrawText(NULL, 1.0f); }

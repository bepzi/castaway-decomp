#include "common/base/core/e_dataheader.h"
#include "common/base/core/e_debug.h"
#include <EABase/eabase.h>
#include "common/engine/resource/e_rfont.h"
#include <math.h>
#include <stdlib.h>
#include "common/engine/manager/e_shaderman.h"
#include "common/base/core/e_nodelist.h"
#include "common/base/core/e_typeinfo.h"
#include "common/base/core/e_vec2.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/graphics/e_window.h"
#include "common/engine/graphics/e_rc.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/engine/ngc/e_ngcrenderer.h"
#endif
#include "common/engine/resource/e_rshader.h"
#include "common/base/core/e_mat4.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "common/base/e_standard_macros.h"

#if defined(EA_PLATFORM_PS2)
static const float kFontZValue = 0.0f;
static const float kHalfPixel = 0.5f;
#else
static float kFontZValue = 0.5f;
#endif
EVec2 ERFont::m_vScaler(1.0f, 1.0f);
E_IMPLEMENT_TYPE(ERFont, 0);

ERFont::ERFont()
{
    m_aspect = 1.0f;
    m_ysize = -1.0f;
    m_pCurrentSize = NULL;
    m_vColor.Set(1.0f);
    m_cPage = -1;
}

ERFont::~ERFont() { Deallocate(); }

void ERFont::Deallocate()
{
    for (NLIteratorPtrType* i = m_fd.m_sizeList.Head(); i; i = m_fd.m_sizeList.Next(i))
    {
        EFontSize* pSize = m_fd.m_sizeList.GetData(i);
        pSize->DeallocateShaders();
    }
}

static const int kFontVersion = 10;

void ERFont::Load(EFile& s)
{
    Deallocate();
    EDataHeader resourceHeader;
    if (resourceHeader.Read(s, 'FONT', kFontVersion, kFontVersion))
    {
        E_ASSERT(resourceHeader.GetName());
        SetResSize(resourceHeader.m_nSize);
    }
    else
    {
        EString name;
        s >> name;
    }

    s >> m_fd;
    if (m_fd.m_sizeList.Head())
    {
        m_pCurrentSize = m_fd.m_sizeList.GetData(m_fd.m_sizeList.Head());
        m_ysize = m_pCurrentSize->m_size;
    }
}

void ERFont::SetSize(float ySize, float aspect, bool findClosest)
{
    ySize *= m_vScaler.y;
    if (0.0f != m_vScaler.x)
    {
        aspect *= m_vScaler.y / m_vScaler.x;
    }

    if (findClosest)
    {
        float closestDist = 0.0f;
        EFontSize* pClosest = NULL;
        for (NLIteratorPtrType* i = m_fd.m_sizeList.Head(); i; i = m_fd.m_sizeList.Next(i))
        {
            EFontSize* pSize = m_fd.m_sizeList.GetData(i);
            float dist = pSize->m_size - ySize;
            if (0.0f == dist)
            {
                pClosest = pSize;
                break;
            }

            if (pClosest)
            {
                if (dist < 0.0f)
                {
                    if (dist > closestDist)
                    {
                        closestDist = dist;
                        pClosest = pSize;
                    }
                }
                else if (fabsf(dist) < fabsf(closestDist))
                {
                    closestDist = dist;
                    pClosest = pSize;
                }
                else if (closestDist < 0.0f && pSize->m_size / ySize <= 2.0f)
                {
                    closestDist = dist;
                    pClosest = pSize;
                }
            }
            else
            {
                closestDist = dist;
                pClosest = pSize;
            }
        }

        m_pCurrentSize = pClosest;
    }

    m_ysize = ySize;
    m_aspect = aspect;
}

struct EKerningPair
{
    EKerningPair(unsigned int first, unsigned int second)
    {
        m_first = first;
        m_second = second;
    }
    operator unsigned int() const { return (m_first & 0xffff) << 16 | (m_second & 0xffff); }

    unsigned int m_first;
    unsigned int m_second;
};

static inline unsigned int GetFontChar(void* szString, bool doubleByte, unsigned int i)
{ return doubleByte ? ((unsigned short*)szString)[i] : ((unsigned char*)szString)[i]; }

inline void ERFont::SelectPageShader(ERC* prc, EFontPage* pPage)
{
#if defined(EA_PLATFORM_REVOLUTION)
    unsigned char zTest = _ngcRenderer.m_zTest;
    unsigned char zMethod = _ngcRenderer.m_zMethod;
    unsigned char zWrite = _ngcRenderer.m_zWrite;
#endif
    pPage->m_pRShader->Select(prc, 0);
#if defined(EA_PLATFORM_REVOLUTION)
    prc->ZTest(zTest, zMethod, zWrite, 0);
#endif
}

static void CenterRectInMatrix(float* pRect, EMat4& m)
{
    float halfW = 0.5f * (pRect[2] - pRect[0]);
    float halfH = 0.5f * (pRect[3] - pRect[1]);
    float dx = halfW - pRect[2];
    float dy = halfH - pRect[3];
    pRect[0] = -halfW;
    pRect[1] = -halfH;
    pRect[2] = halfW;
    pRect[3] = halfH;
    m[3] -= dx * m[0] + dy * m[1];
}

static const int kMaxFontPages = 64;
static const int kMaxStringLength = 4096;
static const int kMaxRects = 22;
static const int kFloatsPerRect = 8;
static const int kFloatsPerRotRect = 2 * kFloatsPerRect; // the rect, then its matrix

void ERFont::DoDraw(void* szString,
                    bool doubleByte,
                    bool snapToPixelX,
                    bool snapToPixelY,
                    const EVec2& vPos,
                    ERC* prc,
                    EVec2* pvBotRightPosOut,
                    EWindow*,
                    EMat4* mat,
                    EVec2* pivot,
                    EFontMatrixType matType,
                    fontFXcommand* fxData)
{
    EMat4 tmpMat;
    fontFXcommand tmpFXdata;
    EMat4 matTemp;
    E3DWindow* p3D = EWindow::GetCurrent3DWindow();
    if (!p3D && EWindow::m_pCurrentWindow)
    {
        matTemp.Ortho(0.0f, EWindow::m_pCurrentWindow->m_mWindow.d[0][0], EWindow::m_pCurrentWindow->m_mWindow.d[1][1],
                      0.0f, 0.01f, 10.0f);
        matTemp[0] *= 0.5f;
        matTemp[1] *= -0.5f;
        matTemp[3].x *= 0.5f;
        matTemp[3].x += 0.5f;
        matTemp[3].y *= -0.5f;
        matTemp[3].y += 0.5f;
    }
    else
    {
        matTemp.Id();
    }

    const EMat4* pProjMat = p3D ? &p3D->GetNormalizedProjection() : &matTemp;

    if (fxData)
    {
        tmpFXdata = *fxData;
    }

    if (!szString || 0.0f == m_vScaler.x || 0.0f == m_vScaler.y)
    {
        if (pvBotRightPosOut)
        {
            *pvBotRightPosOut = EVec2(0.0f);
        }
        return;
    }

    LoadFont();
    EVec2 vCurrentPos(vPos);
    EMat4 stringMat;
    EVec2 stringPivot;
    if (mat)
    {
        stringMat = *mat;
        stringMat[3].x = stringMat[3].y = stringMat[3].z = 0.0f;
        stringMat[3].w = 1.0f;
        stringPivot = *pivot;
    }

    if (m_pCurrentSize->m_superSample == 1)
    {
        if (snapToPixelX)
        {
            vCurrentPos[0] = (int)(0.5f + vCurrentPos[0]);
            if (mat)
            {
                stringPivot[0] = (int)(0.5f + stringPivot[0]);
            }
        }
        if (snapToPixelY)
        {
            vCurrentPos[1] = (int)(0.5f + vCurrentPos[1]);
            if (mat)
            {
                stringPivot[1] = (int)(0.5f + stringPivot[1]);
            }
        }
    }

#if defined(EA_PLATFORM_PS2)
    vCurrentPos[0] -= kHalfPixel;
    vCurrentPos[1] -= kHalfPixel;
    if (mat)
    {
        stringPivot[0] -= kHalfPixel;
        stringPivot[1] -= kHalfPixel;
    }
#endif

    float sizeScaler = m_ysize / m_fd.m_sourceImageSize;
    float fontScaler = m_ysize / m_pCurrentSize->m_size;
    float topLine = 1.0f + m_fd.m_topline * sizeScaler;
    float baseLine = 1.0f + m_fd.m_baseline * sizeScaler;
    float height = m_pCurrentSize->m_lineSize * fontScaler - 1.0f;
    float topPos = vCurrentPos[1] - topLine;
    float bottomPos = topPos + height;
    float spaceWidth = m_fd.m_spaceWidth * sizeScaler * m_aspect;

    int numPages = m_pCurrentSize->m_pPages.GetSize();
    int firstPage;
    int lastPage;
    EVec2 vStartPos(0.0f);
    int charsToDraw[kMaxFontPages];
    if (prc)
    {
        prc->EnableRasterModes(E_RASTER_UNKNOWN15, 0);
        prc->EnableRasterModes(E_RASTER_ALPHABLEND, 0);

        firstPage = (m_cPage == -1) ? 0 : m_cPage;
        vStartPos = vCurrentPos;
        lastPage = firstPage + numPages - 1;

        if (numPages > 1)
        {
            for (int cp = 0; cp < numPages; cp++)
            {
                charsToDraw[cp] = 0;
            }

            int strLen = 0;
            unsigned int curChar = GetFontChar(szString, doubleByte, 0);
            while (curChar)
            {
                EFontCharacter* pChar;
                if (m_pCurrentSize->m_characters.FindFirst(curChar, &pChar))
                {
                    charsToDraw[pChar->m_page]++;
                }
                curChar = GetFontChar(szString, doubleByte, ++strLen);
            }
        }
        else
        {
            int strLen = 0;
            unsigned int curChar = GetFontChar(szString, doubleByte, 0);
            while (curChar)
            {
                curChar = GetFontChar(szString, doubleByte, ++strLen);
            }
            charsToDraw[0] = strLen;
        }
    }
    else
    {
        firstPage = lastPage = 0;
    }

    for (int cPage = firstPage; cPage <= lastPage; cPage++)
    {
        int usePage = cPage % numPages;
        int nChars = charsToDraw[usePage];
        if (prc && !nChars)
        {
            continue;
        }

        float invTextureWidth = 0.0f;
        float invTextureHeight = 0.0f;
        float rectListArgs[kMaxRects * kFloatsPerRotRect];
        float* pCurArg = rectListArgs;
        int numRectsInList = 0;
        if (prc)
        {
            if (m_cPage != usePage)
            {
                m_cPage = usePage;
                SelectPageShader(prc, m_pCurrentSize->m_pPages[usePage]);
            }

            EFontPage* pPage = m_pCurrentSize->m_pPages[usePage];
            invTextureWidth = 1.0f / pPage->m_xsize;
            invTextureHeight = 1.0f / pPage->m_ysize;
            vCurrentPos = vStartPos;
            prc->AlphaTest(false, E_ALPHATEST_GEQUAL, 0.5f, 0);
        }

        int pos = 0;
        unsigned int c = GetFontChar(szString, doubleByte, 0);
        while (c)
        {
            unsigned int nextChar = GetFontChar(szString, doubleByte, ++pos);
            EFontCharacter* pChar;
            if (m_pCurrentSize->m_characters.FindFirst(c, &pChar))
            {
                float width = pChar->m_right - pChar->m_left;
                float leftPos = vCurrentPos[0] - 1.0f;
                width = width * m_aspect * fontScaler;
                float rightPos = leftPos + width;

                if (prc && pChar->m_page == m_cPage)
                {
                    float topV = pChar->m_line * m_pCurrentSize->m_lineSize * invTextureHeight;
                    float bottomV = ((pChar->m_line + 1) * m_pCurrentSize->m_lineSize - 1) * invTextureHeight;
                    float leftU = pChar->m_left * invTextureWidth;
                    float rightU = pChar->m_right * invTextureWidth;

                    if (mat)
                    {
                        tmpMat = *mat;
                        if (fxData && fxData->effect)
                        {
                            ProcessFontFX(&tmpFXdata, &tmpMat, pos);
                            EVec3 vCharPivot(stringPivot);
                            if (matType == E_MATTYPE_APPLYCHAR)
                            {
                                vCharPivot.Set(0.5f * (leftPos + rightPos), 0.5f * (topPos + bottomPos), 0.0f);
                            }
                            tmpMat.PreTranslate(-vCharPivot);
                            tmpMat.PostTranslate(vCharPivot);
                        }
                    }

                    *pCurArg++ = leftPos;
                    *pCurArg++ = topPos;
                    *pCurArg++ = rightPos;
                    *pCurArg++ = bottomPos;
                    if (mat)
                    {
                        CenterRectInMatrix(pCurArg - 4, tmpMat);
                    }
                    *pCurArg++ = leftU;
                    *pCurArg++ = bottomV;
                    *pCurArg++ = rightU;
                    *pCurArg++ = topV;

                    if (!mat)
                    {
                        numRectsInList++;
                        if (numRectsInList >= kMaxRects)
                        {
                            prc->RectList(numRectsInList, rectListArgs, m_vColor, kFontZValue);
                            numRectsInList = 0;
                            pCurArg = rectListArgs;
                        }
                    }
                    else
                    {
                        tmpMat *= *pProjMat;
                        numRectsInList++;
                        *pCurArg++ = tmpMat[0].x;
                        *pCurArg++ = tmpMat[0].y;
                        *pCurArg++ = tmpMat[3].x;
                        *pCurArg++ = 0.0f;
                        *pCurArg++ = tmpMat[1].x;
                        *pCurArg++ = tmpMat[1].y;
                        *pCurArg++ = tmpMat[3].y;
                        *pCurArg++ = 0.0f;

                        if (numRectsInList >= kMaxRects)
                        {
                            prc->RectListRot(numRectsInList, rectListArgs, m_vColor, kFontZValue);
                            numRectsInList = 0;
                            pCurArg = rectListArgs;
                        }
                    }
                }

                vCurrentPos[0] = rightPos - 1.0f;
            }
            else
            {
                vCurrentPos[0] += spaceWidth;
            }

            if (nextChar)
            {
                int offset;
                if (!m_fd.m_kerningPairs.FindFirst(EKerningPair(c, nextChar), &offset))
                {
                    offset = m_fd.m_defaultSpacing;
                }

                float foffset = (float)offset * m_aspect;
                if (m_pCurrentSize->m_superSample == 1)
                {
                    foffset += foffset < 0.0f ? -0.5f : 0.5f;
                    foffset = (int)foffset;
                }
                foffset *= sizeScaler;
                vCurrentPos[0] += foffset;
            }

            c = nextChar;
        }

        if (!mat)
        {
            if (prc && numRectsInList > 0)
            {
                prc->RectList(numRectsInList, rectListArgs, m_vColor, kFontZValue);
            }
        }
        else if (prc && numRectsInList > 0)
        {
            prc->RectListRot(numRectsInList, rectListArgs, m_vColor, kFontZValue);
        }
    }

    if (pvBotRightPosOut)
    {
#if defined(EA_PLATFORM_PS2)
        EVec2 vNextPos(vCurrentPos[0] + kHalfPixel, topPos + baseLine + kHalfPixel);
#else
        EVec2 vNextPos(vCurrentPos[0], topPos + baseLine);
#endif
        if (m_pCurrentSize->m_superSample == 1)
        {
            if (snapToPixelX)
            {
                vNextPos[0] = (int)(0.5f + vNextPos[0]);
            }
            if (snapToPixelY)
            {
                vNextPos[1] = (int)(0.5f + vNextPos[1]);
            }
        }

        pvBotRightPosOut->x = vNextPos[0];
        pvBotRightPosOut->y = vNextPos[1];
    }

    if (prc)
    {
        prc->DisableRasterModes(E_RASTER_UNKNOWN15, 0);
    }
}

void ERFont::DoDrawNormalize(void* szString,
                             bool doubleByte,
                             bool snapToPixelX,
                             bool snapToPixelY,
                             const EVec2& vPos,
                             ERC* prc,
                             EVec2* pvBotRightPosOut,
                             EWindow* pWin,
                             EMat4* mat,
                             EVec2* pivot,
                             EFontMatrixType matType,
                             fontFXcommand* fxData)
{
    EMat4 tmpMat;
    fontFXcommand tmpFXdata;
    if (fxData)
    {
        tmpFXdata = *fxData;
    }

    if (!szString || 0.0f == m_vScaler.x || 0.0f == m_vScaler.y)
    {
        if (pvBotRightPosOut)
        {
            *pvBotRightPosOut = EVec2(0.0f);
        }
        return;
    }

    LoadFont();
    EVec2 vCurrentPos(vPos);
    EMat4 stringMat;
    EVec2 stringPivot;
    if (mat)
    {
        stringMat = *mat;
        stringMat[3].x = stringMat[3].y = stringMat[3].z = 0.0f;
        stringMat[3].w = 1.0f;
        stringPivot = *pivot;
    }

    if (!pWin)
    {
        pWin = EWindow::m_pCurrentWindow;
    }
    float xScale = pWin ? pWin->m_mWindow.d[0][0] : _pGfx->GetScreenXSize();
    float yScale = pWin ? pWin->m_mWindow.d[1][1] : _pGfx->GetScreenYSize();
    float invXScale = 1.0f / xScale;
    vCurrentPos[0] *= xScale;
    vCurrentPos[1] *= yScale;
    float invYScale = 1.0f / yScale;
    if (mat)
    {
        stringPivot[0] *= xScale;
        stringPivot[1] *= yScale;
    }

    if (m_pCurrentSize->m_superSample == 1)
    {
        if (snapToPixelX)
        {
            vCurrentPos[0] = (int)(0.5f + vCurrentPos[0]);
            if (mat)
            {
                stringPivot[0] = (int)(0.5f + stringPivot[0]);
            }
        }
        if (snapToPixelY)
        {
            vCurrentPos[1] = (int)(0.5f + vCurrentPos[1]);
            if (mat)
            {
                stringPivot[1] = (int)(0.5f + stringPivot[1]);
            }
        }
    }

#if defined(EA_PLATFORM_PS2)
    vCurrentPos[0] -= kHalfPixel;
    vCurrentPos[1] -= kHalfPixel;
    if (mat)
    {
        stringPivot[0] -= kHalfPixel;
        stringPivot[1] -= kHalfPixel;
    }
#endif

    float sizeScaler = m_ysize / m_fd.m_sourceImageSize;
    float fontScaler = m_ysize / m_pCurrentSize->m_size;
    float topLine = 1.0f + m_fd.m_topline * sizeScaler;
    float baseLine = 1.0f + m_fd.m_baseline * sizeScaler;
    float height = m_pCurrentSize->m_lineSize * fontScaler - 1.0f;
    float topPos = vCurrentPos[1] - topLine;
    float bottomPos = topPos + height;
    float spaceWidth = m_fd.m_spaceWidth * sizeScaler * m_aspect;

    int numPages = m_pCurrentSize->m_pPages.GetSize();
    int firstPage;
    int lastPage;
    EVec2 vStartPos(0.0f);
    int charsToDraw[kMaxFontPages];
    if (prc)
    {
        prc->EnableRasterModes(E_RASTER_UNKNOWN15, 0);
        prc->EnableRasterModes(E_RASTER_ALPHABLEND, 0);

        firstPage = (m_cPage == -1) ? 0 : m_cPage;
        vStartPos = vCurrentPos;
        lastPage = firstPage + numPages - 1;

        if (numPages > 1)
        {
            for (int cp = 0; cp < numPages; cp++)
            {
                charsToDraw[cp] = 0;
            }

            int strLen = 0;
            unsigned int curChar = GetFontChar(szString, doubleByte, 0);
            while (curChar)
            {
                EFontCharacter* pChar;
                if (m_pCurrentSize->m_characters.FindFirst(curChar, &pChar))
                {
                    charsToDraw[pChar->m_page]++;
                }
                curChar = GetFontChar(szString, doubleByte, ++strLen);
            }
        }
        else
        {
            int strLen = 0;
            unsigned int curChar = GetFontChar(szString, doubleByte, 0);
            while (curChar)
            {
                curChar = GetFontChar(szString, doubleByte, ++strLen);
            }
            charsToDraw[0] = strLen;
        }
    }
    else
    {
        firstPage = lastPage = 0;
    }

    for (int cPage = firstPage; cPage <= lastPage; cPage++)
    {
        int usePage = cPage % numPages;
        int nChars = charsToDraw[usePage];
        if (prc && !nChars)
        {
            continue;
        }

        float invTextureWidth = 0.0f;
        float invTextureHeight = 0.0f;
        float rectListArgs[kMaxRects * kFloatsPerRotRect];
        float* pCurArg = rectListArgs;
        int numRectsInList = 0;
        if (prc)
        {
            if (m_cPage != usePage)
            {
                m_cPage = usePage;
                SelectPageShader(prc, m_pCurrentSize->m_pPages[usePage]);
            }

            EFontPage* pPage = m_pCurrentSize->m_pPages[usePage];
            invTextureWidth = 1.0f / pPage->m_xsize;
            invTextureHeight = 1.0f / pPage->m_ysize;
            vCurrentPos = vStartPos;
        }

        int pos = 0;
        unsigned int c = GetFontChar(szString, doubleByte, 0);
        while (c)
        {
            unsigned int nextChar = GetFontChar(szString, doubleByte, ++pos);
            EFontCharacter* pChar;
            if (m_pCurrentSize->m_characters.FindFirst(c, &pChar))
            {
                float width = pChar->m_right - pChar->m_left;
                float leftPos = vCurrentPos[0] - 1.0f;
                width = width * m_aspect * fontScaler;
                float rightPos = leftPos + width;

                if (prc && pChar->m_page == m_cPage)
                {
                    float topV = pChar->m_line * m_pCurrentSize->m_lineSize * invTextureHeight;
                    float bottomV = ((pChar->m_line + 1) * m_pCurrentSize->m_lineSize - 1) * invTextureHeight;
                    float leftU = pChar->m_left * invTextureWidth;
                    float rightU = pChar->m_right * invTextureWidth;

                    float leftPosFinal = leftPos;
                    float topPosFinal = topPos;
                    float rightPosFinal = rightPos;
                    float bottomPosFinal = bottomPos;
                    if (mat)
                    {
                        if (matType == E_MATTYPE_APPLYWORD)
                        {
                            float xDist = 0.5f * (rightPosFinal - leftPosFinal);
                            float yDist = 0.5f * (bottomPosFinal - topPosFinal);
                            EVec4 centerRect(leftPosFinal + xDist - stringPivot[0],
                                             topPosFinal + yDist - stringPivot[1], 0.0f, 1.0f);

                            centerRect *= stringMat;
                            centerRect.x += stringPivot[0];
                            centerRect.y += stringPivot[1];

                            topPosFinal = centerRect.y - yDist;
                            bottomPosFinal = centerRect.y + yDist;
                            leftPosFinal = centerRect.x - xDist;
                            rightPosFinal = centerRect.x + xDist;
                        }
                        else if (matType == E_MATTYPE_APPLYCHAR)
                        {
                            float xDist = 0.5f * (rightPosFinal - leftPosFinal);
                            float yDist = 0.5f * (bottomPosFinal - topPosFinal);
                            EVec4 centerRect(leftPosFinal + xDist - stringPivot[0],
                                             topPosFinal + yDist - stringPivot[1], 0.0f, 1.0f);

                            centerRect.x *= stringMat.GetScaleX();
                            centerRect.y *= stringMat.GetScaleY();
                            centerRect.x += stringPivot[0];
                            centerRect.y += stringPivot[1];

                            topPosFinal = centerRect.y - yDist;
                            bottomPosFinal = centerRect.y + yDist;
                            leftPosFinal = centerRect.x - xDist;
                            rightPosFinal = centerRect.x + xDist;
                        }

                        tmpMat = *mat;
                        if (fxData && fxData->effect)
                        {
                            ProcessFontFX(&tmpFXdata, &tmpMat, pos);
                        }
                    }

                    *pCurArg++ = leftPosFinal * invXScale;
                    *pCurArg++ = topPosFinal * invYScale;
                    *pCurArg++ = rightPosFinal * invXScale;
                    *pCurArg++ = bottomPosFinal * invYScale;
                    *pCurArg++ = leftU;
                    *pCurArg++ = bottomV;
                    *pCurArg++ = rightU;
                    *pCurArg++ = topV;

                    if (!mat)
                    {
                        numRectsInList++;
                        if (numRectsInList >= kMaxRects)
                        {
                            prc->RectList(numRectsInList, rectListArgs, m_vColor, kFontZValue);
                            numRectsInList = 0;
                            pCurArg = rectListArgs;
                        }
                    }
                    else
                    {
                        numRectsInList++;
                        *pCurArg++ = tmpMat[0].x;
                        *pCurArg++ = tmpMat[0].y;
                        *pCurArg++ = tmpMat[3].x;
                        *pCurArg++ = 0.0f;
                        *pCurArg++ = tmpMat[1].x;
                        *pCurArg++ = tmpMat[1].y;
                        *pCurArg++ = tmpMat[3].y;
                        *pCurArg++ = 0.0f;

                        if (numRectsInList >= kMaxRects)
                        {
                            prc->RectListRot(numRectsInList, rectListArgs, m_vColor, kFontZValue);
                            numRectsInList = 0;
                            pCurArg = rectListArgs;
                        }
                    }
                }

                vCurrentPos[0] = rightPos - 1.0f;
            }
            else
            {
                vCurrentPos[0] += spaceWidth;
            }

            if (nextChar)
            {
                int offset;
                if (!m_fd.m_kerningPairs.FindFirst(EKerningPair(c, nextChar), &offset))
                {
                    offset = m_fd.m_defaultSpacing;
                }

                float foffset = (float)offset * m_aspect;
                if (m_pCurrentSize->m_superSample == 1)
                {
                    foffset += foffset < 0.0f ? -0.5f : 0.5f;
                    foffset = (int)foffset;
                }
                foffset *= sizeScaler;
                vCurrentPos[0] += foffset;
            }

            c = nextChar;
        }

        if (!mat)
        {
            if (prc && numRectsInList > 0)
            {
                prc->RectList(numRectsInList, rectListArgs, m_vColor, kFontZValue);
            }
        }
        else if (prc && numRectsInList > 0)
        {
            prc->RectListRot(numRectsInList, rectListArgs, m_vColor, kFontZValue);
        }
    }

    if (pvBotRightPosOut)
    {
#if defined(EA_PLATFORM_PS2)
        EVec2 vNextPos(vCurrentPos[0] + kHalfPixel, topPos + baseLine + kHalfPixel);
#else
        EVec2 vNextPos(vCurrentPos[0], topPos + baseLine);
#endif
        if (m_pCurrentSize->m_superSample == 1)
        {
            if (snapToPixelX)
            {
                vNextPos[0] = (int)(0.5f + vNextPos[0]);
            }
            if (snapToPixelY)
            {
                vNextPos[1] = (int)(0.5f + vNextPos[1]);
            }
        }

        pvBotRightPosOut->x = vNextPos[0] * invXScale;
        pvBotRightPosOut->y = vNextPos[1] * invYScale;
    }

    if (prc)
    {
        prc->DisableRasterModes(E_RASTER_UNKNOWN15, 0);
    }
}

EVec2 ERFont::DoGetStringSize(void* szString, bool doubleByte, bool normalized, EWindow* pWin)
{
    EVec2 size;
    if (normalized)
    {
        DoDrawNormalize(szString, doubleByte, false, false, EVec2(0.0f), NULL, &size, pWin, NULL, NULL,
                        E_MATTYPE_APPLYCHAR, NULL);
    }
    else
    {
        DoDraw(szString, doubleByte, false, false, EVec2(0.0f), NULL, &size, pWin, NULL, NULL, E_MATTYPE_APPLYCHAR,
               NULL);
    }

    return size;
}

void ERFont::SnapPosToPixelNormalize(EVec2& pos, bool snapX, bool snapY, EWindow* pWin)
{
    if (!snapX && !snapY)
    {
        return;
    }

    if (!pWin)
    {
        pWin = EWindow::m_pCurrentWindow;
    }
#if defined(EA_PLATFORM_PS2)
    float xScale = _pGfx->GetScreenXSize();
    float yScale = _pGfx->GetScreenYSize();
#else
    float xScale = pWin ? pWin->m_mWindow.d[0][0] : (float)_pGfx->GetScreenXSize();
    float yScale = pWin ? pWin->m_mWindow.d[1][1] : (float)_pGfx->GetScreenYSize();
#endif
    float invXScale = 1.0f / xScale;
    pos[0] *= xScale;
    pos[1] *= yScale;
    float invYScale = 1.0f / yScale;

    if (snapX)
    {
        pos[0] = (int)(0.5f + pos[0]);
    }
    if (snapY)
    {
        pos[1] = (int)(0.5f + pos[1]);
    }

    pos[0] *= invXScale;
    pos[1] *= invYScale;
}

void ERFont::DoDrawAlign(ERC* prc,
                         void* szString,
                         bool doubleByte,
                         EVec2 vPos,
                         EFontAlignX xAlign,
                         EFontAlignY yAlign,
                         EVec2* pvBotRightPosOut,
                         EMat4* mat,
                         EFontMatrixType matType,
                         fontFXcommand* fxData,
                         bool posNormalized)
{
    EVec2 vSize(0.0f, 0.0f);
    if (xAlign == E_FAX_RIGHT || xAlign == E_FAX_CENTER)
    {
        vSize = DoGetStringSize(szString, doubleByte, posNormalized, NULL);
    }
    else if (yAlign == E_FAY_BOTTOM || yAlign == E_FAY_CENTER)
    {
        vSize = DoGetStringSize((void*)"", false, posNormalized, NULL);
    }

    bool snapPosX;
    bool snapPosY;
    if (m_pCurrentSize->m_superSample == 1)
    {
        snapPosX = xAlign == E_FAX_RIGHT;
        snapPosY = yAlign == E_FAY_BOTTOM;
        if (posNormalized)
        {
            SnapPosToPixelNormalize(vPos, snapPosX, snapPosY, NULL);
        }
        else if (snapPosX || snapPosY)
        {
            EVec2& pos = vPos;
            if (snapPosX)
            {
                pos.x = (int)(0.5f + pos.x);
            }
            if (snapPosY)
            {
                pos.y = (int)(0.5f + pos.y);
            }
        }

        snapPosX = !snapPosX;
        snapPosY = !snapPosY;
    }
    else
    {
        snapPosY = false;
        snapPosX = false;
    }

    EVec3 vUsePos;
    switch (xAlign)
    {
        case E_FAX_LEFT:
            vUsePos.x = vPos.x;
            break;
        case E_FAX_CENTER:
            vUsePos.x = vPos.x - 0.5f * vSize.x;
            break;
        case E_FAX_RIGHT:
            vUsePos.x = vPos.x - vSize.x;
            break;
    }

    switch (yAlign)
    {
        case E_FAY_TOP:
            vUsePos.y = vPos.y;
            break;
        case E_FAY_CENTER:
            vUsePos.y = vPos.y - 0.5f * vSize.y;
            break;
        case E_FAY_BOTTOM:
            vUsePos.y = vPos.y - vSize.y;
            break;
    }

    if (posNormalized)
    {
        DoDrawNormalize(szString, doubleByte, snapPosX, snapPosY, vUsePos, prc, pvBotRightPosOut, NULL, mat, &vPos,
                        matType, fxData);
    }
    else
    {
        DoDraw(szString, doubleByte, snapPosX, snapPosY, vUsePos, prc, pvBotRightPosOut, NULL, mat, &vPos, matType,
               fxData);
    }
}

void ERFont::Draw(ERC* prc,
                  const char* szString,
                  const EVec2& vPos,
                  EFontAlignX xAlign,
                  EFontAlignY yAlign,
                  EVec2* pvBotRightPosOut,
                  EMat4* mat,
                  EFontMatrixType matType,
                  fontFXcommand* fxData,
                  bool posNormalized)
{
    if (!*szString)
    {
        return;
    }

    unsigned short wideStr[kMaxStringLength] = { 0 };
    unsigned char* pSrc = (unsigned char*)szString;
    unsigned short* pDst = wideStr;
    while (*pSrc)
    {
        if (*pSrc <= 0x7f)
        {
            *pDst = *pSrc;
            pDst++;
            pSrc++;
        }
        else if ((*pSrc & 0xe0) == 0xc0)
        {
            *pDst++ = ((*pSrc & 0x1f) << 6) | (pSrc[1] & 0x3f);
            pSrc += 2;
        }
        else if ((*pSrc & 0xf0) == 0xe0)
        {
            *pDst++ = ((*pSrc & 0xf) << 12) | ((pSrc[1] & 0x3f) << 6) | (pSrc[2] & 0x3f);
            pSrc += 3;
        }
        else
        {
            pSrc++;
        }
    }
    *pDst = 0;

    DoDrawAlign(prc, wideStr, true, vPos, xAlign, yAlign, pvBotRightPosOut, mat, matType, fxData, posNormalized);
}

void ERFont::DrawDs(ERC* prc,
                    const unsigned short* szString,
                    const EVec2& vPos,
                    EFontAlignX xAlign,
                    EFontAlignY yAlign,
                    EVec2* pvBotRightPosOut,
                    float fDropShadowSize,
                    float fDropShadowAlpha,
                    bool posNormalized)
{
    if (fDropShadowSize < 1.0f)
    {
        fDropShadowSize = 1.0f;
    }
    else
    {
        fDropShadowSize = (int)fDropShadowSize;
    }

    EVec2 v = fDropShadowSize * EVec2(1.0f / _pGfx->GetScreenXSize(), 1.0f / _pGfx->GetScreenYSize());
    v += vPos;

    EVec4 c = GetColor();
    SetColor(EVec4(0.0f, 0.0f, 0.0f, fDropShadowAlpha));
    DoDrawAlign(prc, (void*)szString, true, v, xAlign, yAlign, NULL, NULL, E_MATTYPE_APPLYCHAR, NULL, posNormalized);

    SetColor(c);
    DoDrawAlign(prc, (void*)szString, true, vPos, xAlign, yAlign, &v, NULL, E_MATTYPE_APPLYCHAR, NULL, posNormalized);
    if (pvBotRightPosOut)
    {
        *pvBotRightPosOut = v;
    }
}

void ERFont::LoadFont()
{
    for (int cp = 0; cp < m_pCurrentSize->m_pPages.GetSize(); cp++)
    {
        EFontPage* pPage = m_pCurrentSize->m_pPages[cp];
        if (!pPage->m_pRShader)
        {
            pPage->m_pRShader = _shaderman.AddRef(pPage->m_shaderId, NULL, 0);
        }
    }
}

void ERFont::Select(ERC*)
{
    LoadFont();
    m_cPage = -1;
}

float ERFont::GetLineSpacing(EWindow* pWin, bool normalized)
{
    EVec2 vSize;
    if (normalized)
    {
        DoDrawNormalize((void*)"", false, false, false, EVec2(0.0f), NULL, &vSize, pWin, NULL, NULL,
                        E_MATTYPE_APPLYCHAR, NULL);
    }
    else
    {
        DoDraw((void*)"", false, false, false, EVec2(0.0f), NULL, &vSize, pWin, NULL, NULL, E_MATTYPE_APPLYCHAR, NULL);
    }

    float height = 1.0f;
    if (m_fd.m_verticalSpacing > 0.0f)
    {
        height = m_fd.m_verticalSpacing;
    }

    return vSize[1] * height / (m_fd.m_baseline - m_fd.m_topline);
}

inline int IAbs(int x) { return x >= 0 ? x : -x; }

void ERFont::ProcessFontFX(fontFXcommand* fxData, EMat4* transMat, int charPos)
{
    float tmpf;
    float rumbleAmt;
    EMat4 tmpMat;
    EA_ALIGNED(EVec3, tmpVec, 4);
    int tmpPos;

    switch (fxData->effect)
    {
        case FONTFX_NONE:
            break;

        case FONTFX_RUMBLE:
            rumbleAmt = 0.01f / 256.0f * fxData->rumbleEffect.intensity;
            srand(fxData->rumbleEffect.randomSeed | (fxData->rumbleEffect.randomSeed ^ 0xA6) << 16);

            tmpf = rand() / (float)RAND_MAX;
            transMat->d[3][0] += tmpf * rumbleAmt - rumbleAmt / 2.0f;
            tmpf = rand() / (float)RAND_MAX;
            transMat->d[3][1] += tmpf * rumbleAmt - rumbleAmt / 2.0f;

            tmpf = 2.0f * (rand() / (float)RAND_MAX) - 1.0f;
            transMat->PreRotateZ((PI / 32.0f) * tmpf);

            tmpf = rand() / (float)RAND_MAX;
            if (tmpf < 0.1f)
            {
                transMat->PreScale(1.3f, 1.3f, 1.3f);
            }

            tmpf = rand() / (float)RAND_MAX;
            fxData->rumbleEffect.randomSeed = 255.0f * tmpf;
            break;

        case FONTFX_WAVE:
            transMat->d[3][1] +=
                sinf(ANGLE_DTOR(360.0f / 256.0f *
                                (fxData->waveEffect.angle + 60.0f / 256.0f * fxData->waveEffect.frequency * charPos))) *
                (fxData->waveEffect.amplitude / 128.0f);
            break;

        case FONTFX_BULGE:
            tmpPos = fxData->bulgeEffect.position - charPos;
            if (IAbs(tmpPos) <= fxData->bulgeEffect.spread)
            {
                tmpPos = IAbs(tmpPos);
                tmpf = 128.0f + (fxData->bulgeEffect.size - 128) * (fxData->bulgeEffect.spread + 1 - tmpPos) *
                                    (1.0f / (fxData->bulgeEffect.spread + 1));
                tmpf /= 128.0f;
                transMat->PreScale(tmpf, tmpf, tmpf);
            }
            break;

        case FONTFX_TIPSY:
            tmpf = 360.0f * (fxData->tipsyEffect.seed / 256.0f);
            if (fxData->tipsyEffect.seed & 1)
            {
                tmpf += 2.0f * (fxData->tipsyEffect.timeLo + 256.0f * fxData->tipsyEffect.timeHi);
            }
            else
            {
                tmpf -= 2.0f * (fxData->tipsyEffect.timeLo + 256.0f * fxData->tipsyEffect.timeHi);
            }
            tmpf = ANGLE_DTOR(fmodf(tmpf, 360.0f));

            tmpVec = EVec3(1.0f, 0.0f, 0.0f);
            tmpMat.RotateZ(tmpf);
            tmpVec = tmpMat.VectorRotate(tmpVec);
            tmpMat.Rotate(tmpVec, ANGLE_DTOR(45.0f));
            *transMat = tmpMat * *transMat;

            fxData->tipsyEffect.seed = (fxData->tipsyEffect.seed >> 6) | (fxData->tipsyEffect.seed << 2);
            fxData->tipsyEffect.seed ^= 0xA4;
            fxData->tipsyEffect.seed =
                (unsigned char)((fxData->tipsyEffect.seed >> 7) | (fxData->tipsyEffect.seed << 1));
            break;

        case FONTFX_REVEAL:
            tmpPos = fxData->revealEffect.position - charPos;
            if (tmpPos - 1 < 0)
            {
                transMat->PreScale(0.0f);
                transMat->d[3][0] = -10.0f;
                transMat->d[3][1] = -10.0f;
            }
            break;

        case FONTFX_OUTLINE:
            transMat->PreScale(1.4f);
            break;

        case FONTFX_LETTER_ROTATE:
        case FONTFX_WORD_ROTATE:
            transMat->PreRotateZ((1.0f / kFontFXAngleScale) * (float)fxData->rotateEffect.angle);
            break;
    }
}

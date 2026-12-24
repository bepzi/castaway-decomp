#ifndef TARGET_GAME_WRAPPER_TEXTBLOCK_H
#define TARGET_GAME_WRAPPER_TEXTBLOCK_H

#include "common/base/core/e_vec4.h"
#include "common/base/core/e_vec2.h"

class ERC;
class ERFont;
class EVec2;
class EVec4;

class TextBlock
{
public:
    enum Flag
    {
        kFlagLeftJustify = 1 << 0,
        kFlagAlignYCenter = 1 << 2,
        kFlagVerticalCenter = 1 << 3,
        kFlagXPosCentered = 1 << 4,
        kFlagYPosCentered = 1 << 5,
        kFlagDropShadow = 1 << 7,
        kFlagDirty = 1 << 28,
        kFlagPastBottom = 1 << 30,
        kFlagScrolled = 1 << 31
    };

public:
    void Clear();
    void SetLayout(float fLineGap, bool bDropShadow, bool bVerticalCenter);
    void DrawWrappedText(ERC* prc, EVec2& vPos, float fBottomY, float fAlpha);
    void DrawText(ERC* prc, float fAlpha);
    void CalcSizes();
    TextBlock() : m_pvColor(NULL) { Clear(); }
    ~TextBlock()
    {
        if (m_pvColor)
        {
            delete m_pvColor;
        }
    }
    void SetText(const unsigned short* pText)
    {
        m_pText = pText;
        SetDirty();
    }
    const unsigned short* GetText() const { return m_pText; }
    void SetPos(EVec2& vPos) { m_vPos = vPos; }
    void SetPosX(float x) { m_vPos.x = x; }
    void SetPosY(float y) { m_vPos.y = y; }
    EVec2& GetPos() { return m_vPos; }
    void SetDisplaySize(EVec2& vSize)
    {
        m_vDisplaySize = vSize;
        SetDirty();
    }
    EVec2& GetDisplaySize() { return m_vDisplaySize; }
    void SetDisplayPadSize(EVec2& vSize)
    {
        m_vDisplayPadSize = vSize;
        SetDirty();
    }
    EVec2& GetDisplayPadSize() { return m_vDisplayPadSize; }
    EVec2& GetActualSize()
    {
        if (m_flags & kFlagDirty)
        {
            CalcSizes();
        }
        return m_vActualSize;
    }
    void SetColor(EVec4& vColor) { *m_pvColor = vColor; }
    EVec4& GetColor() { return *m_pvColor; }
    void SetAlpha(float alpha) { m_pvColor->w = alpha; }
    float GetAlpha() const { return m_pvColor->w; }
    void SetShadowAlpha(float shadowAlpha) { m_fShadowAlpha = shadowAlpha; }
    float GetShadowAlpha() const { return m_fShadowAlpha; }
    void SetShadowSize(float shadowSize) { m_fShadowSize = shadowSize; }
    float GetShadowSize() const { return m_fShadowSize; }
    void SetFont(ERFont* pFont)
    {
        m_pFont = pFont;
        SetDirty();
    }
    ERFont* GetFont() const { return m_pFont; }
    void SetFontSize(float fFontSize)
    {
        m_fFontSize = fFontSize;
        SetDirty();
    }
    float GetFontSize() const { return m_fFontSize; }
    void SetCenterJustify() { m_flags &= ~kFlagLeftJustify; }
    void SetVerticalCenter(bool b)
    {
        if (b)
        {
            m_flags |= kFlagVerticalCenter;
        }
        else
        {
            m_flags &= ~kFlagVerticalCenter;
        }
    }
    void SetXPosCentered(bool b)
    {
        if (b)
        {
            m_flags |= kFlagXPosCentered;
        }
        else
        {
            m_flags &= ~kFlagXPosCentered;
        }
    }
    void SetYPosCentered(bool b)
    {
        if (b)
        {
            m_flags |= kFlagYPosCentered;
        }
        else
        {
            m_flags &= ~kFlagYPosCentered;
        }
    }
    void SetDropShadow(bool b)
    {
        if (b)
        {
            m_flags |= kFlagDropShadow;
        }
        else
        {
            m_flags &= ~kFlagDropShadow;
        }
    }
    void SetDirty() { m_flags |= kFlagDirty; }
    void SetLineGap(float fLineGap) { m_fLineGap = fLineGap; }

private:
    const unsigned short* m_pText;
    EVec2 m_vPos;
    EVec2 m_vDisplaySize;
    EVec2 m_vDisplayPadSize;
    EVec2 m_vActualSize;
    EVec4* m_pvColor;
    float m_fShadowAlpha;
    float m_fShadowSize;
    ERFont* m_pFont;
    float m_fFontSize;
    unsigned int m_flags;
    int m_iScrollLine;
    int m_iDisplayLines;
    int m_iTotalLines;
    float m_fLineGap;

    static ERFont* s_pDefaultFont;
    static float s_fDefaultFontSize;
};

#endif

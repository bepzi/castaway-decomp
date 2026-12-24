#include "target/game/scrollingtextbox.h"
#include "target/game/assets/shaders.h"

ScrollingTextBox::ScrollingTextBox(const unsigned short* pText, const EVec4& vColor, float fPointSize)
    : m_vTL(0.0f)
    , m_vBR(0.0f)
    , m_vScrollVelocity(0.0f)
    , m_vCurPos(m_vBR)
    , m_fTextPointSize(fPointSize)
    , m_vTextSize(0.0f)
    , m_vTextSubOffset(0.0f)
{
    m_pvTextColor = new EVec4(vColor);
    m_pString = new unsigned short[ewcslen(pText) + 1];
    ewcscpy(m_pString, pText);
    m_pLEDShader = _shaderman.AddRef(kShader_ledmask, NULL, 0);
}

ScrollingTextBox::ScrollingTextBox()
    : m_vTL(0.0f)
    , m_vBR(0.0f)
    , m_vScrollVelocity(0.0f)
    , m_vCurPos(m_vBR)
    , m_fTextPointSize(0.0f)
    , m_vTextSize(0.0f)
    , m_vTextSubOffset(0.0f)
{
    m_pString = NULL;
    m_pvTextColor = new EVec4(1.0f, 1.0f, 1.0f, 1.0f);
    m_pLEDShader = _shaderman.AddRef(kShader_ledmask, NULL, 0);
}

ScrollingTextBox::~ScrollingTextBox()
{
    if (m_pvTextColor)
    {
        delete m_pvTextColor;
    }
    if (m_pString)
    {
        delete[] m_pString;
    }
    _shaderman.DelRefAsync(kShader_ledmask, EResourceManager::ENABLE_CACHING);
    m_pLEDShader = NULL;
}

void ScrollingTextBox::SetBounds(float fLeft, float fRight, float fTop, float fBottom)
{
    m_vTL.x = fLeft;
    m_vTL.y = fTop;
    m_vBR.x = fRight;
    m_vBR.y = fBottom;
}

void ScrollingTextBox::SetScrollVelocity(float fX, float fY)
{
    m_vScrollVelocity.x = fX;
    m_vScrollVelocity.y = fY;
}

void ScrollingTextBox::Draw(ERC* prc)
{
    if (!m_pString)
    {
        return;
    }

    EVec2 vPos = m_vTL + m_vCurPos;
    _globals.m_pFont->Select(prc);
    _globals.m_pFont->SetColor(*m_pvTextColor);
    _globals.m_pFont->SetSize(m_fTextPointSize, 1.0f, true);
    _globals.m_pFont->DrawDs(prc, m_pString, vPos + m_vTextSubOffset, E_FAX_LEFT, E_FAY_TOP, NULL, 0.0f, 0.0f, true);
}

void ScrollingTextBox::Update(float fTime)
{
    m_vCurPos.x += m_vScrollVelocity.x * fTime;
    if (m_vCurPos.x + m_vTextSize.x < m_vTL.x)
    {
        m_vCurPos.x = m_vBR.x;
    }
}

void ScrollingTextBox::SetTextSubOffset(float fX, float fY)
{
    m_vTextSubOffset.x = fX;
    m_vTextSubOffset.y = fY;
}

float ScrollingTextBox::GetBackShade() const { return 0.015625f; }

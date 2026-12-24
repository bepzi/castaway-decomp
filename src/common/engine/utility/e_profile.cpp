#include "common/engine/utility/e_profile.h"
#include "common/base/core/e_vec2.h"
#include "common/base/stdio/ea_printf.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/resource/e_rfont.h"
#include "common/engine/resource/e_rshader.h"

char _profStatPrintBuff[ProfStat::kMaxTextLength];

ProfStat::ProfStat(const char* szName) : m_szName(szName), m_enabled(true) { Reset(); }

void ProfStat::Print(bool reset)
{
    if (!m_enabled)
    {
        return;
    }

    Printf("Prof [%23.23s]:  last = %.4f   avg = %.4f   max = %.4f  count = %d\n", m_szName ? m_szName : "", m_last,
           GetAverage(), m_max, m_count);

    if (reset)
    {
        Reset();
    }
}

void ProfStat::Reset()
{
    m_last = 0.0f;
    m_total = 0.0f;
    m_max = 0.0f;
    m_count = 0;
}

void ProfStat::Start() { m_clock.Start(); }

void ProfStat::Stop() { AddTime(m_clock.GetSec()); }

void ProfStat::AddTime(float time)
{
    m_last = time;
    m_total += time;
    if (time > m_max)
    {
        m_max = time;
    }
    m_count++;
}

namespace ProfileMenu
{
    bool s_enableProfiling = true;
}

static inline void DrawText(ERC* prc, ERFont* pFont, const char* szText, EVec2& vPos)
{
    EVec2 vEnd;
    pFont->Draw(prc, szText, vPos, E_FAX_LEFT, E_FAY_TOP, &vEnd, NULL, E_MATTYPE_APPLYCHAR, NULL, true);
    vPos.x = vEnd.x;
}

void ProfStat::Draw(ERC* prc, ERFont* pFont, const EVec2& vPos)
{
    if (!m_enabled || !ProfileMenu::s_enableProfiling)
    {
        return;
    }

    pFont->Select(prc);
    EVec2 vTextPos = vPos;
    DrawText(prc, pFont, "Prof [", vTextPos);
    Sprintf(_profStatPrintBuff, "%23.23s", m_szName);
    DrawText(prc, pFont, _profStatPrintBuff, vTextPos);
    DrawText(prc, pFont, "]:  last = ", vTextPos);
    Sprintf(_profStatPrintBuff, "%.4f", m_last);
    DrawText(prc, pFont, _profStatPrintBuff, vTextPos);
    DrawText(prc, pFont, "   avg = ", vTextPos);
    Sprintf(_profStatPrintBuff, "%.4f", GetAverage());
    DrawText(prc, pFont, _profStatPrintBuff, vTextPos);
    DrawText(prc, pFont, "  count = ", vTextPos);
    Sprintf(_profStatPrintBuff, "%d", m_count);
    DrawText(prc, pFont, _profStatPrintBuff, vTextPos);
}

#ifndef COMMON_ENGINE_UTILITY_E_PROFILE_H
#define COMMON_ENGINE_UTILITY_E_PROFILE_H

#include "common/engine/utility/e_clock.h"

class ERC;
class ERFont;
class EVec2;

namespace ProfileMenu
{
    extern bool s_enableProfiling;
}

class ProfStat
{
public:
    static const int kMaxTextLength = 32;

public:
    ProfStat(const char* szName);
    void Print(bool reset);
    void Reset();
    void Start();
    void Stop();
    void AddTime(float time);
    void Draw(ERC* prc, ERFont* pFont, const EVec2& vPos);
    void SetEnabled(bool enabled) { m_enabled = enabled; }
    float GetAverage() const { return m_count ? m_total / m_count : 0.0f; }

private:
    const char* m_szName;
    EClock m_clock;
    float m_last;
    float m_total;
    float m_max;
    bool m_enabled;
    int m_count;
};

#endif

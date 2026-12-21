#include "common/engine/effects/effect.h"

namespace Effects
{
    Effect::Effect() { DefaultInit(); }

    Effect::Effect(const ClientParams& params)
    {
        m_clientParams = params;
        DefaultInit();
    }

    void Effect::DefaultInit()
    {
        m_effectFlags = 0;
        m_effectFlags |=
            kEffectFlagUseParentOrientation | kEffectFlagUseEffectTranslation | kEffectFlagUpdate | kEffectFlagRender;
        m_parentTransform = m_clientParams.m_parentTransform;
    }

    void Effect::SetParentTransform(const EMat4& m)
    {
        m_parentTransform = m;
        if (!(m_effectFlags & kEffectFlagUseParentOrientation))
        {
            m_parentTransform[0][0] = 1.0f;
            m_parentTransform[0][1] = 0.0f;
            m_parentTransform[0][2] = 0.0f;
            m_parentTransform[1][0] = 0.0f;
            m_parentTransform[1][1] = 1.0f;
            m_parentTransform[1][2] = 0.0f;
            m_parentTransform[2][0] = 0.0f;
            m_parentTransform[2][1] = 0.0f;
            m_parentTransform[2][2] = 1.0f;
        }
    }
} // namespace Effects

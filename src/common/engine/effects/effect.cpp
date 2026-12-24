#include "common/engine/manager/e_shaderman.h"
#include "common/engine/effects/effectsvisitor.h"
#include "common/engine/effects/effect.h"
#include "common/engine/effects/effectsmanager.h"
#include "common/engine/effects/fastparticleemitter.h"

namespace Effects
{
    class HideEffectVisitor : public EffectsVisitor
    {
    public:
        virtual bool Visit(Effect& effect);
        virtual bool Visit(FastParticleEmitter& emitter);
        virtual bool Visit(EffectsSequencer&) { return true; }
    };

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
            m_parentTransform.d[0][0] = 1.0f;
            m_parentTransform.d[0][1] = 0.0f;
            m_parentTransform.d[0][2] = 0.0f;
            m_parentTransform.d[1][0] = 0.0f;
            m_parentTransform.d[1][1] = 1.0f;
            m_parentTransform.d[1][2] = 0.0f;
            m_parentTransform.d[2][0] = 0.0f;
            m_parentTransform.d[2][1] = 0.0f;
            m_parentTransform.d[2][2] = 1.0f;
        }
    }

    bool HideEffectVisitor::Visit(Effect& effect)
    {
        effect.SetEffectFlags(kEffectFlagRender, false);
        return true;
    }

    bool HideEffectVisitor::Visit(FastParticleEmitter& emitter)
    {
        emitter.SetEffectFlags(kEffectFlagRender, false);
        return true;
    }

    void HideActiveEffects()
    {
        HideEffectVisitor visitor;
        EffectsManager* pManager = EffectsManager::GetSingleton();
        if (pManager)
        {
            pManager->ForEachActiveEffect(visitor);
        }
    }
} // namespace Effects

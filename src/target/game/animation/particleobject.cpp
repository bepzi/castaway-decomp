#include "common/engine/resource/reffects_attachment.h"
#include "target/game/animation/particleobject.h"
#include "common/engine/manager/effects_emitterman.h"
#include "common/engine/effects/fastparticleemitter.h"
#include "common/base/core/e_nodelist.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "common/engine/effects/effectsmanager.h"
#include "common/engine/manager/effects_attachmentman.h"
#include "common/engine/resource/reffects_emitter.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "common/base/e_standard_macros.h"

Effects::EParticleEffect::EParticleEffect(AttachmentNode& node, const EMat4& parentTransform)
{
    m_pREffectsEmitter = NULL;
    m_pFastParticleEmitter = NULL;
    m_effectId = node.effectId;
    m_effectType = (AttachmentEffectType)node.GetAttachmentType();
    m_effectClientParams.m_sortOffset = node.sortOffset;
    m_effectClientParams.m_bUseEmitterPosForAlphaSort = node.GetFlag(AttachmentNode::kUseEmitterPosForAlphaSort);
    m_effectClientParams.m_parentTransform = parentTransform;

    if (m_effectType == kEffectEmitter)
    {
        g_effectsEmitterMan.AddRefAsync(m_effectId);
    }

    UpdateParticleEffectLoad();
}

bool Effects::EParticleEffect::UpdateParticleEffectLoad()
{
    if (m_effectType == kEffectEmitter)
    {
        if (m_pREffectsEmitter)
        {
            return true;
        }

        m_pREffectsEmitter = (REffectsEmitter*)g_effectsEmitterMan.GetRef(m_effectId);
        if (!m_pREffectsEmitter)
        {
            return false;
        }

        m_pFastParticleEmitter =
            Effects::EffectsManager::GetSingleton()->CreateEffect(*m_pREffectsEmitter, &m_effectClientParams);
        if (!m_pFastParticleEmitter)
        {
            return false;
        }

        m_pFastParticleEmitter->SetEffectFlags(Effects::kEffectFlagUpdate | Effects::kEffectFlagRender, false);
        return true;
    }

    return false;
}

Effects::EParticleEffect::~EParticleEffect()
{
    if (m_pFastParticleEmitter)
    {
        m_pFastParticleEmitter->SetEffectFlags(Effects::kEffectFlagUpdate | Effects::kEffectFlagDeleteWhenEmpty, true);
        m_pFastParticleEmitter->Stop();
        g_effectsEmitterMan.DelRef(m_effectId, EResourceManager::ENABLE_CACHING);
        m_pFastParticleEmitter = NULL;
    }
    else if (m_effectId && m_effectType == kEffectEmitter)
    {
        g_effectsEmitterMan.DelRefAsync(m_effectId, EResourceManager::ENABLE_CACHING);
        m_pREffectsEmitter = NULL;
        m_effectId = 0;
    }
}

void Effects::EParticleEffect::SetPos(const EMat4& m, EVec3* sortPos)
{
    if (m_effectType == kEffectEmitter && m_pFastParticleEmitter)
    {
        m_pFastParticleEmitter->SetEffectFlags(Effects::kEffectFlagRender, true);
        m_pFastParticleEmitter->SetEffectFlags(Effects::kEffectFlagUpdate, true);
        m_pFastParticleEmitter->SetParentTransform(m);

        Effects::Effect::ClientParams& params = m_pFastParticleEmitter->GetClientParams();
        params.SetSortPos(sortPos);
    }
}

void Effects::EParticleEffect::SetAlphaFade(float alpha)
{
    if (m_effectType == kEffectEmitter && m_pFastParticleEmitter)
    {
        m_pFastParticleEmitter->SetAlphaScale(alpha);
    }
}

Effects::EParticleObj::EParticleObj()
{
    m_pEffectAttachment = NULL;
    m_bEffectIsContinual = false;
}

Effects::EParticleObj::~EParticleObj()
{
    m_effectList.DeleteAll();
    SAFE_DEL_REF(m_pEffectAttachment);
}

bool Effects::EParticleObj::CreateEffects(const EMat4& mObj, float theata, const ObjAnimDef* pAnimDef)
{
    unsigned int effectAttachmentId = pAnimDef->GetEffectAttachmentId();
    if (!effectAttachmentId)
    {
        return false;
    }
    return CreateEffects(mObj, theata, effectAttachmentId);
}

bool Effects::EParticleObj::CreateEffects(const EMat4& mObj, float, unsigned int effectAttachmentId)
{
    m_effectList.DeleteAll();
    if (m_pEffectAttachment)
    {
        m_pEffectAttachment->DelRef();
        m_pEffectAttachment = NULL;
    }

    m_pEffectAttachment = g_effectsAttachmentMan.AddRef(effectAttachmentId, NULL, 0);
    if (!m_pEffectAttachment)
    {
        return false;
    }

    int nEmitters = m_pEffectAttachment->m_attachmentNodes.size();
    if (nEmitters == 0)
    {
        m_pEffectAttachment->DelRef();
        m_pEffectAttachment = NULL;
        return false;
    }

    for (int i = 0; i < nEmitters; i++)
    {
        AttachmentNode& node = m_pEffectAttachment->m_attachmentNodes[i];
        if (node.effectId)
        {
            m_effectList.AddTail(new Effects::EParticleEffect(node, mObj));
        }
    }

    return true;
}

void Effects::EParticleObj::UpdateEffectPosAndAlphaFade(EAnimController& ac,
                                                        float,
                                                        const EMat4& mObj,
                                                        EVec3* sortPos,
                                                        float alphaScale)
{
    NLIteratorPtrType* i = m_effectList.Head();
    int j = 0;
    for (; i; j++, i = ENodeList::Next(i))
    {
        Effects::EParticleEffect* pEffect = m_effectList.GetData(i);
        if (!pEffect || !pEffect->UpdateParticleEffectLoad())
        {
            continue;
        }

        E_ASSERT(j < m_pEffectAttachment->m_attachmentNodes.size());
        // POTENTIAL RETAIL BUG: index ignores skipped nodes
        AttachmentNode& node = m_pEffectAttachment->m_attachmentNodes[j];
        if (node.GetBoneId() >= 0)
        {
            if (ac.GetNodeCount())
            {
                EMat4 mOrient(mObj);
                if (ac.GetNodeCount() <= node.GetBoneId())
                {
                    mOrient.Id();
                }
                else
                {
                    ac.CalcNodeOrient(node.GetBoneId(), mOrient);
                }

                pEffect->SetPos(mOrient, sortPos);
                pEffect->SetAlphaFade(alphaScale);
            }
        }
        else
        {
            pEffect->SetPos(mObj, sortPos);
            pEffect->SetAlphaFade(alphaScale);
        }
    }
}

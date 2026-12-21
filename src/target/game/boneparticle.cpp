#include "target/game/boneparticle.h"
#include "target/game/simulator/core/person.h"
#include "common/engine/effects/effect.h"
#include "common/engine/manager/effects_emitterman.h"
#include "common/engine/effects/effectsmanager.h"
#include "common/engine/resource/reffects_attachment.h"
#include "common/engine/effects/fastparticleemitter.h"

EBoneParticle::EBoneParticle(cXPerson* pPerson, const AnimParticleData* pParticleData, bool bShouldContinueOnSkillStart)
{
    m_boneId = pParticleData->m_boneId;
    m_pPerson = pPerson;
    m_pFastParticleEmitter = NULL;
    m_pREffectsEmitter = NULL;
    m_effectId = pParticleData->m_effectId;
    m_effectType = pParticleData->GetEffectType();
    m_effectClientParams.m_sortOffset = pParticleData->m_sortOffset;
    m_effectClientParams.m_bUseEmitterPosForAlphaSort =
        pParticleData->GetFlag(AttachmentNode::kUseEmitterPosForAlphaSort);
    m_effectClientParams.m_bForegroundEffect = pParticleData->GetFlag(AttachmentNode::kSendEmitterPosToForeground);
    m_bShouldContinueOnSkillStart = bShouldContinueOnSkillStart;
    m_bStopImmediate = false;
    if (m_effectType == kEffectEmitter)
    {
        if (m_pPerson)
        {
            m_pPerson->GetSAnimator()->GetBonePosAndDirForParticle(m_boneId, m_effectClientParams.m_parentTransform);
        }
        g_effectsEmitterMan.AddRefAsync(m_effectId);
    }
    UpdateParticleLoad();
}

bool EBoneParticle::UpdateParticleLoad()
{
    if (m_effectType == kEffectEmitter)
    {
        if (m_pREffectsEmitter)
        {
            return true;
        }
        m_pREffectsEmitter = (REffectsEmitter*)g_effectsEmitterMan.GetRef(m_effectId);
        REffectsEmitter* pEmitter = m_pREffectsEmitter;
        if (!pEmitter)
        {
            return false;
        }
        m_pFastParticleEmitter =
            Effects::EffectsManager::GetSingleton()->CreateEffect(*pEmitter, &m_effectClientParams);
        return m_pFastParticleEmitter != NULL;
    }
    return false;
}

void EBoneParticle::RestartEffect()
{
    if (m_pFastParticleEmitter)
    {
        if (m_pPerson)
        {
            m_pPerson->GetSAnimator()->GetBonePosAndDirForParticle(m_boneId, m_effectClientParams.m_parentTransform);
        }
        Refresh();
    }
}

void EBoneParticle::Refresh()
{
    Effects::FastParticleEmitter* temp = m_pFastParticleEmitter;
    if (temp)
    {
        m_pFastParticleEmitter =
            Effects::EffectsManager::GetSingleton()->CreateEffect(*m_pREffectsEmitter, &m_effectClientParams);
        Effects::EffectsManager::GetSingleton()->DeleteEffect(*temp);
    }
}

EBoneParticle::~EBoneParticle()
{
    m_pPerson = NULL;
    if (m_pFastParticleEmitter)
    {
        if (!m_bStopImmediate)
        {
            m_pFastParticleEmitter->SetEffectFlags(Effects::kEffectFlagUpdate | Effects::kEffectFlagDeleteWhenEmpty,
                                                   true);
            m_pFastParticleEmitter->Stop();
        }
        else
        {
            Effects::EffectsManager::GetSingleton()->DeleteEffect(*m_pFastParticleEmitter);
        }
        m_pFastParticleEmitter = NULL;
        m_pREffectsEmitter = NULL;
    }
    if (m_effectId && m_effectType == kEffectEmitter)
    {
        g_effectsEmitterMan.DelRefAsync(m_effectId, EResourceManager::ENABLE_CACHING);
        m_pREffectsEmitter = NULL;
        m_effectId = 0;
    }
}

void EBoneParticle::Update()
{
    if (UpdateParticleLoad())
    {
        EMat4 mMat;
        if (m_pPerson)
        {
            m_pPerson->GetSAnimator()->GetBonePosAndDirForParticle(m_boneId, mMat);
        }
        else
        {
            mMat.Id();
        }
        if (m_effectType == kEffectEmitter)
        {
            if (m_pFastParticleEmitter)
            {
                if (m_pPerson)
                {
                    if (m_pPerson->GetData(cXObject::kObjDataHidden))
                    {
                        m_pFastParticleEmitter->SetEffectFlags(Effects::kEffectFlagRender, false);
                        m_pFastParticleEmitter->SetEffectFlags(Effects::kEffectFlagUpdate, false);
                    }
                    else
                    {
                        m_pFastParticleEmitter->SetEffectFlags(Effects::kEffectFlagRender, true);
                        m_pFastParticleEmitter->SetEffectFlags(Effects::kEffectFlagUpdate, true);
                    }
                }
                m_pFastParticleEmitter->SetParentTransform(mMat);
            }
        }
    }
}

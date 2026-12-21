#ifndef TARGET_GAME_BONEPARTICLE_H
#define TARGET_GAME_BONEPARTICLE_H

#include <stddef.h>
#include "common/base/e_standard_heap.h"

#include "target/game/boneparticle_enums.h"
#include "common/engine/effects/effect.h"
#include "common/engine/resource/reffects_attachment.h"

struct AnimParticleData;
class EIParticleEmit;
class ERParticleType;
class FastParticleEmitter;
namespace Effects
{
    class FastParticleEmitter;
}
class REffectsEmitter;
class cXPerson;

struct AnimParticleData
{
    AttachmentEffectType GetEffectType() const
    {
        return (AttachmentEffectType)(m_effectTypeAndFlags & ~(AttachmentNode::kUseEmitterPosForAlphaSort |
                                                               AttachmentNode::kSendEmitterPosToForeground));
    }

    bool GetFlag(unsigned char flag) const { return m_effectTypeAndFlags & flag; }

    int m_boneId;
    unsigned int m_effectId;
    signed short m_effectTypeAndFlags;
    signed short m_sortOffset;
};

class EBoneParticle
{
public:
    void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    EBoneParticle(cXPerson* pPerson, const AnimParticleData* pParticleData, bool bShouldContinueOnSkillStart);
    bool UpdateParticleLoad();
    void RestartEffect();
    void Refresh();
    ~EBoneParticle();
    void Update();
    void operator delete(void* p) { MainHeap()->Free(p); }

    void SetStopImmediate(bool stopImmediate) { m_bStopImmediate = stopImmediate; }

    bool GetShouldContinueOnSkillStart() const { return m_bShouldContinueOnSkillStart; }

    void SetShouldContinueOnSkillStart(bool b) { m_bShouldContinueOnSkillStart = b; }

    Effects::Effect::ClientParams m_effectClientParams;
    cXPerson* m_pPerson;
    int m_boneId;
    EIParticleEmit* m_pEmit;
    ERParticleType* m_pType;
    unsigned int m_effectId;
    AttachmentEffectType m_effectType;
    Effects::FastParticleEmitter* m_pFastParticleEmitter;
    REffectsEmitter* m_pREffectsEmitter;
    bool m_bStopImmediate;
    bool m_bShouldContinueOnSkillStart;
};

#endif

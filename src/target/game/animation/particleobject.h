#ifndef TARGET_GAME_ANIMATION_PARTICLEOBJECT_H
#define TARGET_GAME_ANIMATION_PARTICLEOBJECT_H

#include <stddef.h>
#include "common/base/e_standard_heap.h"
#include "target/game/boneparticle_enums.h"
#include "common/engine/effects/effect.h"
#include "common/base/core/e_nodelist.h"

struct AttachmentNode;
class EAnimController;
class EIParticleEmit;
class EMat4;
class ERParticleType;
class EVec3;
namespace Effects
{
    class EParticleEffect;
}
namespace Effects
{
    class FastParticleEmitter;
}
struct ObjAnimDef;
class REffectsAttachment;
class REffectsEmitter;

namespace Effects
{
    class EParticleEffect
    {
    public:
        EParticleEffect(AttachmentNode& node, const EMat4& parentTransform);
        bool UpdateParticleEffectLoad();
        ~EParticleEffect();
        void SetPos(const EMat4& m, EVec3* sortPos);
        void SetAlphaFade(float alpha);
        void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }

        void operator delete(void* p) { MainHeap()->Free(p); }

    protected:
        Effects::Effect::ClientParams m_effectClientParams;
        EIParticleEmit* m_pEmit;
        ERParticleType* m_pType;
        Effects::FastParticleEmitter* m_pFastParticleEmitter;
        unsigned int m_effectId;
        AttachmentEffectType m_effectType;
        REffectsEmitter* m_pREffectsEmitter;
    };
} // namespace Effects

namespace Effects
{
    class EParticleObj
    {
    public:
        EParticleObj();
        ~EParticleObj();
        bool CreateEffects(const EMat4& mObj, float theata, const ObjAnimDef* pAnimDef);
        bool CreateEffects(const EMat4& mObj, float, unsigned int effectAttachmentId);
        void UpdateEffectPosAndAlphaFade(EAnimController& ac,
                                         float,
                                         const EMat4& mObj,
                                         EVec3* sortPos,
                                         float alphaScale);

        TNodeList<Effects::EParticleEffect*> m_effectList;
        REffectsAttachment* m_pEffectAttachment;
        bool m_bEffectIsContinual;
    };
} // namespace Effects

#endif

#ifndef COMMON_ENGINE_EFFECTS_EFFECTSMANAGER_H
#define COMMON_ENGINE_EFFECTS_EFFECTSMANAGER_H

#include "common/base/core/e_nodelist.h"
#include "common/base/core/e_vec3.h"
#include "common/engine/effects/effect.h"

class EVec3;
namespace Effects
{
    class Effect;
    class EffectsVisitor;
    class FastParticleEmitter;
} // namespace Effects
class NLIteratorPtrType;
class REffectsEmitter;

namespace Effects
{
    class EffectsManager
    {
    public:
        struct EffectEntry;
        struct EffectEntry
        {
            unsigned int m_framesScheduledForDeletion;
            bool m_bIsScheduledForDeletion;
            Effects::Effect* m_pEffect;

            EffectEntry(Effects::Effect* pEffect)
                : m_framesScheduledForDeletion(0), m_bIsScheduledForDeletion(false), m_pEffect(pEffect)
            {
            }
        };

        void SetAmbientColor(const EVec3& c) { m_ambientColor = c; }
        EffectsManager() : m_bIsInitialized(false) {}
        static Effects::EffectsManager* GetSingleton();
        bool Initialize();
        bool Shutdown();
        void Update(float delta);
        bool DeleteAll();
        Effects::FastParticleEmitter* CreateEffect(REffectsEmitter& resource, Effects::Effect::ClientParams* pParams);
        bool DeleteEffect(Effects::Effect& effect);
        void ScheduleEffectForDeletion(Effects::EffectsManager::EffectEntry* pEntry);
        bool AddEffect(Effects::Effect* pEffect);
        bool AddEntryToList(Effects::EffectsManager::EffectEntry* pEntry,
                            TNodeList<Effects::EffectsManager::EffectEntry*>& list);
        bool RemoveEntryFromList(Effects::EffectsManager::EffectEntry* pEntry,
                                 TNodeList<Effects::EffectsManager::EffectEntry*>& list,
                                 NLIteratorPtrType** ppIter);
        Effects::EffectsManager::EffectEntry* FindEffectInList(Effects::Effect* pEffect,
                                                               TNodeList<Effects::EffectsManager::EffectEntry*>& list,
                                                               NLIteratorPtrType** ppIter);
        bool ForEachActiveEffect(Effects::EffectsVisitor& visitor);
        bool ForEachDeletedEffect(Effects::EffectsVisitor& visitor);
        bool ForEachEffectInList(Effects::EffectsVisitor& visitor,
                                 TNodeList<Effects::EffectsManager::EffectEntry*>& list);

        static Effects::EffectsManager* s_pSingleton;

    private:
        EVec3 m_ambientColor;
        bool m_bIsInitialized;
        TNodeList<Effects::EffectsManager::EffectEntry*> m_activeEffectList;
        TNodeList<Effects::EffectsManager::EffectEntry*> m_deleteEffectList;
    };
} // namespace Effects

#endif
